/*
 * quest_serialization.c
 * Serialization of dynamic values (dynamic.extern and dynamic.intern), format
 * version 1.
 *
 * A serialized dynamic value is one JSON document holding a type table and a
 * value (docs/dynamic.md §2):
 *
 *     {"quest":1,"types":[<type node>,...],"type":<type ref>,"value":<value>}
 *
 * A type ref is a built-in type name or an index into the table; recursive
 * types are cycles in the table. The table is canonical, so that compiled code
 * and the interpreter (bootstrap/python/quest/dynamic_json.py) write the same
 * text for the same value: the writer builds the graph of the types it meets
 * from their descriptors, merges structurally equivalent nodes (the coarsest
 * bisimulation), and numbers the remaining nodes in the order a depth-first
 * walk from the roots first reaches them. Values are written and read by
 * following their type, and records, tuples, and arrays reached more than once
 * are written once, with "@id", and then as {"@ref":n}.
 */

#include "quest_serialization.h"
#include "quest_runtime_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <math.h>
#include <ctype.h>
#include <errno.h>

#define Q_FORMAT_VERSION 1
#define Q_PTR_TABLE_SIZE 1024

/* ------------------------------------------------------------------------- */
/* Pointer Tables                                                            */
/* ------------------------------------------------------------------------- */

/* A hash table keyed by address, with a fixed number of chained buckets.
 * Writing uses two: the objects of the value being written, where count is
 * how many times the first pass reached an object and id the "@id" the
 * second pass gives it when it is reached more than once (0 until then); and
 * a type graph's index of descriptors (QTypeGraph.index), where id is the
 * descriptor's node plus 1. Keys are compared by address alone, so a table
 * relies on nothing moving while it is in use. */
typedef struct QPtrNode {
    const void      *ptr;
    int              count;
    int              id;
    struct QPtrNode *next;
} QPtrNode;

typedef struct QPtrTable {
    QPtrNode *buckets[Q_PTR_TABLE_SIZE];
} QPtrTable;

/* The layouts of serialization's own structures (docs/collector.md section
 * 3.2): a QPtrNode, a QTypeNode, a QJsonValue (whose union's first word is a
 * pointer or a scalar as the kind says), its key-value pairs, a QTypeTable,
 * and a QIdEntry */
#define QS Q_WORD_SCALAR
#define QP Q_WORD_POINTER
#define QA Q_WORD_AMBIGUOUS
Q_LAYOUT_FIXED_DEF(static, quest_layout_ptr_node, "QPtrNode", 24, QP, QS, QP);
Q_LAYOUT_SIZED_DEF(static, quest_layout_type_nodes, "QTypeNode", QS, QS, QP, QP, QS, QP);
Q_LAYOUT_FIXED_DEF(static, quest_layout_json_value, "QJsonValue", 32, QS, QP, QA, QS);
Q_LAYOUT_SIZED_DEF(static, quest_layout_json_pairs, "QJsonKeyValue", QP, QP);
Q_LAYOUT_FIXED_DEF(static, quest_layout_type_table, "QTypeTable", 24, QS, QP, QP);
Q_LAYOUT_FIXED_DEF(static, quest_layout_id_entry, "QIdEntry", 32, QS, QP, QP, QP);
#undef QS
#undef QP
#undef QA

static uint64_t quest_ptr_hash(const void *ptr) {
    uintptr_t val = (uintptr_t)ptr;
    return (uint64_t)((val >> 3) ^ (val >> 16)) % Q_PTR_TABLE_SIZE;
}

static QPtrNode *quest_ptr_find(const QPtrTable *table, const void *ptr) {
    if (table == NULL || ptr == NULL) return NULL;
    uint64_t h = quest_ptr_hash(ptr);
    for (QPtrNode *cur = table->buckets[h]; cur != NULL; cur = cur->next) {
        if (cur->ptr == ptr) return cur;
    }
    return NULL;
}

static QPtrNode *quest_ptr_insert_or_inc(QPtrTable *table, const void *ptr) {
    if (table == NULL || ptr == NULL) return NULL;
    uint64_t h = quest_ptr_hash(ptr);
    for (QPtrNode *cur = table->buckets[h]; cur != NULL; cur = cur->next) {
        if (cur->ptr == ptr) {
            cur->count++;
            return cur;
        }
    }
    QPtrNode *node = (QPtrNode *)quest_alloc(sizeof(QPtrNode), &quest_layout_ptr_node);
    node->ptr = ptr;
    node->count = 1;
    node->id = 0;
    node->next = table->buckets[h];
    quest_barrier_slot(&table->buckets[h]);
    table->buckets[h] = node;
    return node;
}

/* ------------------------------------------------------------------------- */
/* Dynamic Values                                                            */
/* ------------------------------------------------------------------------- */

/* Dynamic.T is Auto A::TYPE with a:A end, whose one component is stored as a
 * QVal. This is its descriptor for values read back; compiled code has its own,
 * which is structurally equal. */
static const struct {
    const QTypeDescriptor         *bound;
    size_t                         payload_size;
    size_t                         component_count;
    const QAutoComponentDescriptor components[1];
} quest_dynamic_meta = {
    .bound = NULL,
    .payload_size = sizeof(QVal),
    .component_count = 1,
    .components = { { .name = "a", .type = &quest_type_bound_vars[0], .offset = 0, .is_var = false } },
};

static const QTypeDescriptor quest_type_Dynamic_read = {
    .kind = QTYPE_KIND_AUTO,
    .name = "Dynamic",
    .size = sizeof(QAuto *),
    .alignment = sizeof(void *),
    .is_subtype = quest_is_subtype,
    .extra = &quest_dynamic_meta,
};

/* True for the descriptor of Auto A::TYPE with a:A end */
static bool quest_is_dynamic_type(const QTypeDescriptor *d) {
    if (d == NULL || d->kind != QTYPE_KIND_AUTO || d->extra == NULL) return false;
    const QAutoTypeDescriptor *meta = (const QAutoTypeDescriptor *)d->extra;
    if (meta->bound != NULL || meta->component_count != 1) return false;
    const QAutoComponentDescriptor *c = &meta->components[0];
    return strcmp(c->name, "a") == 0 && !c->is_var && c->type == &quest_type_bound_vars[0];
}

/* The packaged value of a dynamic value */
static QVal quest_dynamic_component(const QAuto *a) {
    return *(const QVal *)a->payload.p;
}

/* The witnesses of the auto values being written or read, innermost last: an
 * auto type's components refer to its type parameter as
 * quest_type_bound_vars[i], i counting auto types outward (docs/dynamic.md
 * §2.2), so a value of that type is written or read at the witness of the i-th
 * auto value out. Reset by each extern and intern. */
static const QTypeDescriptor *quest_witnesses[Q_MAX_BOUND_VARS];
static size_t quest_witness_count = 0;

/* This file's global roots, for the collector and its roots check */
void quest_serialization_roots(QRootVisitor add) {
    add(quest_witnesses, Q_MAX_BOUND_VARS);
}

static void quest_push_witness(const QTypeDescriptor *witness) {
    if (witness == NULL || quest_witness_count == Q_MAX_BOUND_VARS) quest_raise_dynamic_error();
    quest_witnesses[quest_witness_count++] = witness;
}

/* The witness a value of type parameter d (a bound variable descriptor) is
 * written or read at */
static const QTypeDescriptor *quest_witness_of(const QTypeDescriptor *d) {
    size_t i = (size_t)(d - quest_type_bound_vars);
    if (d < quest_type_bound_vars || i >= Q_MAX_BOUND_VARS || i >= quest_witness_count) quest_raise_dynamic_error();
    return quest_witnesses[quest_witness_count - 1 - i];
}

/* ------------------------------------------------------------------------- */
/* JSON Text Output                                                          */
/* ------------------------------------------------------------------------- */

static void quest_write_raw(QWriter *wr, const char *s) {
    size_t len = strlen(s);
    if (len > 0) {
        quest_writer_put_string(wr, quest_string_new(s, (int64_t)len));
    }
}

static void quest_write_json_string(QWriter *wr, const char *s, size_t len) {
    quest_writer_put_char(wr, '"');
    for (size_t i = 0; i < len; ++i) {
        unsigned char c = (unsigned char)s[i];
        switch (c) {
            case '"':  quest_write_raw(wr, "\\\""); break;
            case '\\': quest_write_raw(wr, "\\\\"); break;
            case '\b': quest_write_raw(wr, "\\b"); break;
            case '\f': quest_write_raw(wr, "\\f"); break;
            case '\n': quest_write_raw(wr, "\\n"); break;
            case '\r': quest_write_raw(wr, "\\r"); break;
            case '\t': quest_write_raw(wr, "\\t"); break;
            default:
                /* Printable ASCII, with a \u escape for each other byte (a
                 * control character, DEL, or a byte above 127), as Python's
                 * json.dumps writes it and the interpreters do */
                if (c < 0x20 || c > 0x7E) {
                    char hex[8];
                    snprintf(hex, sizeof(hex), "\\u%04x", c);
                    quest_write_raw(wr, hex);
                } else {
                    quest_writer_put_char(wr, (QChar)c);
                }
                break;
        }
    }
    quest_writer_put_char(wr, '"');
}

static void quest_write_int(QWriter *wr, int64_t i) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%" PRId64, i);
    quest_write_raw(wr, buf);
}

/* Writes a finite real as Python's repr does, in conv.real's digits
 * (quest_format_real: the shortest that read back exactly, positional when the
 * decimal exponent is in [-4, 16), with ".0" for whole numbers, and otherwise
 * d.ddde+XX), so that a real has one text however it is written; an infinity
 * as a JSON string */
static void quest_write_real(QWriter *wr, double r) {
    if (isnan(r)) quest_raise_dynamic_error(); /* not a Real value (docs/type-system.md §6.3.2) */
    if (isinf(r)) { quest_write_raw(wr, r > 0 ? "\"Infinity\"" : "\"-Infinity\""); return; }
    char out[48];
    quest_format_real(r, out, sizeof(out));
    if (signbit(r)) quest_write_raw(wr, "-");
    quest_write_raw(wr, out);
}

/* ------------------------------------------------------------------------- */
/* Type Graphs                                                               */
/* ------------------------------------------------------------------------- */

/* A type ref: a node index (>= 0) or one of these built-in types */
enum {
    QREF_OK = -1,
    QREF_BOOL = -2,
    QREF_CHAR = -3,
    QREF_STRING = -4,
    QREF_INT = -5,
    QREF_REAL = -6,
    QREF_DYNAMIC = -7,
};
static const char *const quest_builtin_ref_names[] = { "", "Ok", "Bool", "Char", "String", "Int", "Real", "Dynamic" };
#define Q_BUILTIN_REF_COUNT 7

typedef enum QTypeNodeKind {
    QTN_RECORD,
    QTN_TUPLE,
    QTN_VARIANT,
    QTN_OPTION,
    QTN_ARRAY,
    QTN_FUN,
    QTN_EXCEPTION,
    QTN_EXTERNAL,
    QTN_ABSTRACT,
    QTN_AUTO,
    QTN_PARAM,
} QTypeNodeKind;

/* The nodes with one key, which names them (an abstract node has "abstract",
 * "args", and "rep") */
static const char *const quest_type_node_names[] = { "record", "tuple", "variant", "option", "array", "fun", "exception" };
#define Q_TYPE_NODE_KIND_COUNT 7

/* A type node: its constructor and labels (its shape), and the refs of its
 * component types. Labels are field names (with "var " for mutable fields),
 * case tags, function parameter modes, an external type's C type, an abstract
 * type's global name, an auto type's component names (with "var "), or a param
 * node's index. Children are in the order the node lists them: record fields by
 * name, tuple components and parameters in order (then a function's result),
 * the cases of a variant or option that have a payload, in declaration order,
 * an abstract type's arguments (then its representation), and an auto type's
 * bound if it has one (then its components). */
typedef struct QTypeNode {
    QTypeNodeKind kind;
    size_t        label_count;
    const char  **labels;
    bool         *has_payload;
    size_t        child_count;
    int          *children;
} QTypeNode;

typedef struct QTypeGraph {
    QTypeNode *nodes;
    size_t     count;
    size_t     cap;
    QPtrTable  index;      /* descriptor -> node (id is the node index + 1) */
    int       *roots;
    size_t     root_count;
    size_t     root_cap;
    int       *cls;        /* after canonicalization: each node's class */
    int       *number;     /* each class's index in the table, or -1 */
    int       *order;      /* a node of each class, in table order */
    size_t     order_count;
} QTypeGraph;

static const char *quest_var_label(const char *name, bool is_var) {
    if (name == NULL) name = "";
    if (!is_var) return name;
    if (name[0] == '\0') return "var";
    size_t len = strlen(name);
    char *label = (char *)quest_alloc_bytes(len + 5);
    memcpy(label, "var ", 4);
    memcpy(label + 4, name, len + 1);
    return label;
}

static int quest_tg_ref(QTypeGraph *g, const QTypeDescriptor *d);

static int quest_tg_new_node(QTypeGraph *g, const QTypeDescriptor *d) {
    if (g->count == g->cap) {
        size_t cap = g->cap ? g->cap * 2 : 16;
        QTypeNode *nodes = (QTypeNode *)quest_alloc_sized(sizeof(QTypeNode) * cap, &quest_layout_type_nodes);
        if (g->count) memcpy(nodes, g->nodes, sizeof(QTypeNode) * g->count);
        quest_barrier(g);
        g->nodes = nodes;
        g->cap = cap;
    }
    int index = (int)g->count++;
    memset(&g->nodes[index], 0, sizeof(QTypeNode));
    quest_ptr_insert_or_inc(&g->index, d)->id = index + 1;
    return index;
}

/* word.T: the external type uint64_t, the only external type that can be
 * externed */
static bool quest_is_word_type(const QTypeDescriptor *d) {
    return d == &quest_type_Word || (d->kind == QTYPE_KIND_OPAQUE && d->extra == NULL && strcmp(d->name, "word.T") == 0);
}

/* The ref of a descriptor's type, adding nodes for it and the types it
 * mentions. Raises dynamic.error for types the format cannot express:
 * polymorphic functions, and abstract types other than those of modules
 * (docs/dynamic.md §2.2). */
static int quest_tg_ref(QTypeGraph *g, const QTypeDescriptor *d) {
    if (d == NULL) quest_raise_dynamic_error();
    d = quest_stored_type(d);
    switch (d->kind) {
        case QTYPE_KIND_OK: return QREF_OK;
        case QTYPE_KIND_BOOL: return QREF_BOOL;
        case QTYPE_KIND_CHAR: return QREF_CHAR;
        case QTYPE_KIND_STRING: return QREF_STRING;
        case QTYPE_KIND_INT: return QREF_INT;
        case QTYPE_KIND_REAL: return QREF_REAL;
        case QTYPE_KIND_AUTO:
            if (quest_is_dynamic_type(d)) return QREF_DYNAMIC;
            break;
        case QTYPE_KIND_OPAQUE:
            if (!quest_is_word_type(d) && quest_abstract_type_rep(d) == NULL) quest_raise_dynamic_error();
            break;
        case QTYPE_KIND_BOUND_VAR:
            /* An auto type's parameter, by its index: a param node */
            if (d < quest_type_bound_vars || d >= quest_type_bound_vars + Q_MAX_BOUND_VARS) quest_raise_dynamic_error();
            break;
        default:
            break;
    }
    QPtrNode *found = quest_ptr_find(&g->index, d);
    if (found != NULL) return found->id - 1;

    int index = quest_tg_new_node(g, d);
    QTypeNodeKind kind = QTN_RECORD;
    size_t label_count = 0, child_count = 0;
    const char **labels = NULL;
    bool *has_payload = NULL;
    int *children = NULL;

    switch (d->kind) {
        case QTYPE_KIND_RECORD: {
            const QRecordTypeDescriptor *meta = (const QRecordTypeDescriptor *)d->extra;
            size_t n = meta ? meta->field_count : 0;
            /* Fields by name (insertion sort of their indexes) */
            size_t *by_name = (size_t *)quest_alloc_sized(sizeof(size_t) * (n ? n : 1), &quest_layout_ints);
            for (size_t i = 0; i < n; ++i) {
                size_t j = i;
                while (j > 0 && strcmp(meta->fields[by_name[j - 1]].name, meta->fields[i].name) > 0) {
                    by_name[j] = by_name[j - 1];
                    --j;
                }
                by_name[j] = i;
            }
            labels = (const char **)quest_alloc_sized(sizeof(char *) * (n ? n : 1), &quest_layout_pointers);
            children = (int *)quest_alloc_sized(sizeof(int) * (n ? n : 1), &quest_layout_ints);
            for (size_t i = 0; i < n; ++i) {
                const QRecordFieldDescriptor *f = &meta->fields[by_name[i]];
                labels[i] = quest_var_label(f->name, f->is_var);
                children[i] = quest_tg_ref(g, f->type);
            }
            kind = QTN_RECORD;
            label_count = child_count = n;
            break;
        }
        case QTYPE_KIND_TUPLE: {
            const QTupleTypeDescriptor *meta = (const QTupleTypeDescriptor *)d->extra;
            size_t n = meta ? meta->element_count : 0;
            labels = (const char **)quest_alloc_sized(sizeof(char *) * (n ? n : 1), &quest_layout_pointers);
            children = (int *)quest_alloc_sized(sizeof(int) * (n ? n : 1), &quest_layout_ints);
            for (size_t i = 0; i < n; ++i) {
                const char *label = quest_var_label(meta->elements[i].name, meta->elements[i].is_var);
                quest_barrier(labels);
                labels[i] = label;
                children[i] = quest_tg_ref(g, meta->elements[i].type);
            }
            kind = QTN_TUPLE;
            label_count = child_count = n;
            break;
        }
        case QTYPE_KIND_VARIANT:
        case QTYPE_KIND_OPTION: {
            const QVariantTypeDescriptor *meta = (const QVariantTypeDescriptor *)d->extra;
            size_t n = meta ? meta->case_count : 0;
            labels = (const char **)quest_alloc_sized(sizeof(char *) * (n ? n : 1), &quest_layout_pointers);
            has_payload = (bool *)quest_alloc_sized(sizeof(bool) * (n ? n : 1), &quest_layout_ints);
            children = (int *)quest_alloc_sized(sizeof(int) * (n ? n : 1), &quest_layout_ints);
            for (size_t i = 0; i < n; ++i) {
                const QVariantCaseDescriptor *c = &meta->cases[i];
                labels[i] = d->kind == QTYPE_KIND_VARIANT ? quest_var_label(c->name, c->is_var) : c->name;
                has_payload[i] = c->payload_type != NULL;
                if (c->payload_type != NULL) children[child_count++] = quest_tg_ref(g, c->payload_type);
            }
            kind = d->kind == QTYPE_KIND_VARIANT ? QTN_VARIANT : QTN_OPTION;
            label_count = n;
            break;
        }
        case QTYPE_KIND_ARRAY: {
            const QArrayTypeDescriptor *meta = (const QArrayTypeDescriptor *)d->extra;
            if (meta == NULL) quest_raise_dynamic_error();
            children = (int *)quest_alloc_sized(sizeof(int), &quest_layout_ints);
            children[0] = quest_tg_ref(g, meta->element_type);
            kind = QTN_ARRAY;
            child_count = 1;
            break;
        }
        case QTYPE_KIND_FUN: {
            const QFunTypeDescriptor *meta = (const QFunTypeDescriptor *)d->extra;
            if (meta == NULL || meta->quantifier_count > 0) quest_raise_dynamic_error();
            size_t n = meta->param_count;
            labels = (const char **)quest_alloc_sized(sizeof(char *) * (n ? n : 1), &quest_layout_pointers);
            children = (int *)quest_alloc_sized(sizeof(int) * (n + 1), &quest_layout_ints);
            for (size_t i = 0; i < n; ++i) {
                const QFunParamDescriptor *p = &meta->params[i];
                labels[i] = p->is_var ? "var" : p->is_out ? "out" : "";
                children[i] = quest_tg_ref(g, p->type);
            }
            children[n] = quest_tg_ref(g, meta->result_type);
            kind = QTN_FUN;
            label_count = n;
            child_count = n + 1;
            break;
        }
        case QTYPE_KIND_EXCEPTION: {
            const QExceptionTypeDescriptor *meta = (const QExceptionTypeDescriptor *)d->extra;
            children = (int *)quest_alloc_sized(sizeof(int), &quest_layout_ints);
            children[0] = quest_tg_ref(g, meta != NULL ? meta->payload_type : &quest_type_Ok);
            kind = QTN_EXCEPTION;
            child_count = 1;
            break;
        }
        case QTYPE_KIND_OPAQUE: {
            labels = (const char **)quest_alloc_sized(sizeof(char *), &quest_layout_pointers);
            label_count = 1;
            if (quest_is_word_type(d)) {
                labels[0] = "uint64_t";
                kind = QTN_EXTERNAL;
                break;
            }
            /* A module abstract type: its global name, its arguments, and its
             * representation */
            const QOpaqueTypeDescriptor *meta = (const QOpaqueTypeDescriptor *)d->extra;
            size_t n = meta != NULL ? meta->arg_count : 0;
            labels[0] = d->name;
            children = (int *)quest_alloc_sized(sizeof(int) * (n + 1), &quest_layout_ints);
            for (size_t i = 0; i < n; ++i) children[i] = quest_tg_ref(g, meta->args[i]);
            children[n] = quest_tg_ref(g, quest_abstract_type_rep(d));
            kind = QTN_ABSTRACT;
            child_count = n + 1;
            break;
        }
        case QTYPE_KIND_AUTO: {
            /* Its bound, if it has one, then its components, whose types refer
             * to its parameter by param nodes */
            const QAutoTypeDescriptor *meta = (const QAutoTypeDescriptor *)d->extra;
            if (meta == NULL) quest_raise_dynamic_error();
            size_t n = meta->component_count, b = meta->bound != NULL ? 1 : 0;
            labels = (const char **)quest_alloc_sized(sizeof(char *) * (n ? n : 1), &quest_layout_pointers);
            children = (int *)quest_alloc_sized(sizeof(int) * (n + b ? n + b : 1), &quest_layout_ints);
            if (b) children[0] = quest_tg_ref(g, meta->bound);
            for (size_t i = 0; i < n; ++i) {
                const char *label = quest_var_label(meta->components[i].name, meta->components[i].is_var);
                quest_barrier(labels);
                labels[i] = label;
                children[b + i] = quest_tg_ref(g, meta->components[i].type);
            }
            kind = QTN_AUTO;
            label_count = n;
            child_count = n + b;
            break;
        }
        case QTYPE_KIND_BOUND_VAR: {
            char *index = (char *)quest_alloc_bytes(24);
            snprintf(index, 24, "%zu", (size_t)(d - quest_type_bound_vars));
            labels = (const char **)quest_alloc_sized(sizeof(char *), &quest_layout_pointers);
            labels[0] = index;
            kind = QTN_PARAM;
            label_count = 1;
            break;
        }
        default:
            quest_raise_dynamic_error();
    }
    QTypeNode *node = &g->nodes[index];
    quest_barrier(g->nodes);
    node->kind = kind;
    node->label_count = label_count;
    node->labels = labels;
    node->has_payload = has_payload;
    node->child_count = child_count;
    node->children = children;
    return index;
}

static void quest_tg_add_root(QTypeGraph *g, int ref) {
    if (g->root_count == g->root_cap) {
        size_t cap = g->root_cap ? g->root_cap * 2 : 8;
        int *roots = (int *)quest_alloc_sized(sizeof(int) * cap, &quest_layout_ints);
        if (g->root_count) memcpy(roots, g->roots, sizeof(int) * g->root_count);
        quest_barrier(g);
        g->roots = roots;
        g->root_cap = cap;
    }
    g->roots[g->root_count++] = ref;
}

static bool quest_tn_same_shape(const QTypeNode *a, const QTypeNode *b) {
    if (a->kind != b->kind || a->label_count != b->label_count || a->child_count != b->child_count) return false;
    for (size_t i = 0; i < a->label_count; ++i) {
        if (strcmp(a->labels[i], b->labels[i]) != 0) return false;
        if (a->has_payload != NULL && a->has_payload[i] != b->has_payload[i]) return false;
    }
    return true;
}

static int quest_tg_class_of(const int *cls, int ref) {
    return ref < 0 ? ref : cls[ref];
}

static void quest_tg_visit(QTypeGraph *g, int ref) {
    if (ref < 0 || g->number[g->cls[ref]] >= 0) return;
    g->number[g->cls[ref]] = (int)g->order_count;
    g->order[g->order_count++] = ref;
    const QTypeNode *node = &g->nodes[ref];
    for (size_t i = 0; i < node->child_count; ++i) quest_tg_visit(g, node->children[i]);
}

/* Merges structurally equivalent nodes (partition refinement from shapes to the
 * coarsest bisimulation) and numbers the classes in the order a depth-first
 * walk from the roots first reaches them */
static void quest_tg_canonicalize(QTypeGraph *g) {
    size_t n = g->count;
    int *cls = (int *)quest_alloc_sized(sizeof(int) * (n ? n : 1), &quest_layout_ints);
    int classes = 0;
    for (size_t i = 0; i < n; ++i) {
        cls[i] = -1;
        for (size_t j = 0; j < i; ++j) {
            if (quest_tn_same_shape(&g->nodes[i], &g->nodes[j])) { cls[i] = cls[j]; break; }
        }
        if (cls[i] < 0) cls[i] = classes++;
    }
    while (true) {
        int *next = (int *)quest_alloc_sized(sizeof(int) * (n ? n : 1), &quest_layout_ints);
        int next_classes = 0;
        for (size_t i = 0; i < n; ++i) {
            next[i] = -1;
            for (size_t j = 0; j < i && next[i] < 0; ++j) {
                if (cls[j] != cls[i]) continue;
                bool same = true;
                for (size_t k = 0; k < g->nodes[i].child_count && same; ++k) {
                    same = quest_tg_class_of(cls, g->nodes[i].children[k]) ==
                           quest_tg_class_of(cls, g->nodes[j].children[k]);
                }
                if (same) next[i] = next[j];
            }
            if (next[i] < 0) next[i] = next_classes++;
        }
        if (next_classes == classes) break;
        cls = next;
        classes = next_classes;
    }
    int *number = (int *)quest_alloc_sized(sizeof(int) * (classes ? classes : 1), &quest_layout_ints);
    for (int c = 0; c < classes; ++c) number[c] = -1;
    int *order = (int *)quest_alloc_sized(sizeof(int) * (classes ? classes : 1), &quest_layout_ints);
    quest_barrier(g);
    g->cls = cls;
    g->number = number;
    g->order = order;
    g->order_count = 0;
    for (size_t r = 0; r < g->root_count; ++r) quest_tg_visit(g, g->roots[r]);
}

static void quest_write_type_ref(QWriter *wr, const QTypeGraph *g, int ref) {
    if (ref < 0) {
        const char *name = quest_builtin_ref_names[-ref];
        quest_write_json_string(wr, name, strlen(name));
    } else {
        quest_write_int(wr, g->number[g->cls[ref]]);
    }
}

static void quest_write_type_table(QWriter *wr, const QTypeGraph *g) {
    quest_writer_put_char(wr, '[');
    for (size_t t = 0; t < g->order_count; ++t) {
        const QTypeNode *node = &g->nodes[g->order[t]];
        if (t > 0) quest_writer_put_char(wr, ',');
        if (node->kind == QTN_EXTERNAL) {
            quest_write_raw(wr, "{\"external\":");
            quest_write_json_string(wr, node->labels[0], strlen(node->labels[0]));
            quest_writer_put_char(wr, '}');
            continue;
        }
        if (node->kind == QTN_PARAM) {
            quest_write_raw(wr, "{\"param\":");
            quest_write_raw(wr, node->labels[0]);
            quest_writer_put_char(wr, '}');
            continue;
        }
        if (node->kind == QTN_AUTO) {
            size_t b = node->child_count - node->label_count;
            quest_write_raw(wr, "{\"auto\":{\"bound\":");
            if (b) {
                quest_write_type_ref(wr, g, node->children[0]);
            } else {
                quest_write_raw(wr, "null");
            }
            quest_write_raw(wr, ",\"components\":[");
            for (size_t i = 0; i < node->label_count; ++i) {
                if (i > 0) quest_writer_put_char(wr, ',');
                quest_writer_put_char(wr, '[');
                quest_write_json_string(wr, node->labels[i], strlen(node->labels[i]));
                quest_writer_put_char(wr, ',');
                quest_write_type_ref(wr, g, node->children[b + i]);
                quest_writer_put_char(wr, ']');
            }
            quest_write_raw(wr, "]}}");
            continue;
        }
        if (node->kind == QTN_ABSTRACT) {
            quest_write_raw(wr, "{\"abstract\":");
            quest_write_json_string(wr, node->labels[0], strlen(node->labels[0]));
            if (node->child_count > 1) {
                quest_write_raw(wr, ",\"args\":[");
                for (size_t i = 0; i + 1 < node->child_count; ++i) {
                    if (i > 0) quest_writer_put_char(wr, ',');
                    quest_write_type_ref(wr, g, node->children[i]);
                }
                quest_writer_put_char(wr, ']');
            }
            quest_write_raw(wr, ",\"rep\":");
            quest_write_type_ref(wr, g, node->children[node->child_count - 1]);
            quest_writer_put_char(wr, '}');
            continue;
        }
        quest_write_raw(wr, "{\"");
        quest_write_raw(wr, quest_type_node_names[node->kind]);
        quest_write_raw(wr, "\":");
        switch (node->kind) {
            case QTN_RECORD:
                quest_writer_put_char(wr, '{');
                for (size_t i = 0; i < node->label_count; ++i) {
                    if (i > 0) quest_writer_put_char(wr, ',');
                    quest_write_json_string(wr, node->labels[i], strlen(node->labels[i]));
                    quest_writer_put_char(wr, ':');
                    quest_write_type_ref(wr, g, node->children[i]);
                }
                quest_writer_put_char(wr, '}');
                break;
            case QTN_TUPLE:
                quest_writer_put_char(wr, '[');
                for (size_t i = 0; i < node->label_count; ++i) {
                    if (i > 0) quest_writer_put_char(wr, ',');
                    quest_writer_put_char(wr, '[');
                    quest_write_json_string(wr, node->labels[i], strlen(node->labels[i]));
                    quest_writer_put_char(wr, ',');
                    quest_write_type_ref(wr, g, node->children[i]);
                    quest_writer_put_char(wr, ']');
                }
                quest_writer_put_char(wr, ']');
                break;
            case QTN_VARIANT:
            case QTN_OPTION: {
                size_t child = 0;
                quest_writer_put_char(wr, '{');
                for (size_t i = 0; i < node->label_count; ++i) {
                    if (i > 0) quest_writer_put_char(wr, ',');
                    quest_write_json_string(wr, node->labels[i], strlen(node->labels[i]));
                    quest_writer_put_char(wr, ':');
                    if (node->has_payload[i]) {
                        quest_write_type_ref(wr, g, node->children[child++]);
                    } else {
                        quest_write_raw(wr, "null");
                    }
                }
                quest_writer_put_char(wr, '}');
                break;
            }
            case QTN_ARRAY:
            case QTN_EXCEPTION:
                quest_write_type_ref(wr, g, node->children[0]);
                break;
            case QTN_FUN:
                quest_write_raw(wr, "{\"params\":[");
                for (size_t i = 0; i < node->label_count; ++i) {
                    if (i > 0) quest_writer_put_char(wr, ',');
                    quest_writer_put_char(wr, '[');
                    quest_write_json_string(wr, node->labels[i], strlen(node->labels[i]));
                    quest_writer_put_char(wr, ',');
                    quest_write_type_ref(wr, g, node->children[i]);
                    quest_writer_put_char(wr, ']');
                }
                quest_write_raw(wr, "],\"result\":");
                quest_write_type_ref(wr, g, node->children[node->label_count]);
                quest_writer_put_char(wr, '}');
                break;
            default:
                break;
        }
        quest_writer_put_char(wr, '}');
    }
    quest_writer_put_char(wr, ']');
}

/* ------------------------------------------------------------------------- */
/* Writing: Sharing Scan (Pass 1) and Emission (Pass 2)                      */
/* ------------------------------------------------------------------------- */

/* The component values of an array: each element is its QVal form (records and
 * variants boxed) */
static QVal quest_array_element(const QArray *arr, const QTypeDescriptor *elem_desc, int64_t i) {
    (void)elem_desc;
    return arr->data[i];
}

/* The case of a variant or option value, and whether it is written as its bare
 * tag. A variant value is a QVariantVal; an option value is its tag followed by
 * the components of its case, laid out as the case's payload tuple type
 * (docs/c-representation.md), so they have no identity of their own and are
 * never shared. Either way the tag comes first. */
static const QVariantCaseDescriptor *quest_variant_case(const QTypeDescriptor *desc, const void *val, bool *bare) {
    const QVariantTypeDescriptor *meta = (const QVariantTypeDescriptor *)desc->extra;
    int64_t tag = val == NULL ? -1 : desc->kind == QTYPE_KIND_OPTION ? quest_option_tag(val) : *(const int64_t *)val;
    if (meta == NULL || tag < 0 || (size_t)tag >= meta->case_count) {
        quest_raise_dynamic_error();
    }
    const QVariantCaseDescriptor *c = &meta->cases[tag];
    *bare = c->payload_type == NULL || c->payload_type->kind == QTYPE_KIND_OK;
    if (!*bare && desc->kind == QTYPE_KIND_OPTION &&
        (c->payload_type->kind != QTYPE_KIND_TUPLE || c->payload_type->extra == NULL)) {
        quest_raise_dynamic_error();
    }
    return c;
}

/* A value stored as a type parameter (read from its slot in its QVal form, or
 * as a value of the parameter's bound): the value at its own type */
static const QTypeDescriptor *quest_unstore(const QTypeDescriptor *desc, QVal *val) {
    /* Generic code that gives its own type parameter, itself stored, to an
     * abstract type operator makes a stored descriptor of a stored one */
    while (desc != NULL && desc->kind == QTYPE_KIND_STORED) {
        const QStoredDescriptor *st = (const QStoredDescriptor *)desc->extra;
        if (st->storage != NULL) *val = quest_convert(*val, st->storage, st->type);
        desc = st->type;
    }
    return desc;
}

/* The type a value is written at: its own type (quest_unstore); for a value of
 * a module abstract type, held as a QVal as a value stored as a type parameter
 * is, its representation; and for a value of an auto type's parameter, the auto
 * value's witness */
static const QTypeDescriptor *quest_concrete(const QTypeDescriptor *desc, QVal *val) {
    desc = quest_unstore(desc, val);
    for (;;) {
        if (desc != NULL && desc->kind == QTYPE_KIND_OPAQUE && !quest_is_word_type(desc)) {
            desc = quest_unstore(quest_abstract_type_rep(desc), val);
        } else if (desc != NULL && desc->kind == QTYPE_KIND_BOUND_VAR) {
            desc = quest_unstore(quest_witness_of(desc), val);
        } else {
            return desc;
        }
    }
}

/* Finds the records, tuples, and arrays reached more than once, and adds the
 * types of dynamic values to the type graph, in the order they are written */
static void quest_scan_value(const QTypeDescriptor *desc, QVal val, QPtrTable *table, QTypeGraph *g) {
    desc = quest_concrete(desc, &val);
    if (desc == NULL) quest_raise_dynamic_error();
    switch (desc->kind) {
        case QTYPE_KIND_OPAQUE:  /* word.T */
        case QTYPE_KIND_INT:
        case QTYPE_KIND_REAL:
        case QTYPE_KIND_BOOL:
        case QTYPE_KIND_CHAR:
        case QTYPE_KIND_STRING:
        case QTYPE_KIND_OK:
            break;

        case QTYPE_KIND_AUTO: {
            const QAuto *a = (const QAuto *)val.p;
            if (a == NULL || a->type_desc == NULL) quest_raise_dynamic_error();
            quest_tg_add_root(g, quest_tg_ref(g, a->type_desc));
            if (quest_is_dynamic_type(desc)) {
                quest_scan_value(a->type_desc, quest_dynamic_component(a), table, g);
                break;
            }
            const QAutoTypeDescriptor *meta = (const QAutoTypeDescriptor *)desc->extra;
            quest_push_witness(a->type_desc);
            for (size_t i = 0; i < meta->component_count; ++i) {
                const QAutoComponentDescriptor *c = &meta->components[i];
                quest_scan_value(c->type, quest_slot_read((const char *)a->payload.p + c->offset), table, g);
            }
            --quest_witness_count;
            break;
        }

        case QTYPE_KIND_RECORD: {
            const QRecordVal *rec = (const QRecordVal *)val.p;
            if (rec == NULL || rec->val == NULL) quest_raise_dynamic_error();
            if (quest_ptr_insert_or_inc(table, rec->val)->count > 1) return;
            const QRecordTypeDescriptor *meta = (const QRecordTypeDescriptor *)desc->extra;
            for (size_t i = 0; meta != NULL && i < meta->field_count; ++i) {
                quest_scan_value(meta->fields[i].type, quest_record_field_value(*rec, desc, i), table, g);
            }
            break;
        }

        case QTYPE_KIND_ARRAY: {
            const QArray *arr = (const QArray *)val.p;
            if (arr == NULL) quest_raise_dynamic_error();
            if (quest_ptr_insert_or_inc(table, arr)->count > 1) return;
            const QArrayTypeDescriptor *meta = (const QArrayTypeDescriptor *)desc->extra;
            const QTypeDescriptor *elem_desc = meta ? meta->element_type : NULL;
            for (int64_t i = 0; i < arr->length; ++i) {
                quest_scan_value(elem_desc, quest_array_element(arr, elem_desc, i), table, g);
            }
            break;
        }

        case QTYPE_KIND_TUPLE: {
            const QTupleTypeDescriptor *meta = (const QTupleTypeDescriptor *)desc->extra;
            if (meta == NULL || meta->element_count == 0) break;
            const void *tup = val.p;
            if (tup == NULL) quest_raise_dynamic_error();
            /* A proxy is shared as the object it views */
            if (quest_ptr_insert_or_inc(table, quest_unproxy(tup))->count > 1) return;
            for (size_t i = 0; i < meta->element_count; ++i) {
                quest_scan_value(meta->elements[i].type, quest_tuple_element(tup, desc, i), table, g);
            }
            break;
        }

        case QTYPE_KIND_VARIANT:
        case QTYPE_KIND_OPTION: {
            bool bare;
            const QVariantCaseDescriptor *c = quest_variant_case(desc, val.p, &bare);
            if (bare) break;
            if (desc->kind == QTYPE_KIND_VARIANT) {
                quest_scan_value(c->payload_type, ((const QVariantVal *)val.p)->payload, table, g);
                break;
            }
            const QTupleTypeDescriptor *payload = (const QTupleTypeDescriptor *)c->payload_type->extra;
            for (size_t i = 0; i < payload->element_count; ++i) {
                quest_scan_value(payload->elements[i].type, quest_option_element(val.p, desc, i), table, g);
            }
            break;
        }

        default:
            /* Functions, exceptions, abstract types: not externable */
            quest_raise_dynamic_error();
    }
}

/* Writes the start of a record, tuple, or array: {"@ref":n} (returning true) if
 * it was written before, or else its "@id" when it is reached more than once */
static bool quest_emit_shared(const void *obj, QPtrTable *table, int *next_id, QWriter *wr, int *id) {
    *id = 0;
    QPtrNode *node = quest_ptr_find(table, obj);
    if (node == NULL || node->count <= 1) return false;
    if (node->id > 0) {
        quest_write_raw(wr, "{\"@ref\":");
        quest_write_int(wr, node->id);
        quest_writer_put_char(wr, '}');
        return true;
    }
    node->id = (*next_id)++;
    *id = node->id;
    return false;
}

/* Writes val, the QVal form of a value of type desc, to wr as JSON
 * (docs/dynamic.md §2.4): the second pass, after quest_scan_value has counted
 * in table the objects reached more than once and added to g the types of the
 * auto values inside. Base values are JSON scalars (a Char a one-character
 * string, Ok null, a word.T an unsigned integer); a record is an object of its
 * fields; a tuple or array an array of its elements; a variant or option case
 * without a payload its name, and one with a payload {name: payload}; an auto
 * value {"@type": type ref, "@value": v}, where v is the packaged value of a
 * dynamic value and the array of the components of any other. A record, tuple,
 * or array reached more than once is written in full at its first occurrence,
 * with an "@id" (a tuple or array wrapped as {"@id": n, "@items": [...]}), and
 * as {"@ref": n} at the others, which keeps shared structure shared and makes
 * cycles finite. next_id is the next "@id" to give. */
static void quest_emit_value(
    const QTypeDescriptor *desc, QVal val, QPtrTable *table, const QTypeGraph *g, int *next_id, QWriter *wr
) {
    desc = quest_concrete(desc, &val);
    if (desc == NULL) quest_raise_dynamic_error();
    switch (desc->kind) {
        case QTYPE_KIND_INT:
            quest_write_int(wr, val.i);
            break;

        case QTYPE_KIND_OPAQUE: {  /* word.T */
            char buf[32];
            snprintf(buf, sizeof(buf), "%" PRIu64, val.u);
            quest_write_raw(wr, buf);
            break;
        }

        case QTYPE_KIND_REAL:
            quest_write_real(wr, val.r);
            break;

        case QTYPE_KIND_BOOL:
            quest_write_raw(wr, val.i ? "true" : "false");
            break;

        case QTYPE_KIND_CHAR: {
            char ch = (char)val.i;
            quest_write_json_string(wr, &ch, 1);
            break;
        }

        case QTYPE_KIND_STRING: {
            const QString *s = (const QString *)val.p;
            quest_write_json_string(wr, s && s->data ? s->data : "", s && s->data ? (size_t)s->length : 0);
            break;
        }

        case QTYPE_KIND_OK:
            quest_write_raw(wr, "null");
            break;

        case QTYPE_KIND_AUTO: {
            const QAuto *a = (const QAuto *)val.p;
            QPtrNode *type_node = quest_ptr_find(&g->index, a->type_desc);
            quest_write_raw(wr, "{\"@type\":");
            int ref = type_node != NULL ? type_node->id - 1 : quest_tg_ref((QTypeGraph *)g, a->type_desc);
            quest_write_type_ref(wr, g, ref);
            quest_write_raw(wr, ",\"@value\":");
            if (quest_is_dynamic_type(desc)) {
                quest_emit_value(a->type_desc, quest_dynamic_component(a), table, g, next_id, wr);
            } else {
                /* Its components, at their types, which refer to the witness */
                const QAutoTypeDescriptor *meta = (const QAutoTypeDescriptor *)desc->extra;
                quest_push_witness(a->type_desc);
                quest_writer_put_char(wr, '[');
                for (size_t i = 0; i < meta->component_count; ++i) {
                    const QAutoComponentDescriptor *c = &meta->components[i];
                    if (i > 0) quest_writer_put_char(wr, ',');
                    QVal cv = quest_slot_read((const char *)a->payload.p + c->offset);
                    quest_emit_value(c->type, cv, table, g, next_id, wr);
                }
                quest_writer_put_char(wr, ']');
                --quest_witness_count;
            }
            quest_writer_put_char(wr, '}');
            break;
        }

        case QTYPE_KIND_RECORD: {
            const QRecordVal *rec = (const QRecordVal *)val.p;
            int id;
            if (quest_emit_shared(rec->val, table, next_id, wr, &id)) break;
            quest_writer_put_char(wr, '{');
            bool first = true;
            if (id > 0) {
                quest_write_raw(wr, "\"@id\":");
                quest_write_int(wr, id);
                first = false;
            }
            const QRecordTypeDescriptor *meta = (const QRecordTypeDescriptor *)desc->extra;
            for (size_t i = 0; meta != NULL && i < meta->field_count; ++i) {
                const QRecordFieldDescriptor *f = &meta->fields[i];
                if (!first) quest_writer_put_char(wr, ',');
                first = false;
                quest_write_json_string(wr, f->name, strlen(f->name));
                quest_writer_put_char(wr, ':');
                quest_emit_value(f->type, quest_record_field_value(*rec, desc, i), table, g, next_id, wr);
            }
            quest_writer_put_char(wr, '}');
            break;
        }

        case QTYPE_KIND_ARRAY:
        case QTYPE_KIND_TUPLE: {
            const QTupleTypeDescriptor *tup_meta =
                desc->kind == QTYPE_KIND_TUPLE ? (const QTupleTypeDescriptor *)desc->extra : NULL;
            if (desc->kind == QTYPE_KIND_TUPLE && (tup_meta == NULL || tup_meta->element_count == 0)) {
                quest_write_raw(wr, "[]");
                break;
            }
            int id;
            if (quest_emit_shared(quest_unproxy(val.p), table, next_id, wr, &id)) break;
            if (id > 0) {
                quest_write_raw(wr, "{\"@id\":");
                quest_write_int(wr, id);
                quest_write_raw(wr, ",\"@items\":");
            }
            quest_writer_put_char(wr, '[');
            if (desc->kind == QTYPE_KIND_ARRAY) {
                const QArray *arr = (const QArray *)val.p;
                const QTypeDescriptor *elem_desc = ((const QArrayTypeDescriptor *)desc->extra)->element_type;
                for (int64_t i = 0; i < arr->length; ++i) {
                    if (i > 0) quest_writer_put_char(wr, ',');
                    quest_emit_value(elem_desc, quest_array_element(arr, elem_desc, i), table, g, next_id, wr);
                }
            } else {
                for (size_t i = 0; i < tup_meta->element_count; ++i) {
                    if (i > 0) quest_writer_put_char(wr, ',');
                    quest_emit_value(tup_meta->elements[i].type, quest_tuple_element(val.p, desc, i), table, g, next_id, wr);
                }
            }
            quest_writer_put_char(wr, ']');
            if (id > 0) quest_writer_put_char(wr, '}');
            break;
        }

        case QTYPE_KIND_VARIANT:
        case QTYPE_KIND_OPTION: {
            bool bare;
            const QVariantCaseDescriptor *c = quest_variant_case(desc, val.p, &bare);
            if (bare) {
                quest_write_json_string(wr, c->name, strlen(c->name));
                break;
            }
            quest_writer_put_char(wr, '{');
            quest_write_json_string(wr, c->name, strlen(c->name));
            quest_writer_put_char(wr, ':');
            if (desc->kind == QTYPE_KIND_VARIANT) {
                quest_emit_value(c->payload_type, ((const QVariantVal *)val.p)->payload, table, g, next_id, wr);
            } else {
                const QTupleTypeDescriptor *payload = (const QTupleTypeDescriptor *)c->payload_type->extra;
                quest_writer_put_char(wr, '[');
                for (size_t i = 0; i < payload->element_count; ++i) {
                    if (i > 0) quest_writer_put_char(wr, ',');
                    quest_emit_value(payload->elements[i].type, quest_option_element(val.p, desc, i), table, g, next_id, wr);
                }
                quest_writer_put_char(wr, ']');
            }
            quest_writer_put_char(wr, '}');
            break;
        }

        default:
            quest_raise_dynamic_error();
    }
}

/* ------------------------------------------------------------------------- */
/* Public Serialization Interface                                            */
/* ------------------------------------------------------------------------- */

/* Writing and reading a dynamic value build a type graph, tables by address,
 * a parsed tree, and descriptors, each of many objects stored into one
 * another between allocations, all of them live until the operation ends: no
 * collection runs meanwhile (quest_gc_hold) */
static void quest_dynamic_extern_held(QWriter *wr, const QAuto *d);
void quest_dynamic_extern(QWriter *wr, const QAuto *d) {
    quest_gc_hold();
    quest_dynamic_extern_held(wr, d);
    quest_gc_release();
}

static void quest_dynamic_extern_held(QWriter *wr, const QAuto *d) {
    if (wr == NULL || wr->is_closed || wr->file == NULL || d == NULL || d->type_desc == NULL) {
        quest_raise_dynamic_error();
    }
    QVal value = quest_dynamic_component(d);
    quest_witness_count = 0;

    QPtrTable *table = (QPtrTable *)quest_alloc_sized(sizeof(QPtrTable), &quest_layout_pointers);
    QTypeGraph *g = (QTypeGraph *)quest_alloc_words(sizeof(QTypeGraph) / sizeof(uintptr_t));
    memset(table, 0, sizeof(*table));
    memset(g, 0, sizeof(*g));

    int root = quest_tg_ref(g, d->type_desc);
    quest_tg_add_root(g, root);
    quest_scan_value(d->type_desc, value, table, g);
    quest_tg_canonicalize(g);

    quest_write_raw(wr, "{\"quest\":1,\"types\":");
    quest_write_type_table(wr, g);
    quest_write_raw(wr, ",\"type\":");
    quest_write_type_ref(wr, g, root);
    quest_write_raw(wr, ",\"value\":");
    int next_id = 1;
    quest_emit_value(d->type_desc, value, table, g, &next_id, wr);
    quest_writer_put_char(wr, '}');
}

/* ------------------------------------------------------------------------- */
/* Reading: Streaming JSON Parser                                            */
/* ------------------------------------------------------------------------- */

typedef enum QJsonKind {
    QJSON_NULL,
    QJSON_BOOL,
    QJSON_INT,
    QJSON_BIGINT,  /* an integer past an Int's range: a word's value or a real's, by its text */
    QJSON_REAL,
    QJSON_STRING,
    QJSON_ARRAY,
    QJSON_OBJECT,
} QJsonKind;

typedef struct QJsonValue QJsonValue;

typedef struct QJsonKeyValue {
    const char *key;
    QJsonValue *val;
} QJsonKeyValue;

struct QJsonValue {
    QJsonKind   kind;
    const char *text;  /* an integer's digits, for values read as unsigned (word.T) */
    union {
        bool   b;
        int64_t i;
        double  r;
        struct {
            const char *str;
            size_t      len;
        } s;
        struct {
            QJsonValue **items;
            size_t       count;
        } a;
        struct {
            QJsonKeyValue *entries;
            size_t         count;
        } o;
    } u;
};

/* A reader of one document's text, which quest_json_take took whole from the
 * stream before any of it was parsed, so that a document refused for any
 * reason leaves the stream just after it, and the next read starts at the next
 * document (docs/dynamic.md section 2.1). refused notes a refusal of
 * well-formed JSON (a repeated key, an escape that gives no character, a
 * number too long to read) found mid-parse, which raises when the parse is
 * done */
typedef struct QJsonReader {
    const char *text;
    size_t      length;
    size_t      pos;
    bool        refused;
} QJsonReader;

static int quest_json_peek(QJsonReader *jr) {
    return jr->pos < jr->length ? (int)(unsigned char)jr->text[jr->pos] : -1;
}

static int quest_json_next(QJsonReader *jr) {
    int ch = quest_json_peek(jr);
    if (ch != -1) jr->pos++;
    return ch;
}

/* Appends ch to the text being taken, which grows by doubling */
static void quest_json_take_char(char **text, size_t *cap, size_t *length, int ch) {
    if (*length == *cap) {
        char *more = (char *)quest_alloc_bytes(*cap * 2);
        memcpy(more, *text, *length);
        *text = more;
        *cap *= 2;
    }
    (*text)[(*length)++] = (char)ch;
}

static bool quest_json_is_space(int ch) { return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'; }

/* Takes one value's text from rd for jr to parse, a character at a time and no
 * further, as util/json's read does, so that every reader leaves a stream at
 * the same place whatever it then makes of the text (docs/dynamic.md section
 * 2.1): an object or array to the bracket that closes it, counting the brackets
 * it nests and ignoring those in strings; a string to its closing quote;
 * anything else to whitespace, a comma, or a closing bracket, which is read
 * too. Raises dynamic.error if the stream ends first */
static void quest_json_take(QReader *rd, QJsonReader *jr) {
    size_t cap = 256;
    size_t length = 0;
    char *text = (char *)quest_alloc_bytes(cap);
    int ch;
    do {
        if (!quest_reader_more(rd)) quest_raise_dynamic_error();
        ch = (int)(unsigned char)quest_reader_get_char(rd);
    } while (quest_json_is_space(ch));
    quest_json_take_char(&text, &cap, &length, ch);
    if (ch == '{' || ch == '[' || ch == '"') {
        size_t depth = ch == '"' ? 0 : 1;
        bool in_string = ch == '"';
        bool escaped = false;
        while (depth > 0 || in_string) {
            if (!quest_reader_more(rd)) quest_raise_dynamic_error();
            int d = (int)(unsigned char)quest_reader_get_char(rd);
            quest_json_take_char(&text, &cap, &length, d);
            if (in_string) {
                if (escaped) escaped = false;
                else if (d == '\\') escaped = true;
                else if (d == '"') in_string = false;
            } else if (d == '"') {
                in_string = true;
            } else if (d == '{' || d == '[') {
                depth++;
            } else if (d == '}' || d == ']') {
                depth--;
            }
        }
    } else {
        while (quest_reader_more(rd)) {
            int d = (int)(unsigned char)quest_reader_get_char(rd);
            if (quest_json_is_space(d) || d == ',' || d == ']' || d == '}') break;
            quest_json_take_char(&text, &cap, &length, d);
        }
    }
    jr->text = text;
    jr->length = length;
    jr->pos = 0;
    jr->refused = false;
}

static void quest_json_skip_ws(QJsonReader *jr) {
    int ch;
    while ((ch = quest_json_peek(jr)) != -1 && quest_json_is_space(ch)) quest_json_next(jr);
}

static QJsonValue *quest_parse_json_value(QJsonReader *jr);

static QJsonValue *quest_parse_json_string(QJsonReader *jr) {
    quest_json_next(jr); /* consume opening quote */
    size_t cap = 32;
    size_t len = 0;
    char *buf = (char *)quest_alloc_bytes(cap);

    while (1) {
        int ch = quest_json_next(jr);
        if (ch == -1) quest_raise_dynamic_error();
        if (ch == '"') break;
        /* A control character is written with an escape: JSON has none raw
         * in a string, and the other readers refuse one */
        if (ch < 0x20) jr->refused = true;
        if (ch == '\\') {
            int esc = quest_json_next(jr);
            if (esc == -1) quest_raise_dynamic_error();
            switch (esc) {
                case '"':  ch = '"'; break;
                case '\\': ch = '\\'; break;
                case '/':  ch = '/'; break;
                case 'b':  ch = '\b'; break;
                case 'f':  ch = '\f'; break;
                case 'n':  ch = '\n'; break;
                case 'r':  ch = '\r'; break;
                case 't':  ch = '\t'; break;
                case 'u': {
                    unsigned int hex = 0;
                    for (int i = 0; i < 4; ++i) {
                        int h = quest_json_next(jr);
                        if (h >= '0' && h <= '9') hex = (hex << 4) | (h - '0');
                        else if (h >= 'a' && h <= 'f') hex = (hex << 4) | (h - 'a' + 10);
                        else if (h >= 'A' && h <= 'F') hex = (hex << 4) | (h - 'A' + 10);
                        else quest_raise_dynamic_error();
                    }
                    /* A character is a byte, so an escape above \u00ff gives
                     * none */
                    if (hex > 0xFF) jr->refused = true;
                    ch = (int)hex;
                    break;
                }
                default: quest_raise_dynamic_error();
            }
        }
        if (len + 1 >= cap) {
            cap *= 2;
            char *nb = (char *)quest_alloc_bytes(cap);
            memcpy(nb, buf, len);
            buf = nb;
        }
        buf[len++] = (char)ch;
    }
    buf[len] = '\0';
    QJsonValue *val = (QJsonValue *)quest_alloc(sizeof(QJsonValue), &quest_layout_json_value);
    val->kind = QJSON_STRING;
    val->u.s.str = buf;
    val->u.s.len = len;
    return val;
}

/* Whether s is one JSON number and nothing more: -? (0 | [1-9][0-9]*)
 * (. [0-9]+)? ([eE] [+-]? [0-9]+)? */
static bool quest_json_is_number(const char *s) {
    if (*s == '-') s++;
    if (*s == '0') {
        s++;
    } else if (*s >= '1' && *s <= '9') {
        while (*s >= '0' && *s <= '9') s++;
    } else {
        return false;
    }
    if (*s == '.') {
        s++;
        if (*s < '0' || *s > '9') return false;
        while (*s >= '0' && *s <= '9') s++;
    }
    if (*s == 'e' || *s == 'E') {
        s++;
        if (*s == '+' || *s == '-') s++;
        if (*s < '0' || *s > '9') return false;
        while (*s >= '0' && *s <= '9') s++;
    }
    return *s == '\0';
}

/* A number: the characters a number may hold are gathered, and must be one
 * JSON number whole (strtoll and strtod would read a prefix of 1-2, 012, or
 * 1.5.2, and did). An integer past an Int's range is a kind of its own, which
 * is refused wherever an Int is wanted */
static QJsonValue *quest_parse_json_number(QJsonReader *jr) {
    char buf[128];
    size_t len = 0;
    bool is_real = false;

    int ch = quest_json_peek(jr);
    if (ch == '-') {
        buf[len++] = (char)quest_json_next(jr);
    }
    while ((ch = quest_json_peek(jr)) != -1) {
        if ((ch >= '0' && ch <= '9') || ch == '+' || ch == '-' || ch == '.' || ch == 'e' || ch == 'E') {
            if (ch == '.' || ch == 'e' || ch == 'E') is_real = true;
            quest_json_next(jr);
            if (len + 1 < sizeof(buf)) buf[len++] = (char)ch;
            else jr->refused = true;
        } else {
            break;
        }
    }
    buf[len] = '\0';
    if (!jr->refused && !quest_json_is_number(buf)) quest_raise_dynamic_error();
    QJsonValue *val = (QJsonValue *)quest_alloc(sizeof(QJsonValue), &quest_layout_json_value);
    char *endptr = NULL;
    if (is_real) {
        val->kind = QJSON_REAL;
        val->u.r = strtod(buf, &endptr);
    } else {
        errno = 0;
        val->u.i = (int64_t)strtoll(buf, &endptr, 10);
        val->kind = errno == ERANGE ? QJSON_BIGINT : QJSON_INT;
        char *text = (char *)quest_alloc_bytes(len + 1);
        memcpy(text, buf, len + 1);
        quest_barrier(val);
        val->text = text;
    }
    if (endptr == buf) quest_raise_dynamic_error();
    return val;
}

static QJsonValue *quest_parse_json_object(QJsonReader *jr) {
    quest_json_next(jr); /* consume '{' */
    size_t cap = 8;
    size_t count = 0;
    QJsonKeyValue *entries = (QJsonKeyValue *)quest_alloc_sized(sizeof(QJsonKeyValue) * cap, &quest_layout_json_pairs);

    quest_json_skip_ws(jr);
    if (quest_json_peek(jr) == '}') {
        quest_json_next(jr);
        QJsonValue *val = (QJsonValue *)quest_alloc(sizeof(QJsonValue), &quest_layout_json_value);
        val->kind = QJSON_OBJECT;
        val->u.o.entries = entries;
        val->u.o.count = 0;
        return val;
    }

    while (1) {
        quest_json_skip_ws(jr);
        if (quest_json_peek(jr) != '"') quest_raise_dynamic_error();
        QJsonValue *key_node = quest_parse_json_string(jr);
        /* A repeated key is an error, as in every reader (docs/dynamic.md
         * section 2.1): which of its values a reader took would differ */
        for (size_t i = 0; i < count; ++i) {
            if (strcmp(entries[i].key, key_node->u.s.str) == 0) jr->refused = true;
        }
        quest_json_skip_ws(jr);
        if (quest_json_next(jr) != ':') quest_raise_dynamic_error();
        quest_json_skip_ws(jr);
        QJsonValue *val_node = quest_parse_json_value(jr);

        if (count >= cap) {
            cap *= 2;
            QJsonKeyValue *ne = (QJsonKeyValue *)quest_alloc_sized(sizeof(QJsonKeyValue) * cap, &quest_layout_json_pairs);
            memcpy(ne, entries, sizeof(QJsonKeyValue) * count);
            entries = ne;
        }
        quest_barrier(entries);
        entries[count].key = key_node->u.s.str;
        entries[count].val = val_node;
        count++;

        quest_json_skip_ws(jr);
        int sep = quest_json_next(jr);
        if (sep == '}') break;
        if (sep == ',') continue;
        quest_raise_dynamic_error();
    }

    QJsonValue *val = (QJsonValue *)quest_alloc(sizeof(QJsonValue), &quest_layout_json_value);
    val->kind = QJSON_OBJECT;
    val->u.o.entries = entries;
    val->u.o.count = count;
    return val;
}

static QJsonValue *quest_parse_json_array(QJsonReader *jr) {
    quest_json_next(jr); /* consume '[' */
    size_t cap = 8;
    size_t count = 0;
    QJsonValue **items = (QJsonValue **)quest_alloc_sized(sizeof(QJsonValue *) * cap, &quest_layout_pointers);

    quest_json_skip_ws(jr);
    if (quest_json_peek(jr) == ']') {
        quest_json_next(jr);
        QJsonValue *val = (QJsonValue *)quest_alloc(sizeof(QJsonValue), &quest_layout_json_value);
        val->kind = QJSON_ARRAY;
        val->u.a.items = items;
        val->u.a.count = 0;
        return val;
    }

    while (1) {
        quest_json_skip_ws(jr);
        QJsonValue *item = quest_parse_json_value(jr);
        if (count >= cap) {
            cap *= 2;
            QJsonValue **ni = (QJsonValue **)quest_alloc_sized(sizeof(QJsonValue *) * cap, &quest_layout_pointers);
            memcpy(ni, items, sizeof(QJsonValue *) * count);
            items = ni;
        }
        quest_barrier(items);
        items[count++] = item;

        quest_json_skip_ws(jr);
        int sep = quest_json_next(jr);
        if (sep == ']') break;
        if (sep == ',') continue;
        quest_raise_dynamic_error();
    }

    QJsonValue *val = (QJsonValue *)quest_alloc(sizeof(QJsonValue), &quest_layout_json_value);
    val->kind = QJSON_ARRAY;
    val->u.a.items = items;
    val->u.a.count = count;
    return val;
}

static QJsonValue *quest_parse_json_value(QJsonReader *jr) {
    quest_json_skip_ws(jr);
    int ch = quest_json_peek(jr);
    if (ch == -1) quest_raise_dynamic_error();

    if (ch == '{') return quest_parse_json_object(jr);
    if (ch == '[') return quest_parse_json_array(jr);
    if (ch == '"') return quest_parse_json_string(jr);
    if ((ch >= '0' && ch <= '9') || ch == '-') return quest_parse_json_number(jr);

    if (ch == 't') {
        const char *t = "true";
        for (int i = 0; t[i]; ++i) {
            if (quest_json_next(jr) != t[i]) quest_raise_dynamic_error();
        }
        QJsonValue *val = (QJsonValue *)quest_alloc(sizeof(QJsonValue), &quest_layout_json_value);
        val->kind = QJSON_BOOL;
        val->u.b = true;
        return val;
    }
    if (ch == 'f') {
        const char *f = "false";
        for (int i = 0; f[i]; ++i) {
            if (quest_json_next(jr) != f[i]) quest_raise_dynamic_error();
        }
        QJsonValue *val = (QJsonValue *)quest_alloc(sizeof(QJsonValue), &quest_layout_json_value);
        val->kind = QJSON_BOOL;
        val->u.b = false;
        return val;
    }
    if (ch == 'n') {
        const char *n = "null";
        for (int i = 0; n[i]; ++i) {
            if (quest_json_next(jr) != n[i]) quest_raise_dynamic_error();
        }
        QJsonValue *val = (QJsonValue *)quest_alloc(sizeof(QJsonValue), &quest_layout_json_value);
        val->kind = QJSON_NULL;
        return val;
    }

    quest_raise_dynamic_error();
    return NULL;
}

static QJsonValue *quest_json_obj_get(const QJsonValue *obj, const char *key) {
    if (obj == NULL || obj->kind != QJSON_OBJECT) return NULL;
    for (size_t i = 0; i < obj->u.o.count; ++i) {
        if (strcmp(obj->u.o.entries[i].key, key) == 0) {
            return obj->u.o.entries[i].val;
        }
    }
    return NULL;
}

/* ------------------------------------------------------------------------- */
/* Reading: Type Tables                                                      */
/* ------------------------------------------------------------------------- */

typedef struct QTypeTable {
    size_t            count;
    QJsonValue      **nodes;
    QTypeDescriptor **descs;
} QTypeTable;

static const char *quest_label_name(const char *label, bool *is_var) {
    if (strncmp(label, "var ", 4) == 0) { *is_var = true; return label + 4; }
    if (strcmp(label, "var") == 0) { *is_var = true; return ""; }
    *is_var = false;
    return label;
}

/* The one key and value of a type node */
static QJsonKeyValue *quest_type_node_entry(QJsonValue *node) {
    if (node == NULL || node->kind != QJSON_OBJECT || node->u.o.count != 1) quest_raise_dynamic_error();
    return &node->u.o.entries[0];
}

static const QTypeDescriptor *quest_table_ref(const QTypeTable *t, const QJsonValue *ref) {
    if (ref == NULL) quest_raise_dynamic_error();
    if (ref->kind == QJSON_INT) {
        if (ref->u.i < 0 || (uint64_t)ref->u.i >= t->count) quest_raise_dynamic_error();
        return t->descs[ref->u.i];
    }
    if (ref->kind != QJSON_STRING) quest_raise_dynamic_error();
    const char *name = ref->u.s.str;
    if (strcmp(name, "Ok") == 0) return &quest_type_Ok;
    if (strcmp(name, "Bool") == 0) return &quest_type_Bool;
    if (strcmp(name, "Char") == 0) return &quest_type_Char;
    if (strcmp(name, "String") == 0) return &quest_type_String;
    if (strcmp(name, "Int") == 0) return &quest_type_Int;
    if (strcmp(name, "Real") == 0) return &quest_type_Real;
    if (strcmp(name, "Dynamic") == 0) return &quest_type_Dynamic_read;
    quest_raise_dynamic_error();
    return NULL;
}

static void quest_fill_record_desc(const QTypeTable *t, QTypeDescriptor *desc, QJsonValue *body) {
    if (body->kind != QJSON_OBJECT) quest_raise_dynamic_error();
    size_t n = body->u.o.count;
    QRecordTypeDescriptor *meta =
        (QRecordTypeDescriptor *)quest_alloc(sizeof(QRecordTypeDescriptor) + sizeof(QRecordFieldDescriptor) * n,
                                             &quest_layout_record_descriptor);
    QRecordFieldDescriptor *fields = (QRecordFieldDescriptor *)meta->fields;
    /* Fields in name order (insertion sort) */
    for (size_t i = 0; i < n; ++i) {
        bool is_var;
        const char *name = quest_label_name(body->u.o.entries[i].key, &is_var);
        QRecordFieldDescriptor f = { .name = name, .type = quest_table_ref(t, body->u.o.entries[i].val),
                                     .offset = 0, .is_var = is_var };
        size_t j = i;
        while (j > 0 && strcmp(fields[j - 1].name, name) > 0) {
            fields[j] = fields[j - 1];
            --j;
        }
        fields[j] = f;
    }
    /* Fields follow the record header, one slot (a word) each, as in compiled
     * record structs */
    for (size_t i = 0; i < n; ++i) fields[i].offset = sizeof(QRecordHeader) + i * sizeof(QVal);
    meta->field_count = n;
    desc->size = sizeof(QRecordHeader) + n * sizeof(QVal);
    desc->alignment = sizeof(void *);
    quest_barrier(desc);
    desc->extra = meta;
}

static void quest_fill_tuple_desc(const QTypeTable *t, QTypeDescriptor *desc, QJsonValue *body) {
    if (body->kind != QJSON_ARRAY) quest_raise_dynamic_error();
    size_t n = body->u.a.count;
    QTupleTypeDescriptor *meta =
        (QTupleTypeDescriptor *)quest_alloc(sizeof(QTupleTypeDescriptor) + sizeof(QTupleElementDescriptor) * n,
                                            &quest_layout_tuple_descriptor);
    QTupleElementDescriptor *elems = (QTupleElementDescriptor *)meta->elements;
    for (size_t i = 0; i < n; ++i) {
        QJsonValue *pair = body->u.a.items[i];
        if (pair->kind != QJSON_ARRAY || pair->u.a.count != 2 || pair->u.a.items[0]->kind != QJSON_STRING) {
            quest_raise_dynamic_error();
        }
        bool is_var;
        const char *name = quest_label_name(pair->u.a.items[0]->u.s.str, &is_var);
        /* A component's name is one component's, var or not */
        for (size_t j = 0; j < i && name[0]; ++j) {
            if (elems[j].name != NULL && strcmp(elems[j].name, name) == 0) quest_raise_dynamic_error();
        }
        elems[i].name = name[0] ? name : NULL;
        elems[i].is_var = is_var;
        elems[i].type = quest_table_ref(t, pair->u.a.items[1]);
        /* One slot (a word) each, as in compiled tuple structs */
        elems[i].offset = i * sizeof(QVal);
    }
    meta->element_count = n;
    desc->size = n ? n * sizeof(QVal) : sizeof(void *);
    desc->alignment = sizeof(void *);
    quest_barrier(desc);
    desc->extra = meta;
}

static void quest_fill_variant_desc(const QTypeTable *t, QTypeDescriptor *desc, QJsonValue *body) {
    if (body->kind != QJSON_OBJECT) quest_raise_dynamic_error();
    size_t n = body->u.o.count;
    QVariantTypeDescriptor *meta =
        (QVariantTypeDescriptor *)quest_alloc(sizeof(QVariantTypeDescriptor) + sizeof(QVariantCaseDescriptor) * n,
                                              &quest_layout_variant_descriptor);
    QVariantCaseDescriptor *cases = (QVariantCaseDescriptor *)meta->cases;
    for (size_t i = 0; i < n; ++i) {
        bool is_var = false;
        const char *label = body->u.o.entries[i].key;
        cases[i].name = desc->kind == QTYPE_KIND_VARIANT ? quest_label_name(label, &is_var) : label;
        cases[i].is_var = is_var;
        QJsonValue *ref = body->u.o.entries[i].val;
        cases[i].payload_type = ref->kind == QJSON_NULL ? NULL : quest_table_ref(t, ref);
        /* An option case's components are a tuple type, stored in place in the
         * option value */
        if (desc->kind == QTYPE_KIND_OPTION && cases[i].payload_type != NULL &&
            cases[i].payload_type->kind != QTYPE_KIND_TUPLE) {
            quest_raise_dynamic_error();
        }
    }
    /* Compiled code numbers cases in the order of their names, whatever order a
       type lists them in, so the cases are sorted (by insertion: there are few)
       and numbered as compiled code numbers them */
    for (size_t i = 1; i < n; ++i) {
        QVariantCaseDescriptor c = cases[i];
        size_t j = i;
        for (; j > 0 && strcmp(cases[j - 1].name, c.name) > 0; --j) cases[j] = cases[j - 1];
        cases[j] = c;
    }
    for (size_t i = 0; i < n; ++i) cases[i].tag_index = (int64_t)i;
    meta->case_count = n;
    desc->size = desc->kind == QTYPE_KIND_OPTION ? sizeof(int64_t) : sizeof(QVariantVal);
    quest_barrier(desc);
    desc->extra = meta;
}

static void quest_fill_fun_desc(const QTypeTable *t, QTypeDescriptor *desc, QJsonValue *body) {
    QJsonValue *params = quest_json_obj_get(body, "params");
    QJsonValue *result = quest_json_obj_get(body, "result");
    if (params == NULL || params->kind != QJSON_ARRAY || result == NULL) quest_raise_dynamic_error();
    size_t n = params->u.a.count;
    QFunTypeDescriptor *meta =
        (QFunTypeDescriptor *)quest_alloc(sizeof(QFunTypeDescriptor) + sizeof(QFunParamDescriptor) * n,
                                          &quest_layout_fun_descriptor);
    QFunParamDescriptor *ps = (QFunParamDescriptor *)meta->params;
    for (size_t i = 0; i < n; ++i) {
        QJsonValue *pair = params->u.a.items[i];
        if (pair->kind != QJSON_ARRAY || pair->u.a.count != 2 || pair->u.a.items[0]->kind != QJSON_STRING) {
            quest_raise_dynamic_error();
        }
        const char *mode = pair->u.a.items[0]->u.s.str;
        if (strcmp(mode, "") != 0 && strcmp(mode, "var") != 0 && strcmp(mode, "out") != 0) {
            quest_raise_dynamic_error();
        }
        ps[i].type = quest_table_ref(t, pair->u.a.items[1]);
        ps[i].is_var = strcmp(mode, "var") == 0;
        ps[i].is_out = strcmp(mode, "out") == 0;
    }
    meta->param_count = n;
    meta->result_type = quest_table_ref(t, result);
    meta->adapt = NULL;
    meta->invoke = NULL;
    meta->quantifier_count = 0;
    meta->quantifier_bounds = NULL;
    desc->size = sizeof(QClosure *);
    quest_barrier(desc);
    desc->extra = meta;
}

/* The descriptor of an abstract node, {"abstract": name, "args": [ref, ...],
 * "rep": ref}: an opaque descriptor named by the type's global name, whose
 * representation is checked once the whole table is built */
static QTypeDescriptor *quest_new_abstract_desc(QJsonValue *node) {
    QJsonValue *name = quest_json_obj_get(node, "abstract");
    QJsonValue *args = quest_json_obj_get(node, "args");
    if (name == NULL || name->kind != QJSON_STRING || quest_json_obj_get(node, "rep") == NULL ||
        node->u.o.count != (args != NULL ? 3u : 2u) ||
        (args != NULL && (args->kind != QJSON_ARRAY || args->u.a.count == 0))) {
        quest_raise_dynamic_error();
    }
    QOpaqueTypeDescriptor *meta = (QOpaqueTypeDescriptor *)quest_alloc(sizeof(QOpaqueTypeDescriptor),
                                                                       &quest_layout_opaque_descriptor);
    QTypeDescriptor *desc = (QTypeDescriptor *)quest_alloc(sizeof(QTypeDescriptor), &quest_layout_descriptor);
    desc->kind = QTYPE_KIND_OPAQUE;
    desc->name = name->u.s.str;
    desc->size = sizeof(QVal);
    desc->alignment = sizeof(QVal);
    desc->is_subtype = quest_is_subtype;
    desc->extra = meta;
    return desc;
}

static void quest_fill_abstract_desc(const QTypeTable *t, QTypeDescriptor *desc, QJsonValue *node) {
    QOpaqueTypeDescriptor *meta = (QOpaqueTypeDescriptor *)desc->extra;
    QJsonValue *args = quest_json_obj_get(node, "args");
    size_t n = args != NULL ? args->u.a.count : 0;
    const QTypeDescriptor **arg_descs = (const QTypeDescriptor **)quest_alloc_sized(sizeof(QTypeDescriptor *) * (n + 1),
                                                                                 &quest_layout_pointers);
    for (size_t i = 0; i < n; ++i) arg_descs[i] = quest_table_ref(t, args->u.a.items[i]);
    quest_barrier(meta);
    meta->arg_count = n;
    meta->args = arg_descs;
    meta->rep = quest_table_ref(t, quest_json_obj_get(node, "rep"));
}

/* Checks an abstract type's recorded representation (docs/dynamic.md §2.3): a
 * linked module's type must have the representation the module registers, and
 * then has it (in the layout the program holds its values in); the type of a
 * module the program does not link keeps the recorded representation */
static void quest_check_abstract_desc(QTypeDescriptor *desc) {
    QOpaqueTypeDescriptor *meta = (QOpaqueTypeDescriptor *)desc->extra;
    bool registered;
    const QTypeDescriptor *rep = quest_registered_abstract_rep(desc->name, meta->arg_count, meta->args, &registered);
    if (!registered) return;
    if (rep == NULL || !quest_is_subtype(rep, meta->rep) || !quest_is_subtype(meta->rep, rep)) {
        quest_raise_dynamic_error();
    }
    meta->rep = NULL;
}

/* An auto type: {"bound": TypeRef | null, "components": [[label, TypeRef],
 * ...]}, its components in slots in order, as compiled code lays them out */
static void quest_fill_auto_desc(const QTypeTable *t, QTypeDescriptor *desc, QJsonValue *body) {
    if (body == NULL || body->kind != QJSON_OBJECT || body->u.o.count != 2) quest_raise_dynamic_error();
    QJsonValue *bound = quest_json_obj_get(body, "bound");
    QJsonValue *comps = quest_json_obj_get(body, "components");
    if (bound == NULL || comps == NULL || comps->kind != QJSON_ARRAY) quest_raise_dynamic_error();
    size_t n = comps->u.a.count;
    QAutoTypeDescriptor *meta =
        (QAutoTypeDescriptor *)quest_alloc(sizeof(QAutoTypeDescriptor) + sizeof(QAutoComponentDescriptor) * n,
                                           &quest_layout_auto_descriptor);
    meta->bound = bound->kind == QJSON_NULL ? NULL : quest_table_ref(t, bound);
    meta->payload_size = sizeof(QVal) * n;
    meta->component_count = n;
    for (size_t i = 0; i < n; ++i) {
        QJsonValue *c = comps->u.a.items[i];
        if (c->kind != QJSON_ARRAY || c->u.a.count != 2 || c->u.a.items[0]->kind != QJSON_STRING) {
            quest_raise_dynamic_error();
        }
        QAutoComponentDescriptor *comp = (QAutoComponentDescriptor *)&meta->components[i];
        comp->name = quest_label_name(c->u.a.items[0]->u.s.str, &comp->is_var);
        for (size_t j = 0; j < i && comp->name[0]; ++j) {
            if (strcmp(meta->components[j].name, comp->name) == 0) quest_raise_dynamic_error();
        }
        comp->type = quest_table_ref(t, c->u.a.items[1]);
        comp->offset = sizeof(QVal) * i;
    }
    quest_barrier(desc);
    desc->extra = meta;
}

/* Builds a descriptor for every node of a type table: first each node's kind
 * (which determines how a component of that type is stored), then the nodes'
 * contents, which may refer to any node, and then checks the representations of
 * abstract types, which may refer to nodes after them */
static QTypeTable *quest_read_type_table(QJsonValue *types) {
    if (types == NULL || types->kind != QJSON_ARRAY) quest_raise_dynamic_error();
    size_t count = types->u.a.count;
    QTypeDescriptor **descs = (QTypeDescriptor **)quest_alloc_sized(sizeof(QTypeDescriptor *) * (count ? count : 1),
                                                                    &quest_layout_pointers);
    QTypeTable *t = (QTypeTable *)quest_alloc(sizeof(QTypeTable), &quest_layout_type_table);
    t->count = count;
    t->nodes = types->u.a.items;
    t->descs = descs;
    static const QTypeKind kinds[Q_TYPE_NODE_KIND_COUNT] = {
        QTYPE_KIND_RECORD, QTYPE_KIND_TUPLE, QTYPE_KIND_VARIANT, QTYPE_KIND_OPTION,
        QTYPE_KIND_ARRAY, QTYPE_KIND_FUN, QTYPE_KIND_EXCEPTION,
    };
    static const char *const display_names[Q_TYPE_NODE_KIND_COUNT] = {
        "Record", "Tuple", "Variant", "Option", "Array", "Fun", "Exception",
    };
    for (size_t i = 0; i < t->count; ++i) {
        if (quest_json_obj_get(t->nodes[i], "abstract") != NULL) {
            QTypeDescriptor *abstract = quest_new_abstract_desc(t->nodes[i]);
            quest_barrier(t->descs);
            t->descs[i] = abstract;
            continue;
        }
        QJsonKeyValue *entry = quest_type_node_entry(t->nodes[i]);
        if (strcmp(entry->key, "param") == 0) {
            /* An auto type's parameter: the bound variable descriptor of its
             * index */
            if (entry->val->kind != QJSON_INT || entry->val->u.i < 0 || entry->val->u.i >= Q_MAX_BOUND_VARS) {
                quest_raise_dynamic_error();
            }
            t->descs[i] = (QTypeDescriptor *)&quest_type_bound_vars[entry->val->u.i];
            continue;
        }
        if (strcmp(entry->key, "auto") == 0) {
            QTypeDescriptor *desc = (QTypeDescriptor *)quest_alloc(sizeof(QTypeDescriptor), &quest_layout_descriptor);
            desc->kind = QTYPE_KIND_AUTO;
            desc->name = "Auto";
            desc->size = sizeof(QAuto *);
            desc->alignment = sizeof(void *);
            desc->is_subtype = quest_is_subtype;
            desc->extra = NULL;
            quest_barrier(t->descs);
            t->descs[i] = desc;
            continue;
        }
        if (strcmp(entry->key, "external") == 0) {
            if (entry->val->kind != QJSON_STRING || strcmp(entry->val->u.s.str, "uint64_t") != 0) {
                quest_raise_dynamic_error();
            }
            t->descs[i] = (QTypeDescriptor *)&quest_type_Word;
            continue;
        }
        const char *key = entry->key;
        int k = 0;
        while (k < Q_TYPE_NODE_KIND_COUNT && strcmp(quest_type_node_names[k], key) != 0) ++k;
        if (k == Q_TYPE_NODE_KIND_COUNT) quest_raise_dynamic_error();
        QTypeDescriptor *desc = (QTypeDescriptor *)quest_alloc(sizeof(QTypeDescriptor), &quest_layout_descriptor);
        desc->kind = kinds[k];
        desc->name = display_names[k];
        desc->size = sizeof(void *);
        desc->alignment = sizeof(void *);
        desc->is_subtype = quest_is_subtype;
        desc->extra = NULL;
        t->descs[i] = desc;
    }
    for (size_t i = 0; i < t->count; ++i) {
        QTypeDescriptor *desc = t->descs[i];
        if (desc == &quest_type_Word || desc->kind == QTYPE_KIND_BOUND_VAR) continue;
        if (desc->kind == QTYPE_KIND_OPAQUE) {
            quest_fill_abstract_desc(t, desc, t->nodes[i]);
            continue;
        }
        if (desc->kind == QTYPE_KIND_AUTO) {
            quest_fill_auto_desc(t, desc, quest_type_node_entry(t->nodes[i])->val);
            continue;
        }
        QJsonValue *body = quest_type_node_entry(t->nodes[i])->val;
        switch (desc->kind) {
            case QTYPE_KIND_RECORD: quest_fill_record_desc(t, desc, body); break;
            case QTYPE_KIND_TUPLE: quest_fill_tuple_desc(t, desc, body); break;
            case QTYPE_KIND_VARIANT:
            case QTYPE_KIND_OPTION: quest_fill_variant_desc(t, desc, body); break;
            case QTYPE_KIND_FUN: quest_fill_fun_desc(t, desc, body); break;
            case QTYPE_KIND_ARRAY: {
                QArrayTypeDescriptor *meta = (QArrayTypeDescriptor *)quest_alloc(sizeof(QArrayTypeDescriptor), &quest_layout_array_descriptor);
                meta->element_type = quest_table_ref(t, body);
                quest_barrier(desc);
                desc->extra = meta;
                break;
            }
            default: {
                QExceptionTypeDescriptor *meta =
                    (QExceptionTypeDescriptor *)quest_alloc(sizeof(QExceptionTypeDescriptor), &quest_layout_exception_descriptor);
                meta->payload_type = quest_table_ref(t, body);
                quest_barrier(desc);
                desc->extra = meta;
                break;
            }
        }
    }
    for (size_t i = 0; i < t->count; ++i) {
        if (t->descs[i] != &quest_type_Word && t->descs[i]->kind == QTYPE_KIND_OPAQUE) {
            quest_check_abstract_desc(t->descs[i]);
        }
    }
    return t;
}

/* ------------------------------------------------------------------------- */
/* Reading: Values                                                           */
/* ------------------------------------------------------------------------- */

/* An object read with an "@id": its value as read (a record boxed, a tuple
 * or array as it is) and the type it was read at */
typedef struct QIdEntry {
    int64_t                id;
    void                  *value;
    const QTypeDescriptor *desc;
    struct QIdEntry       *next;
} QIdEntry;

typedef struct QReadContext {
    const QTypeTable *types;
    QIdEntry         *ids;
} QReadContext;

static QIdEntry *quest_id_find(QReadContext *cx, int64_t id) {
    for (QIdEntry *cur = cx->ids; cur != NULL; cur = cur->next) {
        if (cur->id == id) return cur;
    }
    return NULL;
}

/* Records the object of an "@id" before its contents are read, so that
 * references inside it can reach it */
static void quest_id_insert(QReadContext *cx, const QJsonValue *id_val, void *value, const QTypeDescriptor *desc) {
    if (id_val->kind != QJSON_INT || quest_id_find(cx, id_val->u.i) != NULL) quest_raise_dynamic_error();
    QIdEntry *entry = (QIdEntry *)quest_alloc(sizeof(QIdEntry), &quest_layout_id_entry);
    entry->id = id_val->u.i;
    entry->value = value;
    entry->desc = desc;
    entry->next = cx->ids;
    cx->ids = entry;
}

/* Whether node is {"@ref":n}; if it is, *out is its object at type desc. The
 * object was read at its own type (a document may reach one object at two
 * types, as a Big record and as a Small one), which must be a subtype of desc,
 * and is converted to desc: a record viewed at it, its fields found by name; a
 * tuple viewed as a prefix (perhaps through a proxy); an array, invariant, at
 * its own type only. Raises dynamic.error for an undefined n or an object
 * whose type is not a subtype of desc, another kind of object among them. */
static bool quest_read_ref(QReadContext *cx, const QJsonValue *node, const QTypeDescriptor *desc, QVal *out) {
    QJsonValue *ref = quest_json_obj_get(node, "@ref");
    if (ref == NULL) return false;
    if (node->u.o.count != 1 || ref->kind != QJSON_INT) quest_raise_dynamic_error();
    QIdEntry *entry = quest_id_find(cx, ref->u.i);
    if (entry == NULL) quest_raise_dynamic_error();
    QVal value = { .p = entry->value };
    if (entry->desc != desc) {
        if (!quest_is_subtype(entry->desc, desc)) quest_raise_dynamic_error();
        value = quest_convert(value, entry->desc, desc);
    }
    *out = value;
    return true;
}

static void *quest_alloc_array(int64_t len) {
    QArray *arr = (QArray *)quest_alloc(sizeof(int64_t) + sizeof(QVal) * (size_t)(len > 0 ? len : 1),
                                        &quest_layout_array_ambiguous);
    arr->length = len;
    return arr;
}

static QVal quest_read_value(QReadContext *cx, QJsonValue *node, const QTypeDescriptor *desc);

/* The witness an "@type" ref names. A param node is the parameter of an auto
 * type around the value, and stands for that auto value's witness: left as the
 * parameter, it would be its own witness once pushed, and a component read at
 * it would be read without end. dynamic.error if no auto value is that far
 * out */
static const QTypeDescriptor *quest_witness_ref(const QReadContext *cx, const QJsonValue *type_ref) {
    const QTypeDescriptor *witness = quest_table_ref(cx->types, type_ref);
    if (witness->kind == QTYPE_KIND_BOUND_VAR) witness = quest_witness_of(witness);
    return witness;
}

static QAuto *quest_read_dynamic(QReadContext *cx, QJsonValue *type_ref, QJsonValue *value) {
    const QTypeDescriptor *witness = quest_witness_ref(cx, type_ref);
    QVal *component = (QVal *)quest_alloc(sizeof(QVal), &quest_layout_component);
    QVal value_read = quest_read_value(cx, value, witness);
    quest_barrier(component);
    *component = value_read;
    return quest_auto_new(witness, (QVal){ .p = component });
}

/* The value that the parsed JSON node denotes at type desc, in its QVal form,
 * built from new objects: the inverse of quest_emit_value. desc comes from the
 * document's type table; within an auto value's components, its type parameter
 * stands for the value's witness (quest_push_witness). A record, tuple, or
 * array with an "@id" is entered in cx before its contents are read, so that an
 * "@ref" to it inside it (a cycle) finds it, as later ones do. A record is laid
 * out as its type desc and viewed at it; an option is its tag followed by its
 * case's components. Raises dynamic.error when the node does not fit desc: the
 * wrong JSON kind, a missing or extra field or component, an unknown case, an
 * "@ref" undefined or to an object of a type not a subtype of desc
 * (quest_read_ref), or an "@id" given twice. */
static QVal quest_read_value(QReadContext *cx, QJsonValue *node, const QTypeDescriptor *desc) {
    if (node == NULL || desc == NULL) quest_raise_dynamic_error();

    switch (desc->kind) {
        case QTYPE_KIND_STORED: {
            /* A value stored as a type parameter, in a representation the
             * module of an abstract type registers */
            const QStoredDescriptor *st = (const QStoredDescriptor *)desc->extra;
            QVal val = quest_read_value(cx, node, st->type);
            return st->storage != NULL ? quest_convert(val, st->type, st->storage) : val;
        }

        case QTYPE_KIND_OPAQUE: {
            if (desc == &quest_type_Word || quest_is_word_type(desc)) {
                if ((node->kind != QJSON_INT && node->kind != QJSON_BIGINT) || node->text == NULL || node->text[0] == '-') {
                    quest_raise_dynamic_error();
                }
                char *end = NULL;
                errno = 0;
                unsigned long long u = strtoull(node->text, &end, 10);
                if (errno == ERANGE || end == node->text || *end != '\0') quest_raise_dynamic_error();
                return (QVal){ .u = (uint64_t)u };
            }
            /* A module abstract type: its value, held as a QVal, at its
             * representation, found through the abstract types between. A
             * table may make an abstract type its own representation, or
             * two each other's; no chain is longer than the table, so one
             * that is has no end, and is refused here, where a value would
             * be read at it, as the interpreters refuse it */
            const QTypeDescriptor *rep = desc;
            for (size_t steps = 0; rep->kind == QTYPE_KIND_OPAQUE && !quest_is_word_type(rep); ++steps) {
                rep = quest_abstract_type_rep(rep);
                if (rep == NULL || steps > cx->types->count) quest_raise_dynamic_error();
            }
            return quest_read_value(cx, node, rep);
        }

        case QTYPE_KIND_INT:
            if (node->kind != QJSON_INT) quest_raise_dynamic_error();
            return (QVal){ .i = node->u.i };

        case QTYPE_KIND_REAL:
            if (node->kind == QJSON_REAL) return (QVal){ .r = node->u.r };
            if (node->kind == QJSON_INT) return (QVal){ .r = (double)node->u.i };
            if (node->kind == QJSON_BIGINT) return (QVal){ .r = strtod(node->text, NULL) };
            if (node->kind == QJSON_STRING) {
                if (strcmp(node->u.s.str, "Infinity") == 0) return (QVal){ .r = INFINITY };
                if (strcmp(node->u.s.str, "-Infinity") == 0) return (QVal){ .r = -INFINITY };
            }
            quest_raise_dynamic_error();
            break;

        case QTYPE_KIND_BOOL:
            if (node->kind != QJSON_BOOL) quest_raise_dynamic_error();
            return (QVal){ .i = node->u.b ? 1 : 0 };

        case QTYPE_KIND_CHAR:
            if (node->kind != QJSON_STRING || node->u.s.len != 1) quest_raise_dynamic_error();
            return (QVal){ .i = (unsigned char)node->u.s.str[0] };

        case QTYPE_KIND_STRING:
            if (node->kind != QJSON_STRING) quest_raise_dynamic_error();
            return (QVal){ .p = (void *)quest_string_new(node->u.s.str, (int64_t)node->u.s.len) };

        case QTYPE_KIND_OK:
            if (node->kind != QJSON_NULL) quest_raise_dynamic_error();
            return Q_OK_VAL;

        case QTYPE_KIND_BOUND_VAR:
            /* An auto type's parameter: the auto value's witness */
            return quest_read_value(cx, node, quest_witness_of(desc));

        case QTYPE_KIND_AUTO: {
            if (node->kind != QJSON_OBJECT || node->u.o.count != 2) quest_raise_dynamic_error();
            QJsonValue *t_node = quest_json_obj_get(node, "@type");
            QJsonValue *v_node = quest_json_obj_get(node, "@value");
            if (t_node == NULL || v_node == NULL) quest_raise_dynamic_error();
            if (quest_is_dynamic_type(desc)) return (QVal){ .p = (void *)quest_read_dynamic(cx, t_node, v_node) };
            /* Its witness, which must have the auto type's bound, then its
             * components at their types */
            const QAutoTypeDescriptor *meta = (const QAutoTypeDescriptor *)desc->extra;
            const QTypeDescriptor *witness = quest_witness_ref(cx, t_node);
            if (meta->bound != NULL && !quest_is_subtype(witness, meta->bound)) quest_raise_dynamic_error();
            if (v_node->kind != QJSON_ARRAY || v_node->u.a.count != meta->component_count) quest_raise_dynamic_error();
            char *payload = (char *)quest_alloc_sized(meta->payload_size > 0 ? meta->payload_size : sizeof(QVal),
                                              &quest_layout_words);
            quest_push_witness(witness);
            for (size_t i = 0; i < meta->component_count; ++i) {
                const QAutoComponentDescriptor *c = &meta->components[i];
                QVal component = quest_read_value(cx, v_node->u.a.items[i], c->type);
                quest_barrier_slot(payload + c->offset);
                quest_slot_write(payload + c->offset, component);
            }
            --quest_witness_count;
            return (QVal){ .p = (void *)quest_auto_new(witness, (QVal){ .p = payload }) };
        }

        case QTYPE_KIND_RECORD: {
            if (node->kind != QJSON_OBJECT) quest_raise_dynamic_error();
            QVal shared;
            if (quest_read_ref(cx, node, desc, &shared)) return shared;
            const QRecordTypeDescriptor *meta = (const QRecordTypeDescriptor *)desc->extra;
            QJsonValue *id_val = quest_json_obj_get(node, "@id");
            if (node->u.o.count != meta->field_count + (id_val != NULL ? 1 : 0)) quest_raise_dynamic_error();
            void *buf = quest_alloc_sized(desc->size > 0 ? desc->size : sizeof(void *), &quest_layout_words);
            ((QRecordHeader *)buf)->descriptor = desc;
            const void *dict = quest_record_dict(desc, desc);
            QRecordVal rec = { .val = buf, .dict = dict };
            QVal boxed = { .p = quest_record_box(rec) };
            if (id_val != NULL) quest_id_insert(cx, id_val, boxed.p, desc);
            for (size_t i = 0; i < meta->field_count; ++i) {
                const QRecordFieldDescriptor *f = &meta->fields[i];
                QJsonValue *f_node = quest_json_obj_get(node, f->name);
                if (f_node == NULL) quest_raise_dynamic_error();
                QVal field = quest_read_value(cx, f_node, f->type);
                quest_barrier_slot((char *)buf + f->offset);
                quest_slot_write((char *)buf + f->offset, field);
            }
            return boxed;
        }

        case QTYPE_KIND_ARRAY:
        case QTYPE_KIND_TUPLE: {
            QJsonValue *items = node;
            QJsonValue *id_val = NULL;
            if (node->kind == QJSON_OBJECT) {
                QVal shared;
                if (quest_read_ref(cx, node, desc, &shared)) return shared;
                id_val = quest_json_obj_get(node, "@id");
                items = quest_json_obj_get(node, "@items");
                if (id_val == NULL || items == NULL || node->u.o.count != 2) quest_raise_dynamic_error();
            }
            if (items->kind != QJSON_ARRAY) quest_raise_dynamic_error();
            if (desc->kind == QTYPE_KIND_ARRAY) {
                const QTypeDescriptor *elem_t = ((const QArrayTypeDescriptor *)desc->extra)->element_type;
                int64_t len = (int64_t)items->u.a.count;
                QArray *arr = (QArray *)quest_alloc_array(len);
                if (id_val != NULL) quest_id_insert(cx, id_val, arr, desc);
                for (int64_t i = 0; i < len; ++i) {
                    QVal element = quest_read_value(cx, items->u.a.items[i], elem_t);
                    quest_barrier(arr);
                    arr->data[i] = element;
                }
                return (QVal){ .p = (void *)arr };
            }
            const QTupleTypeDescriptor *meta = (const QTupleTypeDescriptor *)desc->extra;
            size_t n = meta != NULL ? meta->element_count : 0;
            if (items->u.a.count != n) quest_raise_dynamic_error();
            void *tup = quest_alloc_sized(desc->size > 0 ? desc->size : sizeof(void *), &quest_layout_words);
            if (id_val != NULL) quest_id_insert(cx, id_val, tup, desc);
            for (size_t i = 0; i < n; ++i) {
                const QTupleElementDescriptor *elem = &meta->elements[i];
                QVal element = quest_read_value(cx, items->u.a.items[i], elem->type);
                quest_barrier_slot((char *)tup + elem->offset);
                quest_slot_write((char *)tup + elem->offset, element);
            }
            return (QVal){ .p = tup };
        }

        case QTYPE_KIND_VARIANT:
        case QTYPE_KIND_OPTION: {
            const QVariantTypeDescriptor *meta = (const QVariantTypeDescriptor *)desc->extra;
            const char *tag;
            QJsonValue *payload = NULL;
            if (node->kind == QJSON_STRING) {
                tag = node->u.s.str;
            } else if (node->kind == QJSON_OBJECT && node->u.o.count == 1) {
                tag = node->u.o.entries[0].key;
                payload = node->u.o.entries[0].val;
            } else {
                quest_raise_dynamic_error();
                return Q_OK_VAL;
            }
            for (size_t i = 0; i < meta->case_count; ++i) {
                const QVariantCaseDescriptor *c = &meta->cases[i];
                if (strcmp(c->name, tag) != 0) continue;
                bool bare = c->payload_type == NULL || c->payload_type->kind == QTYPE_KIND_OK;
                if (bare != (payload == NULL)) quest_raise_dynamic_error();
                if (desc->kind == QTYPE_KIND_VARIANT) {
                    QVariantVal v = {
                        .tag = c->tag_index,
                        .payload = bare ? Q_OK_VAL : quest_read_value(cx, payload, c->payload_type),
                    };
                    return (QVal){ .p = quest_variant_box(v) };
                }
                /* An option: its tag, then its case's components in place, in a
                 * block large enough for any case */
                size_t size = 0;
                for (size_t j = 0; j < meta->case_count; ++j) {
                    const QTypeDescriptor *p = meta->cases[j].payload_type;
                    if (p != NULL && p->kind == QTYPE_KIND_TUPLE && p->size > size) size = p->size;
                }
                char *opt = (char *)quest_alloc_sized(sizeof(int64_t) + size, &quest_layout_words);
                *(int64_t *)opt = c->tag_index;
                if (!bare) {
                    const QTupleTypeDescriptor *comps = (const QTupleTypeDescriptor *)c->payload_type->extra;
                    size_t n = comps != NULL ? comps->element_count : 0;
                    if (payload->kind != QJSON_ARRAY || payload->u.a.count != n) quest_raise_dynamic_error();
                    for (size_t k = 0; k < n; ++k) {
                        const QTupleElementDescriptor *elem = &comps->elements[k];
                        QVal elem_val = quest_read_value(cx, payload->u.a.items[k], elem->type);
                        quest_barrier_slot(opt + sizeof(int64_t) + elem->offset);
                        quest_slot_write(opt + sizeof(int64_t) + elem->offset, elem_val);
                    }
                }
                return (QVal){ .p = opt };
            }
            quest_raise_dynamic_error();
            break;
        }

        default:
            /* Functions and exceptions are never written */
            quest_raise_dynamic_error();
    }
    return Q_OK_VAL;
}

/* ------------------------------------------------------------------------- */
/* Public Deserialization Interface                                          */
/* ------------------------------------------------------------------------- */

static QAuto *quest_dynamic_intern_held(QReader *rd);
QAuto *quest_dynamic_intern(QReader *rd) {
    quest_gc_hold();
    QAuto *read = quest_dynamic_intern_held(rd);
    quest_gc_release();
    return read;
}

static QAuto *quest_dynamic_intern_held(QReader *rd) {
    if (rd == NULL || rd->is_closed) {
        quest_raise_dynamic_error();
    }

    QJsonReader jr;
    quest_json_take(rd, &jr);
    QJsonValue *root = quest_parse_json_value(&jr);
    quest_json_skip_ws(&jr);
    if (jr.refused || jr.pos != jr.length) quest_raise_dynamic_error();

    if (root == NULL || root->kind != QJSON_OBJECT || root->u.o.count != 4) quest_raise_dynamic_error();
    QJsonValue *version = quest_json_obj_get(root, "quest");
    QJsonValue *type_ref = quest_json_obj_get(root, "type");
    QJsonValue *value = quest_json_obj_get(root, "value");
    if (version == NULL || version->kind != QJSON_INT || version->u.i != Q_FORMAT_VERSION || type_ref == NULL ||
        value == NULL) {
        quest_raise_dynamic_error();
    }
    quest_witness_count = 0;
    QReadContext cx = { .types = quest_read_type_table(quest_json_obj_get(root, "types")), .ids = NULL };
    return quest_read_dynamic(&cx, type_ref, value);
}
