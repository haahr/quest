/* Quest Runtime: the Unsound Primitives
 *
 * The natives of lib/os/value (Cardelli's Value: any value as a word, and the
 * words of memory) and lib/os/code (code regions, the running binary's
 * symbols, calls under an exception handler, and the runtime's registries),
 * which the JIT is built on (docs/jit.md section 3.11); and those of
 * lib/os/descriptor (type descriptors read part by part, and values behind
 * proxies), which lib/dynamic's serializer makes its plans from
 * (docs/dynamic.md section 3.6). Executable regions are Darwin
 * arm64's (MAP_JIT); elsewhere reserving one raises value.error. */

#include "quest_runtime.h"
#include "quest_runtime_internal.h"

#include <dlfcn.h>
#include <string.h>
#include <sys/mman.h>
#if defined(__APPLE__) && defined(__aarch64__)
#include <libkern/OSCacheControl.h>
#include <pthread.h>
#define Q_HAVE_CODE_REGIONS 1
#endif

const QException quest_exc_value_error = { "value.error" };

static Q_NORETURN void quest_value_fail(void) {
    quest_raise(&quest_exc_value_error, Q_OK_VAL);
    __builtin_unreachable();
}

/* ============================================================================
 * os/value
 * ============================================================================ */

/* A slot holds one word, the value's slot representation, so new and be are
   the identity on it */
void *quest_value_new(const QTypeDescriptor *a, QVal x) {
    (void)a;
    return x.p;
}

QVal quest_value_be(const QTypeDescriptor *a, void *v) {
    (void)a;
    return (QVal){ .p = v };
}

static void **quest_value_word(void *addr, int64_t displ) {
    uintptr_t p = (uintptr_t)addr + (uintptr_t)displ;
    if (addr == NULL || (p & 7) != 0) quest_value_fail();
    return (void **)p;
}

void *quest_value_fetch(void *addr, int64_t displ) {
    return *quest_value_word(addr, displ);
}

void quest_value_store(void *addr, int64_t displ, void *w) {
    void **slot = quest_value_word(addr, displ);
    *slot = w;
    /* The slot may be an old object's: a JIT session stores the program's
       arguments into the system module's record */
    quest_barrier_slot(slot);
}

/* ============================================================================
 * os/descriptor
 * ============================================================================ */

/* A descriptor's parts are what its kind lists: a tuple's elements, a record's
   fields, a variant's or option's cases, a function type's parameters, an auto
   type's components, and the arguments of an abstract type operator's
   application. One set of accessors serves them all, since a reader of types
   (a plan's maker) does the same with each: asks how many, then each one's
   type, label, place, and flags. Asking a kind for what it lacks, or for a
   part past its count, raises value.error. */

const QTypeDescriptor *quest_descriptor_of(const QTypeDescriptor *a) {
    return a;
}

const QTypeDescriptor *quest_descriptor_of_word(void *w) {
    return (const QTypeDescriptor *)w;
}

void *quest_descriptor_word(const QTypeDescriptor *d) {
    return (void *)d;
}

bool quest_descriptor_is_null(const QTypeDescriptor *d) {
    return d == NULL;
}

static const QTypeDescriptor *quest_descriptor_some(const QTypeDescriptor *d) {
    if (d == NULL) quest_value_fail();
    return d;
}

int64_t quest_descriptor_kind(const QTypeDescriptor *d) {
    return (int64_t)quest_descriptor_some(d)->kind;
}

QString *quest_descriptor_name(const QTypeDescriptor *d) {
    const char *name = quest_descriptor_some(d)->name;
    return quest_string_new(name != NULL ? name : "", -1);
}

int64_t quest_descriptor_size(const QTypeDescriptor *d) {
    return (int64_t)quest_descriptor_some(d)->size;
}

int64_t quest_descriptor_count(const QTypeDescriptor *d) {
    const void *extra = quest_descriptor_some(d)->extra;
    switch (d->kind) {
        case QTYPE_KIND_TUPLE:
            return extra == NULL ? 0 : (int64_t)((const QTupleTypeDescriptor *)extra)->element_count;
        case QTYPE_KIND_RECORD:
            return extra == NULL ? 0 : (int64_t)((const QRecordTypeDescriptor *)extra)->field_count;
        case QTYPE_KIND_VARIANT:
        case QTYPE_KIND_OPTION:
            return extra == NULL ? 0 : (int64_t)((const QVariantTypeDescriptor *)extra)->case_count;
        case QTYPE_KIND_FUN:
            return extra == NULL ? 0 : (int64_t)((const QFunTypeDescriptor *)extra)->param_count;
        case QTYPE_KIND_AUTO:
            return extra == NULL ? 0 : (int64_t)((const QAutoTypeDescriptor *)extra)->component_count;
        case QTYPE_KIND_OPAQUE:
            return extra == NULL ? 0 : (int64_t)((const QOpaqueTypeDescriptor *)extra)->arg_count;
        default:
            return 0;
    }
}

/* Part i of d, as the fields the kinds' parts share; a kind's part has those
   its structure has, and the rest stay as they are set here */
typedef struct QDescriptorPart {
    const QTypeDescriptor *type;
    const char            *name;
    int64_t                offset;
    bool                   is_var;
    bool                   is_out;
} QDescriptorPart;

static QDescriptorPart quest_descriptor_part(const QTypeDescriptor *d, int64_t i) {
    QDescriptorPart part = { NULL, NULL, -1, false, false };
    if (i < 0 || i >= quest_descriptor_count(d)) quest_value_fail();
    switch (d->kind) {
        case QTYPE_KIND_TUPLE: {
            const QTupleElementDescriptor *e = &((const QTupleTypeDescriptor *)d->extra)->elements[i];
            part.type = e->type;
            part.name = e->name;
            part.offset = (int64_t)e->offset;
            part.is_var = e->is_var;
            break;
        }
        case QTYPE_KIND_RECORD: {
            const QRecordFieldDescriptor *f = &((const QRecordTypeDescriptor *)d->extra)->fields[i];
            part.type = f->type;
            part.name = f->name;
            part.offset = (int64_t)f->offset;
            part.is_var = f->is_var;
            break;
        }
        case QTYPE_KIND_VARIANT:
        case QTYPE_KIND_OPTION: {
            const QVariantCaseDescriptor *c = &((const QVariantTypeDescriptor *)d->extra)->cases[i];
            part.type = c->payload_type;
            part.name = c->name;
            part.offset = c->tag_index;
            part.is_var = c->is_var;
            break;
        }
        case QTYPE_KIND_FUN: {
            const QFunParamDescriptor *p = &((const QFunTypeDescriptor *)d->extra)->params[i];
            part.type = p->type;
            part.is_var = p->is_var;
            part.is_out = p->is_out;
            break;
        }
        case QTYPE_KIND_AUTO: {
            const QAutoComponentDescriptor *c = &((const QAutoTypeDescriptor *)d->extra)->components[i];
            part.type = c->type;
            part.name = c->name;
            part.offset = (int64_t)c->offset;
            part.is_var = c->is_var;
            break;
        }
        default:  /* QTYPE_KIND_OPAQUE: the count is zero for every other kind */
            part.type = ((const QOpaqueTypeDescriptor *)d->extra)->args[i];
            break;
    }
    return part;
}

const QTypeDescriptor *quest_descriptor_part_type(const QTypeDescriptor *d, int64_t i) {
    return quest_descriptor_part(d, i).type;
}

QString *quest_descriptor_part_name(const QTypeDescriptor *d, int64_t i) {
    const char *name = quest_descriptor_part(d, i).name;
    return quest_string_new(name != NULL ? name : "", -1);
}

int64_t quest_descriptor_part_offset(const QTypeDescriptor *d, int64_t i) {
    int64_t offset = quest_descriptor_part(d, i).offset;
    if (offset < 0) quest_value_fail();
    return offset;
}

bool quest_descriptor_part_is_var(const QTypeDescriptor *d, int64_t i) {
    return quest_descriptor_part(d, i).is_var;
}

bool quest_descriptor_part_is_out(const QTypeDescriptor *d, int64_t i) {
    return quest_descriptor_part(d, i).is_out;
}

/* The one type inside d: an array's element type, an exception's payload type,
   a function type's result, an auto type's bound, the type a stored
   descriptor stores, and the representation a module registered for an
   abstract type; NULL where d has none (an auto type with no bound, an
   abstract type no linked module registers) */
const QTypeDescriptor *quest_descriptor_inner(const QTypeDescriptor *d) {
    const void *extra = quest_descriptor_some(d)->extra;
    switch (d->kind) {
        case QTYPE_KIND_ARRAY:
            return extra == NULL ? NULL : ((const QArrayTypeDescriptor *)extra)->element_type;
        case QTYPE_KIND_EXCEPTION:
            return extra == NULL ? NULL : ((const QExceptionTypeDescriptor *)extra)->payload_type;
        case QTYPE_KIND_FUN:
            return extra == NULL ? NULL : ((const QFunTypeDescriptor *)extra)->result_type;
        case QTYPE_KIND_AUTO:
            return extra == NULL ? NULL : ((const QAutoTypeDescriptor *)extra)->bound;
        case QTYPE_KIND_STORED:
            return ((const QStoredDescriptor *)extra)->type;
        case QTYPE_KIND_OPAQUE:
            return quest_abstract_type_rep(d);
        default:
            quest_value_fail();
    }
}

/* A stored descriptor's storage (NULL for a value in its QVal form), and
   whether the value is viewed at it */
const QTypeDescriptor *quest_descriptor_storage(const QTypeDescriptor *d) {
    if (quest_descriptor_some(d)->kind != QTYPE_KIND_STORED) quest_value_fail();
    return ((const QStoredDescriptor *)d->extra)->storage;
}

bool quest_descriptor_is_viewed(const QTypeDescriptor *d) {
    if (quest_descriptor_some(d)->kind != QTYPE_KIND_STORED) quest_value_fail();
    return ((const QStoredDescriptor *)d->extra)->viewed;
}

/* A function type's type parameters: zero unless it is polymorphic */
int64_t quest_descriptor_quantifiers(const QTypeDescriptor *d) {
    if (quest_descriptor_some(d)->kind != QTYPE_KIND_FUN) quest_value_fail();
    return d->extra == NULL ? 0 : (int64_t)((const QFunTypeDescriptor *)d->extra)->quantifier_count;
}

/* The de Bruijn index of a bound type parameter's descriptor */
int64_t quest_descriptor_bound_index(const QTypeDescriptor *d) {
    if (d < quest_type_bound_vars || d >= quest_type_bound_vars + Q_MAX_BOUND_VARS) quest_value_fail();
    return (int64_t)(d - quest_type_bound_vars);
}

/* word.T, the one external type the dynamic format writes: the runtime's own
   descriptor of it, or a compiled module's, opaque and named so */
bool quest_descriptor_is_word(const QTypeDescriptor *d) {
    return d == &quest_type_Word
        || (d != NULL && d->kind == QTYPE_KIND_OPAQUE && d->extra == NULL && d->name != NULL
            && strcmp(d->name, "word.T") == 0);
}

bool quest_descriptor_is_subtype(const QTypeDescriptor *sub, const QTypeDescriptor *super_type) {
    return quest_is_subtype(quest_descriptor_some(sub), quest_descriptor_some(super_type));
}

void *quest_descriptor_convert(void *w, const QTypeDescriptor *from, const QTypeDescriptor *to) {
    return quest_convert((QVal){ .p = w }, quest_descriptor_some(from), quest_descriptor_some(to)).p;
}

void *quest_descriptor_record_dict(const QTypeDescriptor *view, const QTypeDescriptor *layout) {
    return (void *)quest_record_dict(quest_descriptor_some(view), quest_descriptor_some(layout));
}

/* Tuples and options that may be proxies (docs/c-representation.md §5.8) */
bool quest_descriptor_is_proxy(void *w) {
    return quest_is_proxy(w);
}

void *quest_descriptor_unproxy(void *w) {
    return quest_unproxy(w);
}

void *quest_descriptor_tuple_element(void *tup, const QTypeDescriptor *t, int64_t i) {
    if (tup == NULL || quest_descriptor_some(t)->kind != QTYPE_KIND_TUPLE || i < 0 || i >= quest_descriptor_count(t)) {
        quest_value_fail();
    }
    return quest_tuple_element(tup, t, (size_t)i).p;
}

int64_t quest_descriptor_option_tag(void *opt) {
    if (opt == NULL) quest_value_fail();
    return quest_option_tag(opt);
}

void *quest_descriptor_option_element(void *opt, const QTypeDescriptor *t, int64_t i) {
    if (opt == NULL || quest_descriptor_some(t)->kind != QTYPE_KIND_OPTION || i < 0) quest_value_fail();
    return quest_option_element(opt, t, (size_t)i).p;
}

/* ----------------------------------------------------------------------------
 * Descriptors made, and the objects of their types
 *
 * dynamic.intern makes a descriptor for each node of a document's type table
 * (docs/dynamic.md §2.2), and reads values into objects laid out as those
 * descriptors say: every component a word, in order. A descriptor is reserved
 * with its parts' count, so that a recursive type's parts can refer to it, and
 * its parts are then set one at a time. Reserved, its parts are null: it is
 * whole to the collector, which may run between any two of these calls, and
 * to nothing else until the last part is set.
 * ------------------------------------------------------------------------- */

static void *quest_descriptor_meta(const QTypeDescriptor *d, QTypeKind kind) {
    if (quest_descriptor_some(d)->kind != kind || d->extra == NULL) quest_value_fail();
    return (void *)d->extra;
}

/* A name as a descriptor holds one: a C string in an object of its own */
static const char *quest_descriptor_c_name(const QString *s) {
    int64_t len = quest_string_length(s);
    char *copy = (char *)quest_alloc_bytes((size_t)len + 1);
    if (len > 0) memcpy(copy, s->data, (size_t)len);
    copy[len] = '\0';
    return copy;
}

/* The descriptor of a type of the kind, with room for n parts: a record's
   fields (to be set in name order), a tuple's elements, a variant's or an
   option's cases (in name order, which is their tags'), a function type's
   parameters, an auto type's components. An array type and an exception type
   have none. */
const QTypeDescriptor *quest_descriptor_reserve(int64_t kind, int64_t n) {
    if (n < 0) quest_value_fail();
    size_t count = (size_t)n;
    size_t size = sizeof(void *);
    const char *name;
    void *meta;
    switch ((QTypeKind)kind) {
        case QTYPE_KIND_RECORD: {
            QRecordTypeDescriptor *m = (QRecordTypeDescriptor *)quest_alloc(
                sizeof(QRecordTypeDescriptor) + sizeof(QRecordFieldDescriptor) * count, &quest_layout_record_descriptor);
            m->field_count = count;
            size = sizeof(QRecordHeader) + count * sizeof(QVal);
            name = "Record";
            meta = m;
            break;
        }
        case QTYPE_KIND_TUPLE: {
            QTupleTypeDescriptor *m = (QTupleTypeDescriptor *)quest_alloc(
                sizeof(QTupleTypeDescriptor) + sizeof(QTupleElementDescriptor) * count, &quest_layout_tuple_descriptor);
            m->element_count = count;
            size = count > 0 ? count * sizeof(QVal) : sizeof(void *);
            name = "Tuple";
            meta = m;
            break;
        }
        case QTYPE_KIND_VARIANT:
        case QTYPE_KIND_OPTION: {
            QVariantTypeDescriptor *m = (QVariantTypeDescriptor *)quest_alloc(
                sizeof(QVariantTypeDescriptor) + sizeof(QVariantCaseDescriptor) * count, &quest_layout_variant_descriptor);
            m->case_count = count;
            size = kind == QTYPE_KIND_OPTION ? sizeof(int64_t) : sizeof(QVariantVal);
            name = kind == QTYPE_KIND_OPTION ? "Option" : "Variant";
            meta = m;
            break;
        }
        case QTYPE_KIND_ARRAY:
            if (count != 0) quest_value_fail();
            meta = quest_alloc(sizeof(QArrayTypeDescriptor), &quest_layout_array_descriptor);
            name = "Array";
            break;
        case QTYPE_KIND_EXCEPTION:
            if (count != 0) quest_value_fail();
            meta = quest_alloc(sizeof(QExceptionTypeDescriptor), &quest_layout_exception_descriptor);
            name = "Exception";
            break;
        case QTYPE_KIND_FUN: {
            QFunTypeDescriptor *m = (QFunTypeDescriptor *)quest_alloc(
                sizeof(QFunTypeDescriptor) + sizeof(QFunParamDescriptor) * count, &quest_layout_fun_descriptor);
            m->param_count = count;
            size = sizeof(QClosure *);
            name = "Fun";
            meta = m;
            break;
        }
        case QTYPE_KIND_AUTO: {
            QAutoTypeDescriptor *m = (QAutoTypeDescriptor *)quest_alloc(
                sizeof(QAutoTypeDescriptor) + sizeof(QAutoComponentDescriptor) * count, &quest_layout_auto_descriptor);
            m->component_count = count;
            m->payload_size = sizeof(QVal) * count;
            size = sizeof(QAuto *);
            name = "Auto";
            meta = m;
            break;
        }
        default:
            quest_value_fail();
    }
    QTypeDescriptor *desc = (QTypeDescriptor *)quest_alloc(sizeof(QTypeDescriptor), &quest_layout_descriptor);
    desc->kind = (QTypeKind)kind;
    desc->name = name;
    desc->size = size;
    desc->alignment = sizeof(void *);
    desc->is_subtype = quest_is_subtype;
    desc->extra = meta;
    return desc;
}

/* The descriptor of an abstract type by its global name, applied to n
   arguments: its parts, to be set, and then its representation (set_inner) */
const QTypeDescriptor *quest_descriptor_reserve_abstract(const QString *name, int64_t n) {
    if (name == NULL || n < 0) quest_value_fail();
    const char *c_name = quest_descriptor_c_name(name);
    const QTypeDescriptor **args = (const QTypeDescriptor **)quest_alloc_sized(
        sizeof(QTypeDescriptor *) * ((size_t)n + 1), &quest_layout_pointers);
    QOpaqueTypeDescriptor *meta =
        (QOpaqueTypeDescriptor *)quest_alloc(sizeof(QOpaqueTypeDescriptor), &quest_layout_opaque_descriptor);
    meta->arg_count = (size_t)n;
    meta->args = args;
    QTypeDescriptor *desc = (QTypeDescriptor *)quest_alloc(sizeof(QTypeDescriptor), &quest_layout_descriptor);
    desc->kind = QTYPE_KIND_OPAQUE;
    desc->name = c_name;
    desc->size = sizeof(QVal);
    desc->alignment = sizeof(QVal);
    desc->is_subtype = quest_is_subtype;
    desc->extra = meta;
    return desc;
}

/* The type parameter of the auto type depth auto types out, or null past the
   depth the runtime has descriptors for */
const QTypeDescriptor *quest_descriptor_param(int64_t depth) {
    return depth < 0 || depth >= Q_MAX_BOUND_VARS ? NULL : &quest_type_bound_vars[depth];
}

/* Part i of a reserved descriptor. A part's word is at 8 i bytes of its
   object, after a record's header and an option's tag. t is null for a case
   with no payload. */
void quest_descriptor_set_part(const QTypeDescriptor *d, int64_t i, const QString *name, const QTypeDescriptor *t,
                               bool is_var, bool is_out) {
    if (i < 0 || i >= quest_descriptor_count(d) || name == NULL) quest_value_fail();
    QTypeKind kind = d->kind;
    if (t == NULL && kind != QTYPE_KIND_VARIANT && kind != QTYPE_KIND_OPTION) quest_value_fail();
    const char *c_name = quest_descriptor_c_name(name);
    size_t at = (size_t)i * sizeof(QVal);
    quest_barrier((void *)d->extra);
    switch (kind) {
        case QTYPE_KIND_RECORD: {
            QRecordFieldDescriptor *f = (QRecordFieldDescriptor *)&((QRecordTypeDescriptor *)d->extra)->fields[i];
            *f = (QRecordFieldDescriptor){ .name = c_name, .type = t, .offset = sizeof(QRecordHeader) + at,
                                           .is_var = is_var };
            break;
        }
        case QTYPE_KIND_TUPLE: {
            QTupleElementDescriptor *e = (QTupleElementDescriptor *)&((QTupleTypeDescriptor *)d->extra)->elements[i];
            *e = (QTupleElementDescriptor){ .name = c_name[0] ? c_name : NULL, .type = t, .offset = at,
                                            .is_var = is_var };
            break;
        }
        case QTYPE_KIND_VARIANT:
        case QTYPE_KIND_OPTION: {
            QVariantCaseDescriptor *c = (QVariantCaseDescriptor *)&((QVariantTypeDescriptor *)d->extra)->cases[i];
            *c = (QVariantCaseDescriptor){ .name = c_name, .payload_type = t, .tag_index = i, .is_var = is_var };
            break;
        }
        case QTYPE_KIND_FUN: {
            QFunParamDescriptor *p = (QFunParamDescriptor *)&((QFunTypeDescriptor *)d->extra)->params[i];
            *p = (QFunParamDescriptor){ .type = t, .is_var = is_var, .is_out = is_out };
            break;
        }
        case QTYPE_KIND_AUTO: {
            QAutoComponentDescriptor *c = (QAutoComponentDescriptor *)&((QAutoTypeDescriptor *)d->extra)->components[i];
            *c = (QAutoComponentDescriptor){ .name = c_name, .type = t, .offset = at, .is_var = is_var };
            break;
        }
        case QTYPE_KIND_OPAQUE: {
            const QTypeDescriptor **args = (const QTypeDescriptor **)((QOpaqueTypeDescriptor *)d->extra)->args;
            quest_barrier((void *)args);
            args[i] = t;
            break;
        }
        default:
            quest_value_fail();
    }
}

/* The one type inside a reserved descriptor: an array's element type, an
   exception's payload type, a function type's result, an auto type's bound,
   an abstract type's representation as its document records it */
void quest_descriptor_set_inner(const QTypeDescriptor *d, const QTypeDescriptor *t) {
    if (quest_descriptor_some(d)->extra == NULL || t == NULL) quest_value_fail();
    quest_barrier((void *)d->extra);
    switch (d->kind) {
        case QTYPE_KIND_ARRAY: ((QArrayTypeDescriptor *)d->extra)->element_type = t; break;
        case QTYPE_KIND_EXCEPTION: ((QExceptionTypeDescriptor *)d->extra)->payload_type = t; break;
        case QTYPE_KIND_FUN: ((QFunTypeDescriptor *)d->extra)->result_type = t; break;
        case QTYPE_KIND_AUTO: ((QAutoTypeDescriptor *)d->extra)->bound = t; break;
        case QTYPE_KIND_OPAQUE: ((QOpaqueTypeDescriptor *)d->extra)->rep = t; break;
        default: quest_value_fail();
    }
}

/* Whether an abstract type made from a document is the program's: a linked
   module's type must have the representation the module registers, and then
   has it, in the layout the program holds its values in; the type of a module
   the program does not link keeps the representation recorded, which must be
   the one every document before it recorded for the type (docs/dynamic.md
   §2.3). False for a representation that is not the module's, or not the
   earlier documents'. */
bool quest_descriptor_check_abstract(const QTypeDescriptor *d) {
    QOpaqueTypeDescriptor *meta = (QOpaqueTypeDescriptor *)quest_descriptor_meta(d, QTYPE_KIND_OPAQUE);
    if (meta->rep == NULL) quest_value_fail();
    bool registered;
    const QTypeDescriptor *rep = quest_registered_abstract_rep(d->name, meta->arg_count, meta->args, &registered);
    if (!registered) return quest_unlinked_abstract_agrees(d);
    if (rep == NULL || !quest_is_subtype(rep, meta->rep) || !quest_is_subtype(meta->rep, rep)) return false;
    meta->rep = NULL;
    return true;
}

/* A record of type d with every field zero, laid out as d and viewed at it:
   the box a record's word is, whose first word is the payload */
void *quest_descriptor_new_record(const QTypeDescriptor *d) {
    (void)quest_descriptor_meta(d, QTYPE_KIND_RECORD);
    void *payload = quest_alloc_sized(d->size > 0 ? d->size : sizeof(void *), &quest_layout_words);
    ((QRecordHeader *)payload)->descriptor = d;
    QRecordVal rec = { .val = payload, .dict = quest_record_dict(d, d) };
    return quest_record_box(rec);
}

/* An object of zeroed words, any of which may come to be a pointer: a tuple,
   an option, an auto value's components */
void *quest_descriptor_new_object(int64_t bytes) {
    if (bytes < 0 || (bytes & 7) != 0) quest_value_fail();
    return quest_alloc_sized(bytes > 0 ? (size_t)bytes : sizeof(QVal), &quest_layout_words);
}

/* An array of n elements, each zero, allocated at exactly the bytes its count
 * gives, as quest_runtime.c's arrays are: the collector sizes an array by its
 * count (the checking modes compare the two) */
void *quest_descriptor_new_array(int64_t n) {
    if (n < 0) quest_value_fail();
    QArray *arr = (QArray *)quest_alloc(sizeof(int64_t) + sizeof(QVal) * (size_t)n, &quest_layout_array_ambiguous);
    arr->length = n;
    return arr;
}

void *quest_descriptor_new_variant(int64_t tag, void *payload) {
    QVariantVal v = { .tag = tag, .payload = (QVal){ .p = payload } };
    return quest_variant_box(v);
}

/* An auto value of the witness, whose components are the words of payload */
void *quest_descriptor_new_auto(const QTypeDescriptor *witness, void *payload) {
    return quest_auto_new(quest_descriptor_some(witness), (QVal){ .p = payload });
}

/* ============================================================================
 * os/code: regions
 * ============================================================================ */

struct QCodeRegion {
    char   *base;
    int64_t size;
    bool    executable;
};

/* Where the next region is asked for. The code in a region reaches its
   data region's slots, and the binary's symbols, by adrp, within 4 GB of
   itself (jit/loader's page), and mmap takes the address as the start of its
   search for free pages: so the first region is asked for just above the
   runtime's own text, and each later one just after the last. The pages
   after the last may be taken (Darwin's shared cache begins 2 GB above the
   binary, and a region that ended just under it sent the next one 7 GB
   away, in three runs of a hundred while the collector's tables filled the
   pages between), so a region that lands out of reach is asked for again
   from the first address, where the search finds any gap below. */
static char *quest_code_next = NULL;

/* Whether a region is within reach: above the runtime's text and ending
   within 3.5 GB of it, so that any two such regions, and the binary, are
   within adrp's 4 GB of each other */
static bool quest_code_near(void *p, int64_t size) {
    uintptr_t text = (uintptr_t)&quest_code_reserve, a = (uintptr_t)p;
    return a >= text && a + (uintptr_t)size - text <= (uintptr_t)0xE0000000;
}

QCodeRegion *quest_code_reserve(int64_t size, bool executable) {
    int prot = PROT_READ | PROT_WRITE;
    int flags = MAP_PRIVATE | MAP_ANON;
    if (executable) {
#ifdef Q_HAVE_CODE_REGIONS
        prot |= PROT_EXEC;
        flags |= MAP_JIT;
#else
        quest_value_fail();
#endif
    }
    if (size <= 0) quest_value_fail();
    uintptr_t align = (uintptr_t)1 << 28;
    char *first = (char *)(((uintptr_t)&quest_code_reserve + align) & ~(align - 1));
    if (quest_code_next == NULL) quest_code_next = first;
    void *p = mmap(quest_code_next, (size_t)size, prot, flags, -1, 0);
    if (p == MAP_FAILED) quest_value_fail();
    if (!quest_code_near(p, size) && quest_code_next != first) {
        void *q = mmap(first, (size_t)size, prot, flags, -1, 0);
        if (q != MAP_FAILED && quest_code_near(q, size)) {
            munmap(p, (size_t)size);
            p = q;
        } else if (q != MAP_FAILED) {
            munmap(q, (size_t)size);
        }
    }
    quest_code_next = (char *)p + (((uintptr_t)size + 4095) & ~(uintptr_t)4095);
    QCodeRegion *r = (QCodeRegion *)quest_alloc(sizeof(QCodeRegion), &quest_layout_code_region);
    r->base = (char *)p;
    r->size = size;
    r->executable = executable;
    return r;
}

void *quest_code_base(QCodeRegion *r) {
    return r->base;
}

int64_t quest_code_size(QCodeRegion *r) {
    return r->size;
}

/* Copies n words of width bytes into r at offset, with the region writable
   for the thread meanwhile, and the instruction cache made coherent after */
static void quest_code_write(QCodeRegion *r, int64_t offset, const QArray *words, int64_t width) {
    int64_t n = words->length;
    if (offset < 0 || offset % width != 0 || n > (r->size - offset) / width) quest_value_fail();
    char *dest = r->base + offset;
#ifdef Q_HAVE_CODE_REGIONS
    if (r->executable) pthread_jit_write_protect_np(0);
#endif
    for (int64_t i = 0; i < n; ++i) {
        if (width == 4) {
            uint32_t w = (uint32_t)words->data[i].u;
            memcpy(dest + 4 * i, &w, 4);
        } else {
            uint64_t w = words->data[i].u;
            memcpy(dest + 8 * i, &w, 8);
        }
    }
#ifdef Q_HAVE_CODE_REGIONS
    if (r->executable) {
        pthread_jit_write_protect_np(1);
        sys_icache_invalidate(dest, (size_t)(n * width));
    }
#endif
}

void quest_code_write32(QCodeRegion *r, int64_t offset, QArray *words) {
    quest_code_write(r, offset, words, 4);
}

void quest_code_write64(QCodeRegion *r, int64_t offset, QArray *words) {
    quest_code_write(r, offset, words, 8);
}

/* ============================================================================
 * os/code: symbols
 * ============================================================================ */

void *quest_code_symbol(const QString *name) {
    return dlsym(RTLD_DEFAULT, name->data);
}

bool quest_code_is_null(void *v) {
    return v == NULL;
}

/* ============================================================================
 * os/code: calls
 * ============================================================================ */

static QRaised *quest_code_raised = NULL;

void quest_code_roots(QRootVisitor add) {
    add(&quest_code_raised, 1);
}

/* Calls entry under a handler that catches every exception with its frames,
   as a try whose else branch names the exception does: whatever backend built
   the code that raises, the handler's resume is null, so the raise jumps to
   its env_jmp. A fatal error in it jumps there too, as an exception of its
   own (quest_fatal) */
bool quest_code_call(void *entry) {
    QExceptionHandler h;
    h.prev = quest_current_exception_handler;
    h.catches = NULL;
    h.n_catches = Q_CATCH_ALL_TRACED;
    h.resume = NULL;
    h.sp = NULL;
    h.fp = NULL;
    QExceptionHandler *outer = quest_fatal_handler;
    quest_current_exception_handler = &h;
    quest_fatal_handler = &h;
    if (Q_SETJMP(h.env_jmp) == 0) {
        ((void (*)(void))entry)();
        quest_current_exception_handler = h.prev;
        quest_fatal_handler = outer;
        return false;
    }
    quest_current_exception_handler = h.prev;
    quest_fatal_handler = outer;
    quest_code_raised = quest_raised_capture(&quest_current_exception);
    return true;
}

QRaised *quest_code_last_raised(void) {
    return quest_code_raised;
}

QString *quest_code_exception_name(QRaised *r) {
    char *text = NULL;
    size_t length = 0;
    FILE *out = open_memstream(&text, &length);
    quest_write_exception(out, &r->state);
    fclose(out);
    QString *s = quest_string_new(text, (int64_t)length);
    free(text);
    return s;
}

QString *quest_code_raise_site(QRaised *r) {
    const char *loc = r->state.loc != NULL ? r->state.loc : "";
    return quest_string_new(loc, (int64_t)strlen(loc));
}

/* ============================================================================
 * os/code: the runtime's registries
 * ============================================================================ */

void quest_code_add_roots(void *low, void *high) {
    quest_gc_add_roots(low, high);
}

void quest_code_set_args(QArray *args) {
    quest_system_args = args;
}

/* ============================================================================
 * Describing the JIT's code to a debugger
 * ============================================================================ */

/* The GDB JIT interface (docs/jit.md section 3.12), which lldb reads when
   plugin.jit-loader.gdb.enable is on: a list of in-memory object files, each
   describing code the JIT loaded, and a function a debugger breaks on, called
   after each is added. The names and layout are the interface's; the JIT
   (questlang/jit/session) finds them with dlsym, links its objects into the
   list with os/value, and calls the function with os/code's call. */
struct jit_code_entry {
    struct jit_code_entry *next_entry;
    struct jit_code_entry *prev_entry;
    const char            *symfile_addr;
    uint64_t               symfile_size;
};

struct jit_descriptor {
    uint32_t               version;
    uint32_t               action_flag;
    struct jit_code_entry *relevant_entry;
    struct jit_code_entry *first_entry;
};

struct jit_descriptor __jit_debug_descriptor = { 1, 0, NULL, NULL };

__attribute__((noinline, used)) void __jit_debug_register_code(void) {
    __asm__ volatile("" ::: "memory");
}
