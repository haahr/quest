"""The effects table of the self-hosted compiler's runtime functions
(questlang/ssa/runtimeFunctions, docs/ssa.md section 2.2) against what the
functions do: a C harness calls each function with representative arguments
and fails a call that does what its entry denies.

The passes trust the table. Value numbering keeps a load across a call whose
entry says memoryNone or memoryReads, the cells and constants passes keep a
value in a register across one, a call that cannot raise needs no handler's
state, and the barrier pass (ssa/barriers) takes a call that does not allocate
as one that cannot collect, after which a store into a young object needs no
barrier. The prototypes are checked against quest_runtime.h
(test_runtime_layout.py); this test checks the effects. Each call runs inside:

- an exception handler that catches everything (Q_CATCH_ALL), as compiled
  code's try does: a raise from a function whose entry says it cannot raise
  is wrong, and a raise from any other means the case's arguments are not
  valid ones;
- for an entry that denies writes (memoryNone or memoryReads), a snapshot,
  before and after, of every object the test made (the arguments and what
  they point to, at any depth), the runtime's objects it handed the test
  (proxies, offset tables, view maps, strings, descriptors), the test's
  globals, and the runtime's globals compiled code loads (the exception state
  and the collector's heap bounds and tables' addresses). What the table's
  comments allow such a call to write is outside the snapshot: an object's
  header word (the collector's mark and the barrier's logged bit), the
  collector's log and card table, the allocator's cursors, the runtime's
  memo tables (offset tables, view maps, instances, adapters), and a proxy's
  cache of converted elements, which only the runtime reads;
- for an entry that says memoryNone, a page with no access: the case passes
  pointers into it as the values a function only stores (a record's payload
  and offset table, an array's initial element, an auto value's payload, a
  site), so that reading or writing through one faults. A memoryNone function
  may still read immutable metadata, a layout or a descriptor, as quest_alloc
  reads its layout; no program-visible state is reachable from these
  functions but through their pointer arguments, so a check of the program's
  other globals would find nothing to catch;
- for an entry that says it does not allocate, a comparison of the
  allocator's cursors and limits, which every allocation in the collected
  heap moves.

Every function the table has whose entry denies something a returning call
could observe must have cases here or an exclusion with its reason, and every
case must name a function of the table, so that a new entry cannot be skipped
silently. A function that never returns (noReturn, the raises) denies nothing
observable: the handler it raises to starts with nothing owed. Probes, calls
that do each forbidden thing, show that the harness catches each.

The discrepancies the harness finds that the table has not followed yet are
in KNOWN, each with what the function did; a known one that stops happening
fails, so that the entry is removed when the table or the runtime is fixed."""

from __future__ import annotations

import os
import re
import sys
import tempfile
import unittest
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "bootstrap" / "python"))

from quest.build.compiler_runner import compile_c_source, run_binary

TABLE = ROOT / "questlang" / "ssa" / "runtimefunctions.mod.quest"


@dataclass(frozen=True)
class Effects:
    """A table entry's effects, as runtimeFunctions.Effects has them"""
    memory: str
    raises: bool
    allocates: bool
    no_return: bool


def without_comments(text: str) -> str:
    """Quest text without its comments, which nest"""
    out, depth, i = [], 0, 0
    while i < len(text):
        if text.startswith("(*", i):
            depth, i = depth + 1, i + 2
        elif depth > 0 and text.startswith("*)", i):
            depth, i = depth - 1, i + 2
        else:
            if depth == 0:
                out.append(text[i])
            i += 1
    return "".join(out)


EFFECTS = re.compile(r"effects\(\s*(memory\w+)\s+(true|false)\s+(true|false)\s+(true|false)\s*\)")


def parse_table() -> dict[str, Effects]:
    """Each function of the table by its name. An entry is fn("name" result
    params e), where e is effects(...) or unknownEffects; the entries are
    split at each fn(, and an entry's effects are the first after its name."""
    text = without_comments(TABLE.read_text(encoding="utf-8"))
    unknown = re.search(r"let unknownEffects\s*=\s*" + EFFECTS.pattern, text)
    assert unknown is not None, "the table's unknownEffects is not where the test looks"
    start = text.index("let functions = array of")
    end = text.index("let function(", start)
    table = {}
    entries = re.split(r"\bfn\(", text[start:end])[1:]
    for entry in entries:
        name = re.match(r'\s*"([^"]+)"', entry)
        assert name is not None, f"a table entry the test cannot read: {entry[:80]!r}"
        effects = EFFECTS.search(entry)
        if effects is not None:
            groups = effects.groups()
        elif re.search(r"\bunknownEffects\b", entry):
            groups = unknown.groups()
        else:
            raise AssertionError(f"no effects in the table's entry for {name.group(1)}")
        memory, raises, allocates, no_return = groups
        table[name.group(1)] = Effects(memory, raises == "true", allocates == "true", no_return == "true")
    return table


def denies_something(e: Effects) -> bool:
    """Whether an entry denies what a call that returns could be seen to do:
    a write, a raise, or an allocation"""
    return not e.no_return and (e.memory != "memoryWrites" or not e.raises or not e.allocates)


@dataclass(frozen=True)
class Case:
    """A call of a function: its label (no colons), the statement that calls
    it, C declarations and statements that make its arguments (run before
    the snapshot), a condition the call's results must meet for the case to
    test what it means to, statements to run after it, whether it passes
    pointers into the page with no access (protected), and the reason, if
    any, the allocation check does not apply"""
    label: str
    call: str
    setup: str = ""
    expect: str = ""
    after: str = ""
    protected: bool = False
    no_alloc_check: str = ""


# Making a proxy of a pair (Tuple :Big var :Int end at Tuple :Mid var :Int
# end) and of options (Option a(x: Big) c end at Option a(x: Mid) b c end)
PAIR_PROXY = ('Pair *pair = new_pair(); void *p = proxy(pair, &pair_big_desc, &pair_mid_desc);'
              ' REQUIRE(quest_is_proxy(p), "the pair was not proxied");')
OPT_A_PROXY = ('Opt *o = new_opt_a(); void *p = proxy(o, &opt_from_desc, &opt_to_desc);'
               ' REQUIRE(quest_is_proxy(p), "the option was not proxied");')
OPT_C_PROXY = ('Opt *o = new_opt_c(); void *p = proxy(o, &opt_from_desc, &opt_to_desc);'
               ' REQUIRE(quest_is_proxy(p), "the option was not proxied");')
CAPTURE = "quest_echo_capture();"
CAPTURED = "quest_echo_captured();"

# The functions run first, in this order, before the test makes anything:
# they make the runtime the other cases run in
INIT = ("quest_gc_init", "quest_builtins_init")

CASES: dict[str, list[Case]] = {
    "puts": [Case("a line", 'puts("effects: a line puts writes")')],
    "quest_alloc": [Case("16 bytes", "p = quest_alloc(16, &quest_layout_record_box)", "void *p = NULL;", "p != NULL")],
    "quest_alloc_exception": [
        Case("a name", "e = quest_alloc_exception(exception_name)", "const QException *e = NULL;",
             "e != NULL && e->name == exception_name"),
    ],
    "quest_array_new": [
        Case("three elements", "a = quest_array_new(3, (QVal){ .p = PROTECTED(0) }, &quest_layout_array_pointer)",
             "QArray *a = NULL;", "a->length == 3 && a->data[2].p == PROTECTED(0)", protected=True),
        Case("no elements", "a = quest_array_new(0, (QVal){ .p = PROTECTED(0) }, &quest_layout_array_pointer)",
             "QArray *a = NULL;", "a->length == 0", protected=True),
        Case("a count no memory holds", "a = quest_array_new(INT64_C(2305843009213693952), Q_OK_VAL, "
             "&quest_layout_array_scalar)", "QArray *a = NULL;"),
    ],
    "quest_auto_new": [
        Case("an Int's component", "a = quest_auto_new(&quest_type_Int, (QVal){ .p = PROTECTED(8) })",
             "QAuto *a = NULL;", "a->type_desc == &quest_type_Int && a->payload.p == PROTECTED(8)", protected=True),
    ],
    # An old object's barrier logs it, writing its header and the log; a
    # young one's does nothing
    "quest_barrier": [
        Case("an old object", "quest_barrier(o)",
             'QVal *o = object("an old object", 2 * sizeof(QVal)); quest_gc_collect();',
             "(((const uintptr_t *)o)[-1] & Q_HEADER_LOGGED) != 0"),
        Case("an object in the log", "quest_barrier(o)",
             'QVal *o = object("an old object", 2 * sizeof(QVal)); quest_gc_collect(); quest_barrier(o);'),
        Case("a young object", "quest_barrier(o)", 'QVal *o = object("a young object", 2 * sizeof(QVal));'),
    ],
    "quest_barrier_slot": [
        Case("a slot of an old object", "quest_barrier_slot(&o[3])",
             'QVal *o = object("an old object", 8 * sizeof(QVal)); quest_gc_collect();',
             "quest_gc_cards[((uintptr_t)&o[3] - quest_gc_heap_lo) >> Q_GC_CARD_BITS] != 0"),
        Case("a static slot", "quest_barrier_slot(&program_globals[2])"),
    ],
    "quest_builtins_init": [Case("with main's arguments", "quest_builtins_init(argc, argv)")],
    "quest_convert": [
        Case("a tuple to a proxy", "v = quest_convert((QVal){ .p = pair }, &pair_big_desc, &pair_mid_desc)",
             "Pair *pair = new_pair(); QVal v = Q_OK_VAL;", "quest_is_proxy(v.p) && quest_unproxy(v.p) == pair"),
        Case("a proxy to its original's type", "v = quest_convert((QVal){ .p = p }, &pair_mid_desc, &pair_big_desc)",
             PAIR_PROXY + " QVal v = Q_OK_VAL;", "v.p == pair"),
        Case("a record to a narrower view", "v = quest_convert((QVal){ .p = bx }, &big_desc, &mid_desc)",
             "QRecordVal *bx = big_box(); QVal v = Q_OK_VAL;", "v.p != bx && ((QRecordVal *)v.p)->val == bx->val"),
        Case("an option to a proxy", "v = quest_convert((QVal){ .p = o }, &opt_from_desc, &opt_to_desc)",
             "Opt *o = new_opt_a(); QVal v = Q_OK_VAL;", "quest_is_proxy(v.p) && quest_unproxy(v.p) == o"),
    ],
    "quest_echo_capture": [Case("a capture", "quest_echo_capture()", after=CAPTURED)],
    "quest_echo_captured": [
        Case("a line captured", "s = quest_echo_captured()", CAPTURE + ' quest_echo_text("line"); QString *s = NULL;',
             's->length == 5 && memcmp(s->data, "line\\n", 5) == 0'),
        Case("no capture", "s = quest_echo_captured()", "QString *s = NULL;", "s->length == 0"),
    ],
    "quest_echo_text": [Case("a line", 'quest_echo_text("a line")', CAPTURE, after=CAPTURED)],
    "quest_fun_signature_equivalent": [
        Case("functions of records", "r = quest_fun_signature_equivalent(mid_to_big, big_to_mid)",
             "const QTypeDescriptor *mid_to_big = fun_desc(&mid_desc, &big_desc),"
             " *big_to_mid = fun_desc(&big_desc, &mid_desc); bool r = false;", "r"),
        Case("an Int's and a record's", "r = quest_fun_signature_equivalent(mid_to_big, int_to_big)",
             "const QTypeDescriptor *mid_to_big = fun_desc(&mid_desc, &big_desc),"
             " *int_to_big = fun_desc(&quest_type_Int, &big_desc); bool r = true;", "!r"),
    ],
    # The slow path stores the header word; the caller sets the object's
    # start bit, as quest_gc_bump's callers do
    "quest_gc_alloc_slow": [
        Case("24 bytes", "base = quest_gc_alloc_slow(sizeof(uintptr_t) + 16, &quest_layout_record_box)",
             "uintptr_t *base = NULL;",
             "base != NULL && (base[0] & Q_HEADER_LAYOUT_MASK) == (uintptr_t)&quest_layout_record_box",
             after="quest_gc_note_start(base + 1);"),
    ],
    "quest_gc_init": [Case("at the start", "quest_gc_init()",
                           no_alloc_check="it makes the heap the allocation cursors point into")],
    "quest_instantiate_descriptor": [
        Case("a template not yet instantiated", "d = quest_instantiate_descriptor(&a_int_template, 1, template_args)",
             "const QTypeDescriptor *d = NULL;", "d != NULL && d->kind == QTYPE_KIND_TUPLE && d != &a_int_template"),
        Case("a template instantiated before", "d = quest_instantiate_descriptor(&a_int_template, 1, template_args)",
             "const QTypeDescriptor *first = quest_instantiate_descriptor(&a_int_template, 1, template_args);"
             ' keep(first); watch("an instance", first, sizeof *first); const QTypeDescriptor *d = NULL;',
             "d == first"),
    ],
    "quest_is_subtype": [
        Case("records", "r = quest_is_subtype(&big_desc, &mid_desc)", "bool r = false;", "r"),
        Case("records not subtypes", "r = quest_is_subtype(&mid_desc, &big_desc)", "bool r = true;", "!r"),
        Case("tuples", "r = quest_is_subtype(&pair_big_desc, &pair_mid_desc)", "bool r = false;", "r"),
        Case("options", "r = quest_is_subtype(&opt_from_desc, &opt_to_desc)", "bool r = false;"),
        Case("functions", "r = quest_is_subtype(mid_to_big, big_to_mid)",
             "const QTypeDescriptor *mid_to_big = fun_desc(&mid_desc, &big_desc),"
             " *big_to_mid = fun_desc(&big_desc, &mid_desc); bool r = false;", "r"),
    ],
    "quest_layout_equivalent": [
        Case("records", "r = quest_layout_equivalent(&big_desc, &mid_desc)", "bool r = false;"),
        Case("tuples", "r = quest_layout_equivalent(&pair_big_desc, &pair_mid_desc)", "bool r = false;"),
        Case("a template's instance", "r = quest_layout_equivalent(d, &a_string_int_desc)",
             "const QTypeDescriptor *d = quest_instantiate_descriptor(&a_int_template, 1, template_args);"
             " bool r = false;", "r"),
    ],
    "quest_option_is": [
        Case("a case without components", "r = quest_option_is(&opt_from_desc, c1, c2)",
             "Opt *c1 = new_opt_c(), *c2 = new_opt_c(); bool r = false;", "r"),
        Case("a case with components", "r = quest_option_is(&opt_from_desc, a1, a2)",
             "Opt *a1 = new_opt_a(), *a2 = new_opt_a(); bool r = true;", "!r"),
        Case("a proxy and its original", "r = quest_option_is(&opt_to_desc, p, o)", OPT_A_PROXY + " bool r = false;",
             "r"),
        Case("two proxies of case c", "r = quest_option_is(&opt_to_desc, p, p2)",
             OPT_C_PROXY + " void *p2 = proxy(new_opt_c(), &opt_from_desc, &opt_to_desc); bool r = false;", "r"),
    ],
    "quest_print_typed": [
        Case("a String", 'quest_print_typed("s = ", (QVal){ .p = s }, &quest_type_String, "")',
             'QString *s = new_string("text"); ' + CAPTURE, after=CAPTURED),
        Case("an Int", 'quest_print_typed("n = ", (QVal){ .i = 7 }, &quest_type_Int, " : Int")', CAPTURE,
             after=CAPTURED),
    ],
    "quest_print_value": [
        Case("an Int", 'quest_print_value("n = ", (QVal){ .i = 7 }, "Int", " : Int")', CAPTURE, after=CAPTURED),
        Case("a String", 'quest_print_value("s = ", (QVal){ .p = s }, "String", "")',
             'QString *s = new_string("text"); ' + CAPTURE, after=CAPTURED),
    ],
    # The first read of a converted element fills the proxy's cache, which
    # the snapshot leaves out; the second reads it
    "quest_proxy_element": [
        Case("a record read first", "v = quest_proxy_element(p, 0)", PAIR_PROXY + " QVal v = Q_OK_VAL;",
             "((QRecordVal *)v.p)->val == ((QRecordVal *)pair->record.p)->val"),
        Case("a record read again", "v = quest_proxy_element(p, 0)",
             PAIR_PROXY + " QVal first = quest_proxy_element(p, 0); QVal v = Q_OK_VAL;", "v.p == first.p"),
        Case("a var Int", "v = quest_proxy_element(p, 1)", PAIR_PROXY + " QVal v = Q_OK_VAL;", "v.i == 5"),
    ],
    "quest_proxy_option_element": [
        Case("case a's record", "v = quest_proxy_option_element(p, 0)", OPT_A_PROXY + " QVal v = Q_OK_VAL;",
             "((QRecordVal *)v.p)->val == ((QRecordVal *)o->x.p)->val"),
    ],
    "quest_proxy_option_payload": [
        Case("case a's payload", "v = quest_proxy_option_payload(p)", OPT_A_PROXY + " void *v = NULL;",
             "v != NULL && quest_unproxy(v) == &o->x"),
    ],
    "quest_proxy_slot": [
        Case("a var Int", "s = quest_proxy_slot(p, 1)", PAIR_PROXY + " void *s = NULL;", "s == &pair->count"),
    ],
    "quest_proxy_store": [
        Case("a var Int", "quest_proxy_store(p, 1, (QVal){ .i = 7 })", PAIR_PROXY, "pair->count.i == 7"),
    ],
    "quest_proxy_tag": [
        Case("case c, numbered anew", "t = quest_proxy_tag(p)", OPT_C_PROXY + " int64_t t = -1;", "t == 2"),
        Case("case a", "t = quest_proxy_tag(p)", OPT_A_PROXY + " int64_t t = -1;", "t == 0"),
    ],
    "quest_raised_capture": [
        Case("an exception's state", "r = quest_raised_capture(&state_arg)",
             'state_arg = (QExceptionState){ &quest_exc_int_error, Q_OK_VAL, "here", NULL, NULL, NULL };'
             " QRaised *r = NULL;", "r->state.exc == &quest_exc_int_error && r->state.loc == state_arg.loc"),
    ],
    "quest_real_pow_at": [
        Case("2 to the 10th", "r = quest_real_pow_at(2.0, 10.0, PROTECTED(16))", "double r = 0;", "r == 1024.0",
             protected=True),
        Case("a negative base", "r = quest_real_pow_at(-2.0, 3.0, PROTECTED(16))", "double r = 0;", "r == -8.0",
             protected=True),
    ],
    "quest_record_box": [
        Case("a record", "bx = quest_record_box((QRecordVal){ PROTECTED(0), PROTECTED(64) })", "QRecordVal *bx = NULL;",
             "bx->val == PROTECTED(0) && bx->dict == PROTECTED(64)", protected=True),
    ],
    "quest_record_dict": [
        Case("a view not yet seen", "d = quest_record_dict(view, &big_desc)",
             'QTypeDescriptor *view = object("a copy of Mid\'s descriptor", sizeof *view); *view = mid_desc;'
             " const void *d = NULL;", "d != NULL && ((const size_t *)d)[0] == offsetof(Big, qf_b)"),
        Case("a view seen before", "d = quest_record_dict(&mid_desc, &big_desc)",
             "const void *first = offset_table(&mid_desc, &big_desc); const void *d = NULL;", "d == first"),
        Case("a layout lacking a field", "d = quest_record_dict(&big_desc, &mid_desc)", "const void *d = &d;",
             "d == NULL"),
    ],
    "quest_record_view": [
        Case("a record at a narrower view", "v = quest_record_view(rec, &mid_desc)",
             "QRecordVal rec = big_record(), v = rec;", "v.val == rec.val && v.dict != rec.dict"),
    ],
    "quest_register_abstract_type": [
        Case("a new name", 'quest_register_abstract_type("effects/probe.T", 0, &quest_type_Int)'),
        Case("a name registered before", 'quest_register_abstract_type("effects/probe.U", 0, &quest_type_Int)',
             'quest_register_abstract_type("effects/probe.U", 0, &quest_type_Int);'),
    ],
    "quest_register_frames": [Case("an empty table", "quest_register_frames(empty_frames)")],
    "quest_register_funcs": [Case("a table", "quest_register_funcs(func_entries, 1)")],
    # The map of offset tables grows as it fills: a hundred new keys make
    # it grow at least once
    "quest_register_record_dict": [
        Case("a hundred new views", "for (int i = 0; i < 100; ++i) quest_register_record_dict(&views[i], &big_desc, "
             "mid_of_big)", 'QTypeDescriptor *views = object("copies of Mid\'s descriptor", 100 * sizeof *views);'
             " for (int i = 0; i < 100; ++i) views[i] = mid_desc;",
             "quest_record_dict(&views[99], &big_desc) == mid_of_big"),
        Case("a view registered before", "quest_register_record_dict(&mid_desc, &big_desc, mid_of_big)",
             "offset_table(&mid_desc, &big_desc);"),
    ],
    "quest_register_roots": [Case("a table", "quest_register_roots(extra_roots)")],
    "quest_string_concat": [
        Case("two strings", "s = quest_string_concat(a, b)",
             'QString *a = new_string("ab"), *b = new_string("cd"), *s = NULL;',
             's->length == 4 && memcmp(s->data, "abcd", 5) == 0'),
        Case("a null and a string", "s = quest_string_concat(NULL, b)", 'QString *b = new_string("cd"), *s = NULL;',
             "s != b && s->length == 2"),
    ],
    "quest_string_concat_n": [
        Case("three strings", "s = quest_string_concat_n(3, a, b, c, NULL, NULL, NULL, NULL)",
             'QString *a = new_string("ab"), *b = new_string("cd"), *c = new_string("e"), *s = NULL;',
             's->length == 5 && memcmp(s->data, "abcde", 6) == 0'),
    ],
    "quest_string_new": [
        Case("the program's bytes", "s = quest_string_new(string_bytes, 5)", "QString *s = NULL;",
             's->length == 5 && memcmp(s->data, "bytes", 6) == 0'),
        Case("a C string", "s = quest_string_new(string_bytes, -1)", "QString *s = NULL;", "s->length == 5"),
    ],
    "quest_val_is": [
        Case("options of a case without components", "r = quest_val_is(&opt_from_desc, (QVal){ .p = c1 }, "
             "(QVal){ .p = c2 })", "Opt *c1 = new_opt_c(), *c2 = new_opt_c(); bool r = false;", "r"),
        Case("two boxes of a record", "r = quest_val_is(&big_desc, (QVal){ .p = b1 }, (QVal){ .p = b2 })",
             "QRecordVal rec = big_record(); QRecordVal *b1 = box(rec), *b2 = box(rec); bool r = false;", "r"),
        Case("two boxes of a variant", "r = quest_val_is(&rs_desc, (QVal){ .p = v1 }, (QVal){ .p = v2 })",
             "QVariantVal *v1 = variant_box(0, (QVal){ .r = 0.0 }), *v2 = variant_box(0, (QVal){ .r = -0.0 });"
             " bool r = false;", "r"),
        Case("a proxy and its original", "r = quest_val_is(&pair_mid_desc, (QVal){ .p = p }, (QVal){ .p = pair })",
             PAIR_PROXY + " bool r = false;", "r"),
        Case("Reals", "r = quest_val_is(&quest_type_Real, (QVal){ .r = 0.0 }, (QVal){ .r = -0.0 })",
             "bool r = false;", "r"),
    ],
    "quest_variant_box": [
        Case("a variant", "bx = quest_variant_box((QVariantVal){ 1, { .p = PROTECTED(24) } })",
             "QVariantVal *bx = NULL;", "bx->tag == 1 && bx->payload.p == PROTECTED(24)", protected=True),
    ],
    "quest_variant_is": [
        Case("Reals of a case", "r = quest_variant_is(&rs_desc, (QVariantVal){ 0, { .r = 0.0 } }, "
             "(QVariantVal){ 0, { .r = -0.0 } })", "bool r = false;", "r"),
        Case("Strings of a case", "r = quest_variant_is(&rs_desc, (QVariantVal){ 1, { .p = a } }, "
             "(QVariantVal){ 1, { .p = b } })", 'QString *a = new_string("s"), *b = new_string("s"); bool r = true;',
             "!r"),
    ],
    "quest_view_map": [
        Case("a record at a narrower record", "m = quest_view_map(&big_desc, &mid_desc)", "const QViewMap *m = NULL;",
             "m->index[0] == 1 && m->index[1] == 2"),
        Case("a pair", "m = quest_view_map(&pair_big_desc, &pair_mid_desc)", "const QViewMap *m = NULL;",
             "m->from[0] == &big_desc && m->from[1] == NULL"),
        Case("an option", "m = quest_view_map(&opt_from_desc, &opt_to_desc)", "const QViewMap *m = NULL;",
             "m->index[0] == 0 && m->index[1] == 2"),
        Case("a variant", "m = quest_view_map(&rs_desc, &rs_desc)", "const QViewMap *m = NULL;", "m->index[1] == 1"),
        Case("a map made before", "m = quest_view_map(&big_desc, &mid_desc)",
             "const QViewMap *first = view_map(&big_desc, &mid_desc), *m = NULL;", "m == first"),
    ],
    "quest_view_option_component": [
        Case("case a's record", "v = quest_view_option_component(o, m, 0, 0)",
             "Opt *o = new_opt_a(); const QViewMap *m = view_map(&opt_from_desc, &opt_to_desc); QVal v = Q_OK_VAL;",
             "((QRecordVal *)v.p)->val == ((QRecordVal *)o->x.p)->val"),
    ],
    "quest_view_option_payload": [
        Case("case a's payload", "v = quest_view_option_payload(o, m)",
             "Opt *o = new_opt_a(); const QViewMap *m = view_map(&opt_from_desc, &opt_to_desc); void *v = NULL;",
             "v != NULL && quest_unproxy(v) == &o->x"),
    ],
    "quest_view_option_tag": [
        Case("case c", "t = quest_view_option_tag(o, m)",
             "Opt *o = new_opt_c(); const QViewMap *m = view_map(&opt_from_desc, &opt_to_desc); int64_t t = -1;",
             "t == 2"),
        Case("a proxy of case c", "t = quest_view_option_tag(p, m)",
             OPT_C_PROXY + " const QViewMap *m = view_map(&opt_to_desc, &opt_to_desc); int64_t t = -1;", "t == 2"),
    ],
    "quest_view_part": [
        Case("a record converted", "v = quest_view_part(m, 0, (QVal){ .p = bx })",
             "const QViewMap *m = view_map(&pair_big_desc, &pair_mid_desc); QRecordVal *bx = big_box();"
             " QVal v = Q_OK_VAL;", "v.p != bx && ((QRecordVal *)v.p)->val == bx->val"),
        Case("an Int as it is", "v = quest_view_part(m, 1, (QVal){ .i = 9 })",
             "const QViewMap *m = view_map(&pair_big_desc, &pair_mid_desc); QVal v = Q_OK_VAL;", "v.i == 9"),
    ],
    "quest_view_record_field": [
        Case("field c", "v = quest_view_record_field(rec, m, 1)",
             "QRecordVal rec = big_record(); const QViewMap *m = view_map(&big_desc, &mid_desc); QVal v = Q_OK_VAL;",
             "v.i == 3"),
    ],
    "quest_view_record_slot": [
        Case("field b", "s = quest_view_record_slot(rec, m, 0)",
             "QRecordVal rec = big_record(); const QViewMap *m = view_map(&big_desc, &mid_desc); void *s = NULL;",
             "s == &((Big *)rec.val)->qf_b"),
    ],
    "quest_view_tuple_element": [
        Case("a record", "v = quest_view_tuple_element(pair, m, 0)",
             "Pair *pair = new_pair(); const QViewMap *m = view_map(&pair_big_desc, &pair_mid_desc);"
             " QVal v = Q_OK_VAL;", "((QRecordVal *)v.p)->val == ((QRecordVal *)pair->record.p)->val"),
        Case("a record through a proxy", "v = quest_view_tuple_element(p, m, 0)",
             PAIR_PROXY + " const QViewMap *m = view_map(&pair_mid_desc, &pair_mid_desc); QVal v = Q_OK_VAL;",
             "((QRecordVal *)v.p)->val == ((QRecordVal *)pair->record.p)->val"),
    ],
    "quest_view_tuple_slot": [
        Case("a var Int", "s = quest_view_tuple_slot(pair, m, 1)",
             "Pair *pair = new_pair(); const QViewMap *m = view_map(&pair_big_desc, &pair_mid_desc); void *s = NULL;",
             "s == &pair->count"),
        Case("a var Int through a proxy", "s = quest_view_tuple_slot(p, m, 1)",
             PAIR_PROXY + " const QViewMap *m = view_map(&pair_mid_desc, &pair_mid_desc); void *s = NULL;",
             "s == &pair->count"),
    ],
}

# The functions whose entries deny something but that no case calls, and why
EXCLUDED: dict[str, str] = {
    "quest_layout_conversion_error": "never returns normally, though its entry says it may: it exits through "
                                     "quest_fatal, or raises to the JIT's fatal handler, so no state after a "
                                     "return exists to check",
}

# The memoryNone functions whose cases pass no pointer to protect, and why
NO_READ_CHECK: dict[str, str] = {
    "quest_alloc": "its arguments are a size and a layout, static, immutable metadata it must read",
    "quest_gc_alloc_slow": "its arguments are a size and a layout, static, immutable metadata it must read",
}

# The harness's own probes, each doing one thing an entry may deny, under all
# the checks, and the problem it must report
PROBES: list[tuple[Case, str]] = [
    (Case("a write", "probe_write(slot)", 'QVal *slot = object("a probe\'s object", sizeof *slot);'), "wrote"),
    (Case("a write to a global", "program_globals[3] += 1"), "wrote"),
    (Case("a read", "probe_value = *(volatile const int64_t *)PROTECTED(32)"), "touched"),
    (Case("a raise", "quest_raise_int_error_at(NULL)"), "raised"),
    (Case("an allocation", "probe_pointer = quest_alloc(16, &quest_layout_record_box)"), "allocated"),
    (Case("an expectation", "probe_value = 1", expect="probe_value == 2"), "expect"),
]

# What the harness finds that the table does not say, by function and case:
# the problem reported and what the function does
KNOWN: dict[tuple[str, str], tuple[str, str]] = {
    ("quest_array_new", "a count no memory holds"): (
        "raised", "its entry says it cannot raise, but a count past (SIZE_MAX - sizeof(QArray) - 32) / 8 raises "
                  "arrayOp.error (quest_runtime.c), which compiled code's check of the count (only that it is not "
                  "negative) lets through"),
    ("quest_builtins_init", "with main's arguments"): (
        "allocated", "its entry says it does not allocate, but quest_system_init (quest_os.c) makes a string of "
                     "each of the program's arguments and their array, with quest_string_new and quest_array_new"),
    ("quest_register_abstract_type", "a new name"): (
        "allocated", "its entry says it does not allocate, but a name not yet registered allocates its entry with "
                     "quest_alloc (quest_types.c), which may collect"),
    ("quest_register_record_dict", "a hundred new views"): (
        "allocated", "its entry says it does not allocate, but a key that fills the map grows it with "
                     "quest_alloc_sized (quest_record_dicts_insert, quest_views.c), which may collect"),
}

PRELUDE = r"""
/* sigsetjmp, siginfo_t, and mmap, which -std=c99 hides on Linux (glibc) */
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "quest_runtime.h"
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

/* What a call is checked for, besides a raise, by what its entry denies */
#define CHECK_WRITES     1
#define CHECK_READS      2
#define CHECK_ALLOCATION 4

/* The case running, and whether it has reported a problem. Each case
 * prints "begin", then "wrong" for each problem or "ok", so that a crash is
 * the case begun with neither. */
static const char *case_fn, *case_label;
static bool case_problems, case_completed;

static void begin_case(const char *fn, const char *label) {
    case_fn = fn;
    case_label = label;
    case_problems = false;
    case_completed = false;
    printf("begin %s / %s\n", fn, label);
    fflush(stdout);
}

static void wrong(const char *kind, const char *format, ...) {
    va_list ap;
    printf("case %s / %s: wrong: %s: ", case_fn, case_label, kind);
    va_start(ap, format);
    vprintf(format, ap);
    va_end(ap);
    printf("\n");
    fflush(stdout);
    case_problems = true;
}

static void end_case(void) {
    if (!case_problems) printf("case %s / %s: ok\n", case_fn, case_label);
    fflush(stdout);
}

#define REQUIRE(cond, what) do { if (!(cond)) { wrong("setup", "%s", what); return; } } while (0)

/* The memory the snapshot covers, each region named for the report */
typedef struct Region {
    const char          *name;
    const unsigned char *at;
    size_t               bytes;
    size_t               saved_at;
} Region;

#define MAX_REGIONS 4096
static Region         regions[MAX_REGIONS];
static size_t         n_regions, saved_bytes, saved_cap;
static unsigned char *saved;

static void watch(const char *name, const void *at, size_t bytes) {
    for (size_t i = 0; i < n_regions; ++i) {
        if (regions[i].at == at && regions[i].bytes == bytes) return;
    }
    if (n_regions == MAX_REGIONS) {
        fprintf(stderr, "the harness watches too many regions\n");
        exit(2);
    }
    if (saved_bytes + bytes > saved_cap) {
        saved_cap = 2 * (saved_bytes + bytes);
        saved = (unsigned char *)realloc(saved, saved_cap);
        if (saved == NULL) exit(2);
    }
    regions[n_regions++] = (Region){ name, (const unsigned char *)at, bytes, saved_bytes };
    saved_bytes += bytes;
}

/* A sized allocation's bytes, which it records before its header */
static void watch_sized(const char *name, const void *at) {
    watch(name, at, quest_sized_bytes(at));
}

static void snapshot(void) {
    for (size_t i = 0; i < n_regions; ++i) memcpy(saved + regions[i].saved_at, regions[i].at, regions[i].bytes);
}

static void compare(void) {
    for (size_t i = 0; i < n_regions; ++i) {
        const Region *r = &regions[i];
        const unsigned char *was = saved + r->saved_at;
        if (memcmp(was, r->at, r->bytes) == 0) continue;
        size_t k = 0;
        while (was[k] == r->at[k]) ++k;
        wrong("wrote", "%s, byte %zu of %zu, from %02x to %02x", r->name, k, r->bytes, was[k], r->at[k]);
    }
}

/* The objects the test made, kept alive by a root table, since the cases'
 * calls may collect */
#define MAX_KEPT 4096
static void            *kept[MAX_KEPT];
static size_t           n_kept;
static const QRootEntry kept_roots[] = { { (void *)kept, MAX_KEPT }, { NULL, 0 } };

static void keep(const void *p) {
    if (n_kept == MAX_KEPT) {
        fprintf(stderr, "the harness keeps too many objects\n");
        exit(2);
    }
    kept[n_kept++] = (void *)p;
}

/* A zeroed object the test makes, of words of unknown kind, kept and
 * watched */
static void *object(const char *name, size_t bytes) {
    void *p = quest_alloc_sized(bytes, &quest_layout_words);
    keep(p);
    watch(name, p, bytes);
    return p;
}

/* The test's own globals, which no runtime function is given */
static uint64_t program_globals[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
static QExceptionState state_arg;
static char exception_name[] = "effects.probe";
static char string_bytes[] = "bytes";
static volatile int64_t probe_value;
static void *volatile probe_pointer;

/* What compiled code loads of the runtime's globals, and the test's */
static void watch_globals(void) {
    watch("quest_current_exception", &quest_current_exception, sizeof quest_current_exception);
    watch("quest_current_exception_handler", &quest_current_exception_handler, sizeof(void *));
    watch("quest_gc_heap_lo", &quest_gc_heap_lo, sizeof quest_gc_heap_lo);
    watch("quest_gc_heap_hi", &quest_gc_heap_hi, sizeof quest_gc_heap_hi);
    watch("quest_gc_lines", &quest_gc_lines, sizeof quest_gc_lines);
    watch("quest_gc_cards", &quest_gc_cards, sizeof quest_gc_cards);
    watch("quest_gc_start_bits", &quest_gc_start_bits, sizeof quest_gc_start_bits);
    watch("quest_gc_start_base", &quest_gc_start_base, sizeof quest_gc_start_base);
    watch("a program global", program_globals, sizeof program_globals);
    watch("an exception state argument", &state_arg, sizeof state_arg);
    watch("an exception's name", exception_name, sizeof exception_name);
    watch("a string's bytes", string_bytes, sizeof string_bytes);
    watch("the test's roots", kept, sizeof kept);
}

/* A page no call may touch: a memoryNone function's pointer arguments point
 * into it while it runs, so that reading or writing through one faults */
static char  *protected_page;
static size_t page_size;
#define PROTECTED(offset) ((void *)(protected_page + (offset)))

static sigjmp_buf               fault_env;
static volatile sig_atomic_t    fault_armed;
static struct sigaction         saved_segv, saved_bus;

static void restore_fault_handlers(void) {
    sigaction(SIGSEGV, &saved_segv, NULL);
    sigaction(SIGBUS, &saved_bus, NULL);
}

static void on_fault(int sig, siginfo_t *info, void *context) {
    (void)sig;
    (void)context;
    const char *a = (const char *)info->si_addr;
    if (fault_armed && a >= protected_page && a < protected_page + page_size) {
        fault_armed = 0;
        siglongjmp(fault_env, 1);
    }
    /* Any other fault is a crash: returning faults again, under the
     * runtime's own handler */
    restore_fault_handlers();
}

static void arm(int flags) {
    if (!(flags & CHECK_READS)) return;
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, &saved_segv);
    sigaction(SIGBUS, &sa, &saved_bus);
    mprotect(protected_page, page_size, PROT_NONE);
    fault_armed = 1;
}

static void disarm(int flags) {
    if (!(flags & CHECK_READS)) return;
    fault_armed = 0;
    mprotect(protected_page, page_size, PROT_READ | PROT_WRITE);
    restore_fault_handlers();
}

/* Every allocation in the collected heap moves a cursor or a limit (a new
 * hole, a collection) */
static uintptr_t cursor_before[2], limit_before[2];

static void before_call(int flags) {
    if (flags & CHECK_WRITES) snapshot();
    for (int k = 0; k < 2; ++k) {
        cursor_before[k] = quest_gc_cursor[k];
        limit_before[k] = quest_gc_limit[k];
    }
}

static void after_call(int flags) {
    if (flags & CHECK_ALLOCATION) {
        for (int k = 0; k < 2; ++k) {
            if (quest_gc_cursor[k] != cursor_before[k] || quest_gc_limit[k] != limit_before[k]) {
                wrong("allocated", "space %d's cursor moved %td bytes", k,
                      (ptrdiff_t)(quest_gc_cursor[k] - cursor_before[k]));
            }
        }
    }
    if (flags & CHECK_WRITES) compare();
}

/* Runs a call inside a handler of every exception, as compiled code's try
 * runs one, between the snapshots; the call is the variadic arguments, so
 * that its commas need no parentheses */
#define RUN(flags, ...) do { \
        QExceptionHandler run_handler; \
        run_handler.prev = quest_current_exception_handler; \
        run_handler.catches = NULL; \
        run_handler.n_catches = Q_CATCH_ALL; \
        run_handler.resume = NULL; \
        quest_current_exception_handler = &run_handler; \
        if (Q_SETJMP(run_handler.env_jmp) == 0) { \
            before_call(flags); \
            if (sigsetjmp(fault_env, 1) == 0) { \
                arm(flags); \
                __VA_ARGS__; \
                disarm(flags); \
                after_call(flags); \
                case_completed = true; \
            } else { \
                disarm(flags); \
                wrong("touched", "memory a pointer argument points to"); \
            } \
        } else { \
            disarm(flags); \
            wrong("raised", "%s", quest_current_exception.exc != NULL && quest_current_exception.exc->name != NULL \
                  ? quest_current_exception.exc->name : "an exception"); \
        } \
        quest_current_exception_handler = run_handler.prev; \
    } while (0)

static void probe_write(QVal *slot) { slot->i += 1; }

/* Records: Big = { a b c }, Mid = { b c }, of Ints; Big <: Mid */
typedef struct { QRecordHeader header; QInt qf_a; QInt qf_b; QInt qf_c; } Big;
typedef struct { QRecordHeader header; QInt qf_b; QInt qf_c; } Mid;

#define FIELD(rec, fld) { .name = #fld, .type = &quest_type_Int, .offset = offsetof(rec, qf_##fld), .is_var = false }
static const struct { size_t field_count; const QRecordFieldDescriptor fields[3]; } big_meta = {
    3, { FIELD(Big, a), FIELD(Big, b), FIELD(Big, c) } };
static const struct { size_t field_count; const QRecordFieldDescriptor fields[2]; } mid_meta = {
    2, { FIELD(Mid, b), FIELD(Mid, c) } };
static const QTypeDescriptor big_desc = { QTYPE_KIND_RECORD, "Record a: Int b: Int c: Int end", sizeof(Big),
                                          sizeof(void *), quest_is_subtype, &big_meta };
static const QTypeDescriptor mid_desc = { QTYPE_KIND_RECORD, "Record b: Int c: Int end", sizeof(Mid),
                                          sizeof(void *), quest_is_subtype, &mid_meta };
/* Mid's offset table for a Big payload, with no stored types */
static const size_t mid_of_big[3] = { offsetof(Big, qf_b), offsetof(Big, qf_c), 0 };

/* Pairs: Tuple :Big var :Int end <: Tuple :Mid var :Int end, which proxies
 * the first's values (a record component changes view) */
typedef struct { QVal record; QVal count; } Pair;
typedef struct { size_t component_count; const void *components; size_t element_count;
                 const QTupleElementDescriptor elements[2]; } PairMeta;
static const PairMeta pair_big_meta = { 0, NULL, 2, {
    { NULL, &big_desc, offsetof(Pair, record), false }, { NULL, &quest_type_Int, offsetof(Pair, count), true } } };
static const PairMeta pair_mid_meta = { 0, NULL, 2, {
    { NULL, &mid_desc, offsetof(Pair, record), false }, { NULL, &quest_type_Int, offsetof(Pair, count), true } } };
static const QTypeDescriptor pair_big_desc = { QTYPE_KIND_TUPLE, "Tuple :Big var :Int end", sizeof(Pair),
                                               sizeof(void *), quest_is_subtype, &pair_big_meta };
static const QTypeDescriptor pair_mid_desc = { QTYPE_KIND_TUPLE, "Tuple :Mid var :Int end", sizeof(Pair),
                                               sizeof(void *), quest_is_subtype, &pair_mid_meta };

/* Options: Option a(x: Big) c end <: Option a(x: Mid) b c end, which numbers
 * case c anew; an option is its tag, then its case's components */
typedef struct { int64_t tag; QVal x; } Opt;
typedef struct { size_t component_count; const void *components; size_t element_count;
                 const QTupleElementDescriptor elements[1]; } OneMeta;
static const OneMeta x_big_meta = { 0, NULL, 1, { { "x", &big_desc, 0, false } } };
static const OneMeta x_mid_meta = { 0, NULL, 1, { { "x", &mid_desc, 0, false } } };
static const QTypeDescriptor x_big_desc = { QTYPE_KIND_TUPLE, "Tuple x: Big end", sizeof(QVal), sizeof(void *),
                                            quest_is_subtype, &x_big_meta };
static const QTypeDescriptor x_mid_desc = { QTYPE_KIND_TUPLE, "Tuple x: Mid end", sizeof(QVal), sizeof(void *),
                                            quest_is_subtype, &x_mid_meta };
static const struct { size_t case_count; const QVariantCaseDescriptor cases[2]; } opt_from_meta = { 2, {
    { "a", &x_big_desc, 0, false }, { "c", NULL, 1, false } } };
static const struct { size_t case_count; const QVariantCaseDescriptor cases[3]; } opt_to_meta = { 3, {
    { "a", &x_mid_desc, 0, false }, { "b", NULL, 1, false }, { "c", NULL, 2, false } } };
static const QTypeDescriptor opt_from_desc = { QTYPE_KIND_OPTION, "Option a(x: Big) c end", sizeof(Opt),
                                               sizeof(void *), quest_is_subtype, &opt_from_meta };
static const QTypeDescriptor opt_to_desc = { QTYPE_KIND_OPTION, "Option a(x: Mid) b c end", sizeof(Opt),
                                             sizeof(void *), quest_is_subtype, &opt_to_meta };

/* A variant: Variant r: Real s: String end */
static const struct { size_t case_count; const QVariantCaseDescriptor cases[2]; } rs_meta = { 2, {
    { "r", &quest_type_Real, 0, false }, { "s", &quest_type_String, 1, false } } };
static const QTypeDescriptor rs_desc = { QTYPE_KIND_VARIANT, "Variant r: Real s: String end", sizeof(QVariantVal),
                                         sizeof(void *), quest_is_subtype, &rs_meta };

/* A template, Tuple :A :Int end inside generic code of A, its arguments
 * (String), and the type its instance describes */
typedef struct { QVal a; QVal n; } AInt;
static const QHoleDescriptor hole_meta = { 0, NULL };
static const QTypeDescriptor hole_desc = { QTYPE_KIND_HOLE, "A", sizeof(QVal), sizeof(void *), quest_is_subtype,
                                           &hole_meta };
static const PairMeta a_int_meta = { 0, NULL, 2, {
    { NULL, &hole_desc, offsetof(AInt, a), false }, { NULL, &quest_type_Int, offsetof(AInt, n), false } } };
static const QTypeDescriptor a_int_template = { QTYPE_KIND_TUPLE, "Tuple :A :Int end", sizeof(AInt),
                                                sizeof(void *), quest_is_subtype, &a_int_meta };
static const PairMeta string_int_meta = { 0, NULL, 2, {
    { NULL, &quest_type_String, offsetof(AInt, a), false }, { NULL, &quest_type_Int, offsetof(AInt, n), false } } };
static const QTypeDescriptor a_string_int_desc = { QTYPE_KIND_TUPLE, "Tuple :String :Int end", sizeof(AInt),
                                                   sizeof(void *), quest_is_subtype, &string_int_meta };
static const QTypeDescriptor *template_args[1] = { &quest_type_String };

/* Tables the registrations take: an empty frame table (a unit compiled
 * through C registers one), a function table, and a root table */
static const uint32_t   empty_frames[2] = { 0, 0 };
static const QFuncEntry func_entries[1] = { { program_globals, "effects.probe" } };
static QVal             extra_slot;
static const QRootEntry extra_roots[] = { { &extra_slot, 1 }, { NULL, 0 } };

/* The runtime's objects a case is given, watched: an offset table (and its
 * stored types), a proxy (but its cache, which only the runtime reads), a
 * view map, a string, and a function type's descriptor */
static const void *offset_table(const QTypeDescriptor *view, const QTypeDescriptor *layout) {
    const void *d = quest_record_dict(view, layout);
    if (d == NULL) return d;
    watch_sized("an offset table", d);
    size_t n = ((const QRecordTypeDescriptor *)view->extra)->field_count;
    QRecordStoredTypes stored = *(const QRecordStoredTypes *)((const size_t *)d + (n > 0 ? n : 1));
    if (stored != NULL) watch_sized("an offset table's stored types", stored);
    return d;
}

static void *proxy(const void *v, const QTypeDescriptor *from, const QTypeDescriptor *to) {
    void *p = quest_convert((QVal){ .p = (void *)v }, from, to).p;
    if (!quest_is_proxy(p)) return p;
    const QProxy *q = quest_proxy_of(p);
    keep(q);
    watch("a proxy's original, types, and tags", q, offsetof(QProxy, cache));
    if (q->tags != NULL) watch_sized("a proxy's tags", q->tags);
    return p;
}

static const QViewMap *view_map(const QTypeDescriptor *actual, const QTypeDescriptor *bound) {
    const QViewMap *m = quest_view_map(actual, bound);
    watch("a view map", m, sizeof *m);
    if (m->index != NULL) watch_sized("a view map's index", m->index);
    if (m->from != NULL) watch_sized("a view map's from types", m->from);
    if (m->to != NULL) watch_sized("a view map's to types", m->to);
    if (m->component_start != NULL) watch_sized("a view map's component starts", m->component_start);
    return m;
}

static QString *new_string(const char *text) {
    QString *s = quest_string_new(text, (int64_t)strlen(text));
    keep(s);
    watch("a string", s, sizeof *s);
    watch("a string's bytes", s->data, strlen(text) + 1);
    return s;
}

static const QTypeDescriptor *fun_desc(const QTypeDescriptor *param, const QTypeDescriptor *result) {
    QFunParamDescriptor params[1] = { { .type = param, .is_var = false, .is_out = false } };
    const QTypeDescriptor *d = quest_make_fun_descriptor("Fun(x: P): R", 1, params, result);
    keep(d);
    watch("a function type's descriptor", d, sizeof *d);
    return d;
}

/* The test's values: a Big record (1 2 3), its box, a pair of a boxed Big
 * and 5, options of cases a (a boxed Big) and c, and a variant's box */
static Big *new_big(void) {
    Big *b = (Big *)object("a Big record's payload", sizeof(Big));
    b->header.descriptor = &big_desc;
    b->qf_a = 1;
    b->qf_b = 2;
    b->qf_c = 3;
    return b;
}

static QRecordVal big_record(void) {
    const void *d = offset_table(&big_desc, &big_desc);
    return (QRecordVal){ .val = new_big(), .dict = d };
}

static QRecordVal *box(QRecordVal rec) {
    QRecordVal *bx = quest_record_box(rec);
    keep(bx);
    watch("a record's box", bx, sizeof *bx);
    return bx;
}

static QRecordVal *big_box(void) { return box(big_record()); }

static QVariantVal *variant_box(int64_t tag, QVal payload) {
    QVariantVal *bx = quest_variant_box((QVariantVal){ tag, payload });
    keep(bx);
    watch("a variant's box", bx, sizeof *bx);
    return bx;
}

static Pair *new_pair(void) {
    QRecordVal *bx = big_box();
    Pair *p = (Pair *)object("a pair", sizeof(Pair));
    p->record.p = bx;
    p->count.i = 5;
    return p;
}

static Opt *new_opt_a(void) {
    QRecordVal *bx = big_box();
    Opt *o = (Opt *)object("an option of case a", sizeof(Opt));
    o->tag = 0;
    o->x.p = bx;
    return o;
}

static Opt *new_opt_c(void) {
    Opt *o = (Opt *)object("an option of case c", sizeof(Opt));
    o->tag = 1;
    return o;
}
"""


def c_string(text: str) -> str:
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def flags_of(effects: Effects, case: Case) -> str:
    """The checks a call of a function with these effects gets"""
    flags = []
    if effects.memory != "memoryWrites":
        flags.append("CHECK_WRITES")
    if effects.memory == "memoryNone" and case.protected:
        flags.append("CHECK_READS")
    if not effects.allocates and not case.no_alloc_check:
        flags.append("CHECK_ALLOCATION")
    return " | ".join(flags) or "0"


def case_body(name: str, case: Case, flags: str) -> str:
    """The statements of a case, from its "begin" to its result"""
    expect = f"if (case_completed && !({case.expect})) wrong(\"expect\", \"%s\", {c_string(case.expect)});" \
        if case.expect else ""
    lines = [f"begin_case({c_string(name)}, {c_string(case.label)});", case.setup, f"RUN({flags}, {case.call});",
             expect, case.after, "end_case();"]
    return "\n".join("    " + line for line in lines if line)


def generate(table: dict[str, Effects]) -> str:
    """The harness: the prelude, a function per case, and main, which runs
    the initializations, then the probes, then the cases"""
    functions, calls = [], []
    all_checks = "CHECK_WRITES | CHECK_READS | CHECK_ALLOCATION"
    for i, (probe, _) in enumerate(PROBES):
        functions.append(f"static void probe_{i}(void) {{\n{case_body('harness probe', probe, all_checks)}\n}}\n")
        calls.append(f"    probe_{i}();")
    index = 0
    for name, cases in CASES.items():
        if name in INIT:
            continue
        for case in cases:
            functions.append(f"static void case_{index}(void) {{\n{case_body(name, case, flags_of(table[name], case))}"
                             "\n}\n")
            calls.append(f"    case_{index}();")
            index += 1
    init = []
    for name in INIT:
        for case in CASES[name]:
            init.append("    {\n" + case_body(name, case, flags_of(table[name], case)) + "\n    }")
    main = "\n".join([
        "int main(int argc, char **argv) {",
        "    page_size = (size_t)sysconf(_SC_PAGESIZE);",
        "    protected_page = (char *)mmap(NULL, page_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);",
        "    if (protected_page == (char *)MAP_FAILED) return 2;",
        "    memset(protected_page, 0x5a, page_size);",
        *init,
        "    quest_register_roots(kept_roots);",
        "    watch_globals();",
        *calls,
        "    printf(\"done\\n\");",
        "    return 0;",
        "}",
    ])
    return PRELUDE + "\n" + "\n".join(functions) + "\n" + main + "\n"


LINE = re.compile(r"^case (.+?) / (.+?): (?:(ok)|wrong: (\w+): (.*))$")


class TestRuntimeEffects(unittest.TestCase):
    def setUp(self) -> None:
        self.table = parse_table()

    def test_the_table_is_read_whole(self) -> None:
        text = without_comments(TABLE.read_text(encoding="utf-8"))
        self.assertEqual(len(self.table), len(re.findall(r'\bfn\(\s*"', text)))
        self.assertGreater(len(self.table), 60)
        self.assertEqual(self.table["quest_alloc"], Effects("memoryNone", False, True, False))
        self.assertEqual(self.table["quest_raise_at"], Effects("memoryWrites", True, False, True))
        # An entry of unknownEffects, which the table defines once
        self.assertEqual(self.table["quest_string_alloc"], Effects("memoryWrites", True, True, False))

    def test_every_entry_that_denies_something_is_called(self) -> None:
        denying = {name for name, effects in self.table.items() if denies_something(effects)}
        self.assertEqual(sorted(denying - set(CASES) - set(EXCLUDED)), [],
                         "functions whose entries deny something have no cases here: give each its arguments in "
                         "CASES, or its reason in EXCLUDED")
        self.assertEqual(sorted((set(CASES) | set(EXCLUDED)) - denying), [],
                         "cases or exclusions name functions the table lacks or whose entries deny nothing")
        self.assertEqual(sorted(set(CASES) & set(EXCLUDED)), [])
        for name in INIT:
            self.assertIn(name, CASES)
        for name, cases in CASES.items():
            self.assertTrue(cases, name)
            labels = [case.label for case in cases]
            self.assertEqual(len(labels), len(set(labels)), name)
            for case in cases:
                self.assertNotIn(":", case.label)
                if case.protected:
                    self.assertEqual(self.table[name].memory, "memoryNone", f"{name}: only memoryNone is protected")
            if self.table[name].memory == "memoryNone" and name not in NO_READ_CHECK:
                self.assertTrue(any(case.protected for case in cases),
                                f"{name} denies reads, but no case passes it a protected pointer")
        for (name, label) in KNOWN:
            self.assertIn(label, [case.label for case in CASES.get(name, [])], f"KNOWN names no case: {name}")

    def test_the_effects_hold(self) -> None:
        source = generate(self.table)
        # The collector's checking modes would collect on their own schedule
        # and send every allocation through the slow path
        environment = {key: value for key, value in os.environ.items() if not key.startswith("QUEST_GC_")}
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / "effects"
            compile_c_source(source, output_path=binary)
            proc = run_binary(binary, env=environment, timeout=60.0)
        results: dict[tuple[str, str], list[tuple[str, str]]] = {}
        begun = []
        for line in proc.stdout.splitlines():
            if line.startswith("begin "):
                begun.append(line[len("begin "):])
                continue
            match = LINE.match(line)
            if match is None:
                continue
            problems = results.setdefault((match.group(1), match.group(2)), [])
            if match.group(3) is None:
                problems.append((match.group(4), match.group(5)))
        self.assertTrue(proc.returncode == 0 and proc.stdout.rstrip().endswith("done"),
                        f"the harness stopped (status {proc.returncode}) in {begun[-1] if begun else 'its start'}"
                        f":\n{proc.stderr}")

        failures = []
        for probe, kind in PROBES:
            found = [k for k, _ in results.get(("harness probe", probe.label), [])]
            if kind not in found:
                failures.append(f"the harness's probe of {probe.label} reported {found or 'nothing'}, not {kind}")
        for name, cases in CASES.items():
            effects = self.table[name]
            for case in cases:
                key = (name, case.label)
                if key not in results:
                    failures.append(f"{name} / {case.label}: no result")
                    continue
                problems = results[key]
                if key in KNOWN:
                    kind, _ = KNOWN[key]
                    if {k for k, _ in problems} != {kind}:
                        failures.append(f"{name} / {case.label}: KNOWN says {kind}, but the harness found "
                                        f"{problems or 'nothing'}: update KNOWN")
                    continue
                for kind, detail in problems:
                    if kind == "raised" and effects.raises:
                        detail += " (its entry allows a raise: the case's arguments are not valid)"
                    failures.append(f"{name} / {case.label} ({effects}): {kind}: {detail}")
        self.assertEqual(failures, [])


if __name__ == "__main__":
    unittest.main()
