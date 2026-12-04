/*
 * Quest C Runtime: Printing Values
 *
 * Formatting reals as the interpreter does (the shortest digits that read back
 * as the value), and printing values for echo, by their descriptors, as the
 * interpreters print them.
 */

/* The POSIX functions -std=c99 hides on Linux (glibc) */
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "quest_runtime_internal.h"

/* The stream the printers write to: stdout, or while an echo is captured or an
 * exception written, the stream that takes it (quest_print_stream). C does not
 * promise that stdout can be assigned, so it is not. */
static FILE *quest_print_stream = NULL;
#define quest_out (quest_print_stream != NULL ? quest_print_stream : stdout)

/* Reads back the decimal d1.d2d3...dn * 10^x. */
static double quest_decimal_value(const char *digits, int nd, int x) {
    char buf[48];
    snprintf(buf, sizeof(buf), "%c.%.*se%d", digits[0], nd - 1, digits + 1, x);
    return strtod(buf, NULL);
}

/* Adds delta (+1 or -1) to the last of nd digits; returns false when the result
 * would gain or lose a digit. */
static int quest_digits_step(char *digits, int nd, int delta) {
    for (int i = nd - 1; i >= 0; i--) {
        int d = digits[i] - '0' + delta;
        if (d >= 0 && d <= 9) { digits[i] = (char)('0' + d); return digits[0] != '0'; }
        digits[i] = delta > 0 ? '0' : '9';
    }
    return 0;
}

/* The shortest decimal digits that read back as r (finite, > 0), choosing the
   one nearest r when several of that length do, as Python's repr does. Sets *x
   so that r is about d1.d2d3... * 10^x; returns the digit count. */
static int quest_shortest_digits(double r, char *digits, int *x) {
    for (int p = 1; p <= 17; p++) {
        char sci[40];
        snprintf(sci, sizeof(sci), "%.*e", p - 1, r);  /* the correctly rounded p-digit decimal */
        char *e = strchr(sci, 'e');
        int nd = 0;
        for (char *c = sci; c < e; c++) if (*c != '.') digits[nd++] = *c;
        *x = atoi(e + 1);
        if (quest_decimal_value(digits, nd, *x) == r) return nd;
        /* Beside a power of two the doubles' spacing differs on each side, so a
           p-digit neighbor of the nearest decimal can read back as r when the
           nearest does not. */
        for (int delta = -1; delta <= 1; delta += 2) {
            char cand[20];
            memcpy(cand, digits, (size_t)nd);
            if (quest_digits_step(cand, nd, delta) && quest_decimal_value(cand, nd, *x) == r) {
                memcpy(digits, cand, (size_t)nd);
                return nd;
            }
        }
    }
    return 17;  /* not reached: 17 significant digits always read back */
}

/* Formats r without its sign, as the interpreter does (Python's repr): the
   shortest digits that read back as r, in fixed notation for 1e-4 <= |r| < 1e16
   (with ".0" when integral), otherwise d[.ddd]e+XX; an infinity is "inf". The
   caller writes the sign, "~" for conv.real and "-" for displays. See
   docs/type-system.md §6.3.2. */
void quest_format_real(double r, char *out, size_t n) {
    r = fabs(r);
    if (isinf(r)) { snprintf(out, n, "inf"); return; }
    if (r == 0.0) { snprintf(out, n, "0.0"); return; }
    char digits[20];
    int x;
    int nd = quest_shortest_digits(r, digits, &x);
    while (nd > 1 && digits[nd - 1] == '0') nd--;
    digits[nd] = '\0';
    int decpt = x + 1;  /* r = 0.d1d2... * 10^decpt */
    if (decpt <= -4 || decpt > 16) {
        if (nd == 1) snprintf(out, n, "%ce%c%02d", digits[0], x < 0 ? '-' : '+', abs(x));
        else snprintf(out, n, "%c.%se%c%02d", digits[0], digits + 1, x < 0 ? '-' : '+', abs(x));
    } else if (decpt <= 0) {
        snprintf(out, n, "0.%.*s%s", -decpt, "0000", digits);
    } else if (decpt >= nd) {
        snprintf(out, n, "%s%.*s.0", digits, decpt - nd, "0000000000000000");
    } else {
        snprintf(out, n, "%.*s.%s", decpt, digits, digits + decpt);
    }
}

/* Writes a real as the interpreter does: conv.real's digits, with "-" rather
 * than "~" for negatives */
static void quest_put_real(double r) {
    char buf[48];
    quest_format_real(r, buf, sizeof(buf));
    if (signbit(r)) putc('-', quest_out);
    fputs(buf, quest_out);
}

/* A character of a char or string literal, escaped as the interpreter writes
 * it, into out (at most 4 characters and a NUL); returns its length */
static int quest_escape_char(unsigned char c, char quote, char out[5]) {
    switch (c) {
        case '\n': return snprintf(out, 5, "\\n");
        case '\t': return snprintf(out, 5, "\\t");
        case '\r': return snprintf(out, 5, "\\r");
        case '\\': return snprintf(out, 5, "\\\\");
        default: break;
    }
    if (c == (unsigned char)quote) return snprintf(out, 5, "\\%c", c);
    if (c >= 32 && c <= 126) return snprintf(out, 5, "%c", c);
    return snprintf(out, 5, "\\x%02x", c);
}

/* Writes a character of a char or string literal, escaped */
static void quest_put_escaped_char(unsigned char c, char quote) {
    char out[5];
    fwrite(out, 1, (size_t)quest_escape_char(c, quote, out), quest_out);
}

/* The REPL's results, captured while the JIT runs an input (docs/jit.md
 * section 3.8): the echo printers below write to the capture's stream, made
 * quest_print_stream while they write, rather than to stdout, so the
 * program's own output is not captured */
static FILE  *quest_echo_stream = NULL;
static char  *quest_echo_buffer = NULL;
static size_t quest_echo_length = 0;

void quest_echo_capture(void) {
    if (quest_echo_stream != NULL) {
        fclose(quest_echo_stream);
        free(quest_echo_buffer);
    }
    quest_echo_buffer = NULL;
    quest_echo_length = 0;
    quest_echo_stream = open_memstream(&quest_echo_buffer, &quest_echo_length);
}

QString *quest_echo_captured(void) {
    if (quest_echo_stream == NULL) return quest_string_new("", 0);
    fclose(quest_echo_stream);
    QString *s = quest_string_new(quest_echo_buffer, (int64_t)quest_echo_length);
    free(quest_echo_buffer);
    quest_echo_stream = NULL;
    quest_echo_buffer = NULL;
    return s;
}

/* An echo printer's body writes to the capture's stream, if any */
#define Q_ECHO_BEGIN                                       \
    FILE *q_echo_saved = quest_print_stream;               \
    if (quest_echo_stream != NULL) quest_print_stream = quest_echo_stream
#define Q_ECHO_END quest_print_stream = q_echo_saved

/* Writes text and a newline: what echo shows of a phrase without a value (a
 * declaration of a type, say) */
void quest_echo_text(const char *text) {
    Q_ECHO_BEGIN;
    fputs(text, quest_out);
    putc('\n', quest_out);
    Q_ECHO_END;
}

/* Writes prefix, val, suffix, and a newline. kind says how to write the value,
 * as the interpreter writes a value of that type (format_value_with_type): a
 * base type (Int, Real, Bool, Char, String, Ok, or Word), "fun" for a function,
 * "hidden" for a value of an abstract type, and anything else as <val>
 * (compiled code writes values of other types with quest_print_typed). */
void quest_print_value(const char *prefix, QVal val, const char *kind, const char *suffix) {
    Q_ECHO_BEGIN;
    fputs(prefix, quest_out);
    if (strcmp(kind, "Int") == 0) {
        fprintf(quest_out, "%lld", (long long)val.i);
    } else if (strcmp(kind, "Real") == 0) {
        quest_put_real(val.r);
    } else if (strcmp(kind, "Bool") == 0) {
        fputs(val.i ? "true" : "false", quest_out);
    } else if (strcmp(kind, "Char") == 0) {
        putc('\'', quest_out);
        quest_put_escaped_char((unsigned char)val.i, '\'');
        putc('\'', quest_out);
    } else if (strcmp(kind, "String") == 0) {
        const QString *s = (const QString *)val.p;
        putc('"', quest_out);
        for (int64_t i = 0; s != NULL && i < s->length; ++i) quest_put_escaped_char((unsigned char)s->data[i], '"');
        putc('"', quest_out);
    } else if (strcmp(kind, "Ok") == 0) {
        fputs("ok", quest_out);
    } else if (strcmp(kind, "Word") == 0 || strcmp(kind, "Word.T") == 0 || strcmp(kind, "word.T") == 0) {
        fprintf(quest_out, "16#%llx#", (unsigned long long)val.u);
    } else if (strcmp(kind, "fun") == 0) {
        fputs("<fun>", quest_out);
    } else if (strcmp(kind, "hidden") == 0) {
        fputs("<hidden>", quest_out);
    } else {
        fputs("<val>", quest_out);
    }
    fputs(suffix, quest_out);
    putc('\n', quest_out);
    Q_ECHO_END;
}

/* Writes the result of an expression of type type_name, whose value is
 * formatted by that name (see quest_print_value); nothing for Ok */
void quest_print_val(QVal val, const char *type_name) {
    if (type_name == NULL || strcmp(type_name, "Ok") == 0) return;
    bool is_word = strcmp(type_name, "Word") == 0 || strcmp(type_name, "word.T") == 0;
    const char *shown = is_word ? "Word.T" : type_name;
    size_t n = strlen(shown) + 4;
    char *suffix = (char *)malloc(n);
    if (suffix == NULL) {
        fprintf(stderr, "quest: out of memory printing a value\n");
        abort();
    }
    snprintf(suffix, n, " : %s", shown);
    quest_print_value("", val, type_name, suffix);
    free(suffix);
}


/* Writes a string literal, escaped as the interpreter does */
static void quest_put_string(const QString *s) {
    putc('"', quest_out);
    for (int64_t i = 0; s != NULL && i < s->length; ++i) quest_put_escaped_char((unsigned char)s->data[i], '"');
    putc('"', quest_out);
}

/* The tuples, records, arrays, and auto values being written, so that a
 * cyclic value is cut off as the interpreter does; the table grows with the
 * nesting, so that a cycle of any length is found */
static const void **quest_print_nesting = NULL;
static int quest_print_depth = 0, quest_print_capacity = 0;

/* Whether p is already being written */
static bool quest_print_seen(const void *p) {
    for (int i = 0; p != NULL && i < quest_print_depth; ++i) {
        if (quest_print_nesting[i] == p) return true;
    }
    return false;
}

/* Notes that p is being written, until the matching quest_print_leave */
static void quest_print_push(const void *p) {
    if (quest_print_depth == quest_print_capacity) {
        int capacity = quest_print_capacity == 0 ? 64 : 2 * quest_print_capacity;
        const void **grown = realloc(quest_print_nesting, (size_t)capacity * sizeof *grown);
        if (grown == NULL) {
            fprintf(stderr, "quest: out of memory printing a value\n");
            abort();
        }
        for (int i = quest_print_capacity; i < capacity; ++i) grown[i] = NULL;
        quest_print_nesting = grown;
        quest_print_capacity = capacity;
    }
    quest_print_nesting[quest_print_depth++] = p;
}

/* Starts writing the aggregate at p, or returns false (writing opening and "
 * ... end") if p is already being written; a true result is matched by a call
 * of quest_print_leave */
static bool quest_print_enter(const void *p, const char *opening) {
    if (quest_print_seen(p)) {
        fprintf(quest_out, "%s ... end", opening);
        return false;
    }
    quest_print_push(p);
    fputs(opening, quest_out);
    return true;
}

static void quest_print_leave(void) {
    quest_print_nesting[--quest_print_depth] = NULL;
}

/* The type components of the auto values whose components are being written,
 * innermost first: a component's type refers to the i'th as the bound type
 * variable quest_type_bound_vars[i] (its de Bruijn index) */
typedef struct QWitnesses {
    const QTypeDescriptor *type;
    const struct QWitnesses *outer;
} QWitnesses;

static void quest_put_value(QVal v, const QTypeDescriptor *t, const QWitnesses *witness);

/* Writes the elements of a tuple of type t, or of the payload (of tuple type t)
 * of an option of type opt_t, with its type components among them (through a
 * proxy, or not) */
static void quest_put_elements(const void *v, const QTypeDescriptor *t, const QTypeDescriptor *opt_t,
                               const QWitnesses *witness) {
    const QTupleTypeDescriptor *meta = (const QTupleTypeDescriptor *)t->extra;
    if (meta == NULL) return;
    size_t c = 0;
    for (size_t i = 0; i <= meta->element_count; ++i) {
        for (; c < meta->component_count && meta->components[c].position <= i; ++c) {
            fprintf(quest_out, " %s", meta->components[c].text);
        }
        if (i == meta->element_count) break;
        const QTupleElementDescriptor *e = &meta->elements[i];
        putc(' ', quest_out);
        if (e->name != NULL && e->name[0] != '\0') fprintf(quest_out, "%s=", e->name);
        QVal ev = opt_t != NULL ? quest_option_element(v, opt_t, i) : quest_tuple_element(v, t, i);
        quest_put_value(ev, e->type, witness);
    }
}

/* Writes a tuple-shaped block as `tuple ... end` */
static void quest_put_tuple(const void *v, const QTypeDescriptor *t, const QTypeDescriptor *opt_t,
                            const QWitnesses *witness) {
    if (!quest_print_enter(quest_unproxy(v), "tuple")) return;
    quest_put_elements(v, t, opt_t, witness);
    fputs(" end", quest_out);
    quest_print_leave();
}

/* Writes a value of the type t as the interpreter does
 * (format_value_with_type). witness is the type components of the auto values
 * whose components are being written, which a component's type refers to as
 * type parameters: the innermost auto value's own, and those of the auto values
 * it is inside, as the interpreters have them in hand. */
static void quest_put_value(QVal v, const QTypeDescriptor *t, const QWitnesses *witness) {
    if (t == NULL) {
        fputs("<val>", quest_out);
        return;
    }
    switch (t->kind) {
        case QTYPE_KIND_INT:
            fprintf(quest_out, "%lld", (long long)v.i);
            return;
        case QTYPE_KIND_REAL:
            quest_put_real(v.r);
            return;
        case QTYPE_KIND_BOOL:
            fputs(v.i ? "true" : "false", quest_out);
            return;
        case QTYPE_KIND_CHAR:
            putc('\'', quest_out);
            quest_put_escaped_char((unsigned char)v.i, '\'');
            putc('\'', quest_out);
            return;
        case QTYPE_KIND_STRING:
            quest_put_string((const QString *)v.p);
            return;
        case QTYPE_KIND_OK:
            fputs("ok", quest_out);
            return;
        case QTYPE_KIND_FUN:
            fputs("<fun>", quest_out);
            return;
        case QTYPE_KIND_TUPLE:
            quest_put_tuple(v.p, t, NULL, witness);
            return;
        case QTYPE_KIND_RECORD: {
            const QRecordVal *rec = (const QRecordVal *)v.p;
            const QRecordTypeDescriptor *meta = (const QRecordTypeDescriptor *)t->extra;
            if (rec == NULL || meta == NULL || meta->field_count == 0) {
                fputs("record end", quest_out);
                return;
            }
            if (!quest_print_enter(rec->val, "record")) return;
            /* The fields are sorted by name, as the interpreter writes them */
            for (size_t i = 0; i < meta->field_count; ++i) {
                fprintf(quest_out, " %s=", meta->fields[i].name);
                quest_put_value(quest_record_field_value(*rec, t, i), meta->fields[i].type, witness);
            }
            fputs(" end", quest_out);
            quest_print_leave();
            return;
        }
        case QTYPE_KIND_VARIANT:
        case QTYPE_KIND_OPTION: {
            const QVariantTypeDescriptor *meta = (const QVariantTypeDescriptor *)t->extra;
            const char *opening = t->kind == QTYPE_KIND_VARIANT ? "variant" : "option";
            if (v.p == NULL || meta == NULL) {
                fputs("<val>", quest_out);
                return;
            }
            /* A variant is a QVariantVal; an option points to its tag followed
             * by its payload, laid out as the payload's tuple type; an option
             * may be a proxy (quest_option_tag, quest_option_element) */
            int64_t tag = t->kind == QTYPE_KIND_VARIANT ? ((const QVariantVal *)v.p)->tag : quest_option_tag(v.p);
            if (tag < 0 || (size_t)tag >= meta->case_count) {
                fputs("<val>", quest_out);
                return;
            }
            const QVariantCaseDescriptor *c = &meta->cases[tag];
            fprintf(quest_out, "%s %s", opening, c->name);
            const QTypeDescriptor *payload_type = c->payload_type;
            if (payload_type != NULL && payload_type->kind != QTYPE_KIND_OK) {
                fputs(" with ", quest_out);
                if (t->kind == QTYPE_KIND_VARIANT) {
                    quest_put_value(((const QVariantVal *)v.p)->payload, payload_type, witness);
                } else {
                    if (payload_type->kind == QTYPE_KIND_TUPLE) {
                        quest_put_tuple(v.p, payload_type, t, witness);
                    } else {
                        quest_put_value(quest_option_element(v.p, t, 0), payload_type, witness);
                    }
                }
            }
            fputs(" end", quest_out);
            return;
        }
        case QTYPE_KIND_ARRAY: {
            const QTypeDescriptor *elem = ((const QArrayTypeDescriptor *)t->extra)->element_type;
            if (v.p == NULL) {
                fputs("array of end", quest_out);
                return;
            }
            if (!quest_print_enter(v.p, "array of")) return;
            /* Each element is its QVal form (records and variants boxed) */
            int64_t length = ((const QArray *)v.p)->length;
            for (int64_t i = 0; i < length; ++i) {
                putc(' ', quest_out);
                quest_put_value(((const QArray *)v.p)->data[i], elem, witness);
            }
            fputs(" end", quest_out);
            quest_print_leave();
            return;
        }
        case QTYPE_KIND_AUTO: {
            const QAuto *a = (const QAuto *)v.p;
            const QAutoTypeDescriptor *meta = (const QAutoTypeDescriptor *)t->extra;
            if (a == NULL || meta == NULL) {
                fputs("<val>", quest_out);
                return;
            }
            /* A module's abstract type declared again at the REPL is named
             * module.T#id, its own name at run time, and written as declared */
            const char *type_name = a->type_desc != NULL ? a->type_desc->name : "?";
            int shown = (int)strlen(type_name);
            if (a->type_desc != NULL && a->type_desc->kind == QTYPE_KIND_OPAQUE) {
                const char *hash = strchr(type_name, '#');
                if (hash != NULL) shown = (int)(hash - type_name);
            }
            /* entered by the auto value itself, which a component may
             * hold, as the interpreter's formatTyped cuts it */
            if (quest_print_seen(a)) {
                fprintf(quest_out, "auto :%.*s with ... end", shown, type_name);
                return;
            }
            quest_print_push(a);
            fprintf(quest_out, "auto :%.*s with", shown, type_name);
            const QWitnesses own = { a->type_desc, witness };
            const char *payload = (const char *)a->payload.p;
            for (size_t i = 0; payload != NULL && i < meta->component_count; ++i) {
                const QAutoComponentDescriptor *c = &meta->components[i];
                QVal cv = quest_slot_read(payload + c->offset);
                fprintf(quest_out, " %s=", c->name);
                quest_put_value(cv, c->type, &own);
            }
            fputs(" end", quest_out);
            quest_print_leave();
            return;
        }
        case QTYPE_KIND_EXCEPTION: {
            const QException *exc = (const QException *)v.p;
            fprintf(quest_out, "exception %s", exc != NULL && exc->name != NULL ? exc->name : "?");
            return;
        }
        case QTYPE_KIND_BOUND_VAR:
        {
            /* An auto value's components refer to its type component as the
             * innermost type parameter, and to those of the auto values it is
             * inside as the ones further out */
            const QWitnesses *w = witness;
            if (t >= quest_type_bound_vars && t < quest_type_bound_vars + Q_MAX_BOUND_VARS) {
                for (size_t i = (size_t)(t - quest_type_bound_vars); w != NULL && i > 0; --i) w = w->outer;
            } else {
                w = NULL;
            }
            if (w != NULL && w->type != NULL) {
                quest_put_value(v, w->type, NULL);
            } else {
                fputs("<hidden>", quest_out);
            }
            return;
        }
        case QTYPE_KIND_STORED:
            /* A value laid out as generic code stores its type argument:
             * converted to that type's own layout */
            quest_put_value(quest_convert(v, t, quest_stored_type(t)), quest_stored_type(t), witness);
            return;
        case QTYPE_KIND_HOLE:
        case QTYPE_KIND_OPERATOR:
        case QTYPE_KIND_APP:
            /* Only in descriptor templates or operator positions, which no value has */
            fputs("<hidden>", quest_out);
            return;
        case QTYPE_KIND_OPAQUE:
            /* Word.T is a library type with literals of its own; any other
             * abstract type's values are hidden */
            if (t->name != NULL && (strcmp(t->name, "Word.T") == 0 || strcmp(t->name, "word.T") == 0)) {
                fprintf(quest_out, "16#%llx#", (unsigned long long)v.u);
            } else {
                fputs("<hidden>", quest_out);
            }
            return;
    }
    fputs("<val>", quest_out);
}

void quest_write_exception(FILE *out, const QExceptionState *state) {
    fputs((state->exc != NULL && state->exc->name != NULL) ? state->exc->name : "<unknown>", out);
    if (state->payload_type == NULL || state->payload_text == NULL) return;
    fputs(" with ", out);
    /* What the program wrote first comes first */
    fflush(stdout);
    FILE *saved = quest_print_stream;
    quest_print_stream = out;
    quest_put_value(state->payload, state->payload_type, NULL);
    quest_print_stream = saved;
    fprintf(out, ":%s", state->payload_text);
}

void quest_print_typed(const char *prefix, QVal val, const QTypeDescriptor *type, const char *suffix) {
    Q_ECHO_BEGIN;
    fputs(prefix, quest_out);
    quest_put_value(val, type, NULL);
    fputs(suffix, quest_out);
    putc('\n', quest_out);
    Q_ECHO_END;
}

/* This file's global roots, for the collector and its roots check */
void quest_print_roots(QRootVisitor add) {
    add(&quest_echo_buffer, 1);
    if (quest_print_nesting != NULL) add(quest_print_nesting, (size_t)quest_print_capacity);
}
