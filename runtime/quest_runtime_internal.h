/*
 * Quest C Runtime: Internal Declarations
 *
 * What the files of the runtime proper (quest_runtime.c, quest_exceptions.c,
 * quest_print.c, quest_types.c, quest_views.c, quest_os.c, and quest_stdlib.c)
 * share with each other but not with compiled code, which sees only
 * quest_runtime.h. Each file keeps the rest of its helpers static.
 */

#ifndef QUEST_RUNTIME_INTERNAL_H
#define QUEST_RUNTIME_INTERNAL_H

#include "quest_runtime.h"

/* Two descriptors being compared, in a proof about a recursive type that is
 * under way: the trail of quest_is_subtype (quest_types.c), and those of
 * proxies and layout equivalence (quest_views.c) */
typedef struct QSubtypePair {
    const QTypeDescriptor *sub;
    const QTypeDescriptor *super_type;
} QSubtypePair;

/* quest_exceptions.c: ends the program after an error's message has been
 * printed, printing the site loc it was raised at, if known, and the frames
 * running; and installs the guard that reports running out of stack (a no-op
 * where there is none) */
Q_NORETURN void quest_fail_at(const char *loc);
void quest_install_stack_guard(void);

/* quest_exceptions.c: a fatal error, one no handler catches, with its message
 * and the site loc of its cause, if known: it ends the program, as
 * quest_fail_at does, unless it is in code that os/code's call runs
 * (quest_code.c), whose handler quest_fatal_handler then is: it ends that
 * call, as an exception named "fatal: " and the message, so that the JIT
 * reports it as the program compiled would, and a REPL goes on */
Q_NORETURN void quest_fatal(const char *message, const char *loc);
extern QExceptionHandler *quest_fatal_handler;

/* quest_print.c: formats r without its sign, as the interpreter does */
void quest_format_real(double r, char *out, size_t n);

/* quest_views.c: an option's identity hash at its type t */
uint64_t quest_option_identity_hash(const QTypeDescriptor *t, const void *p);
uint64_t quest_variant_identity_hash(const QTypeDescriptor *t, QVariantVal x);

/* quest_stdlib.c: set up standard output, standard error, and standard input,
 * which quest_builtins_init does before anything else */
void quest_writer_init_std(void);
void quest_reader_init_std(void);

/* The statics and thread-locals of each file that hold heap pointers, which
 * quest_runtime_roots reports to the collector */
void quest_exceptions_roots(QRootVisitor add);
void quest_print_roots(QRootVisitor add);
void quest_types_roots(QRootVisitor add);
/* Whether an abstract type made of a document, of a module the program does
 * not link, agrees with the documents read before it (quest_types.c) */
bool quest_unlinked_abstract_agrees(const QTypeDescriptor *d);
void quest_views_roots(QRootVisitor add);
void quest_os_roots(QRootVisitor add);

/* Whether s cannot be given to C as a path or an argument: missing, or with a
 * NUL in it, where C would cut it short. The functions that take one raise the
 * error they raise for any other they cannot use. */
static inline bool quest_unusable_cstring(const QString *s) {
    return s == NULL || s->data == NULL || (s->length > 0 && memchr(s->data, 0, (size_t)s->length) != NULL);
}

/* Empty the trails of the comparisons in progress (quest_is_subtype's, and
 * layout equivalence's), which a raise abandons as it releases holds on
 * collections (quest_reraise): a comparison it left would otherwise leave its
 * pairs assumed for every later one */
void quest_types_abandon(void);
void quest_views_abandon(void);

#endif
