# Array views plan

An array whose elements mention a module's abstract type can't cross the
module boundary in any compiled backend, in either compiler. For example,
`Array(Tuple a: Int b: Int end)` inside the module and `Array(Tuple a: m.T b:
m.T end)` outside it fail with "converting a value of type Array(...) (QArray
*) to Array(... m.T ...) (QArray *)". The tests are on
`keep/abstract-element-arrays`:

| | tuple | record | variant | option |
|---|---|---|---|---|
| every compiled backend, both compilers | fails | fails | passes | fails |
| the bootstrap's interpreter | passes | passes | passes | passes |

## 1. Why

`viewPlan` (questlang/ir/represent.mod.quest; `view_plan` in the bootstrap's
ir/represent.py) lets an array pass between two types only if its elements
need no conversion, or only a box or an unbox. The reason is sound: an array
is shared and written through on both sides, so its elements can't be
converted, only reinterpreted.

The test is too narrow, though. It asks whether the element's plan is
nothing, a box or an unbox. That works for `Array(Int)` and `Array(m.T)`, but
not for aggregate elements:

- **A tuple** whose components change only by a box gets a `cast`, which the
  array test refuses.
- **An option**'s payload is a tuple, so it is a `cast` too.
- **A record** gets `planRecordView` (a proxy) whenever the two record types
  differ at all, even when only a field's view changes by a box.
- **A variant** passes, because the variant branch already treats a payload
  that changes only by a box as no conversion.

## 2. The representation facts the fix rests on

- **Every slot is one 8-byte word**: a tuple component, an option payload's
  component, a record field, an array element. A `QVal` holds an `Int`,
  `Real`, `Bool`, `Char` or pointer in its bits, and a record or variant is
  boxed in a slot either way. So a box or unbox changes no slot
  (c-representation.md §2, §5.2).
- **A record** is a block with its fields sorted by name, plus an offset
  table for the type it's viewed at. Two record types with the same fields
  have the same offsets, so a record made at one serves as the other if each
  field's word is the same.
- **Arrays hold one word per element** in every backend. There is no inline
  storage; `flat_stride_arrays` is about the stride. In WebAssembly every array
  holds `eqref` elements, and every tuple and option is one struct type with a
  slot array (wasm.md §2.3, §2.4). So an array whose elements' words agree is
  the same array in WebAssembly too.

## 3. The fix

Add a predicate `sameSlots(source target)`: a value of one type is laid out,
word for word, as a value of the other. A shared, mutable container of one
can then serve as the other. It recurses on resolved shapes:

- Equal types with the same views: yes.
- A box or unbox, a scalar or pointer against a `QVal`: yes.
- Tuples of the same arity: each component.
- Records with the same field names and the same `var` flags: each field.
- Variants and options with the same case names at the same indices, each
  with a payload or each without: each payload.
- Arrays: the element.
- Anything else: no. This covers functions, whose closures' C signatures can
  differ (a `QReal`, a record's register pair), and any shape held at a
  bounded type parameter's own view or a module's bound.

In `viewPlan`'s array test, `sameSlots` both ways replaces "no plan, or a box
or unbox", and the array passes unchanged (no plan). Both sides are `QArray *`
in C, the same register in SSA and arm64, and the same `$array` in
WebAssembly, so no backend changes. Code on each side reads elements at its
own static type, and that works because their words agree. The other
branches (tuples, records and options outside arrays) are unchanged.

Both compilers change the same way, per the two-compilers policy.

## 4. Tests

- **The four tests on `keep/abstract-element-arrays`**: tuple, record,
  variant and option elements. In each, the array crosses both ways and is
  written through on both sides.
- **Representations**: `T = Real` (a float register in arm64, but a word in a
  slot) and `T = String` (a pointer the collector must see in both views).
- **Nesting**: `Array(Tuple a: Tuple x: T end b: Int end)`, `Array(Record x: T
  var y: T end)` with writes to the `var` field from both sides, and
  `Array(Array(Tuple a: T end))`.
- **A case `sameSlots` refuses**: an array of functions over `T`, with `T = Int` and with `T = Real`. Expected: a
  compile error at the conversion's statement, in every compiled mode and both compilers, as an error test. The
  interpreters run it.
- **Modes**: every one, including whole program and inlined modules.

## 5. Decisions and open question

**Scope: arrays and aggregates (the owner, 2026-11-28).** `sameSlots` also
replaces the narrower tests in the aggregate branches of `viewPlan`, so that
a value whose words agree converts by a cast or not at all, rather than
through a proxy:

- **Tuples:** a tuple whose components each have the same slots (a nested
  tuple's cast included, not only a box) gets a `cast`, where today a nested
  cast makes it a proxy (`planView`). The C printer's tuple casts and their
  `static_assert`s already cover nested tuples.
- **Records:** two record types with the same fields, each with the same
  slots, need nothing. Every record value is the same C type, `QRecordVal` (a
  payload pointer and an offset table), and the two tables have the same
  offsets. Today they get `planRecordView`.
- **Options and variants:** `optionCasesAgree` and `variantPayloadsChange`
  ask `sameSlots` of each payload.

This changes generated code beyond arrays (fewer proxies and record views),
so the IR goldens of both compilers change. Each change should be a proxy or
view that becomes a cast or nothing; any other change is a bug.

**Functions: refused with a clear compile error; dual entries planned separately (the owner, 2026-11-28).**
Option 1 below is this plan's. Option 3 gets a plan of its own, which would then lift the
refusal. Closures in arrays (or in any mutable data) whose
signatures differ between the two types can't be shared today in C, the SSA
backend or arm64. An indirect call casts the closure's function pointer to
the call site's signature (c-representation.md §6.2). So a closure made with
an `Int` or `Real` parameter, called where that parameter is a `QVal`, gets
it in the wrong register (a `Real` goes in a float register, a `QVal` in a
general one), or the wrong number of words (a record is a register pair).

WebAssembly avoids this (wasm.md §3.1). Each closure has a native entry and
a uniform entry, all `eqref`, and a call site tests the closure's type at run
time and calls the uniform entry when the test fails. Native functions
already have a uniform entry (inlining.md §2), but native call sites never
choose between the two. Three ways to go:

1. **Refuse, with a clear compile error.** Arrays and other shared data of
   functions whose signatures differ get a diagnostic at the conversion, like
   the existing `rejectedConversion`, instead of today's internal error.
2. **Allow the word-class cases.** Where the differing parameters and
   results are only `Int`, `Bool`, `Char` or pointers against a `QVal`, both
   are passed in one general register in C (AAPCS64) and in arm64. Such
   closures could be shared, with the rest refused as in 1. In C this calls a
   function through a pointer of another prototype: the ABI agrees, but the C
   standard doesn't promise it.
3. **Dual-entry closures in the native backends, a plan of its own.** Port
   WebAssembly's design: a closure records its native signature, and an
   indirect call at another signature calls the uniform entry. It fixes
   functions in all mutable data, lifting the rejection in
   `errors/run/rejected_layout`, and could remove many adapters. But it changes
   the closure layout (an ABI bump), every indirect call in C, SSA, arm64 and
   the JIT, in both compilers. It also adds a compare and branch to every
   indirect call, which would need benchmarking.

## 6. Steps

1. **Tests first.** Restore the four tests from `keep/abstract-element-arrays`, add those of §4, and see them fail as
   expected.
2. **`sameSlots`** in questlang's represent, used by the array test. The four tests pass in every mode.
3. **The aggregate branches**: tuples, records, options and variants ask `sameSlots`. Review each changed IR golden in
   questlang: each change should be a proxy or view that became a cast or nothing.
4. **The refusal**: a conversion of mutable data that `sameSlots` refuses raises `rejectedConversion` with a message
   that names the type and says why ("an array is shared, so its elements can't change form; these are functions
   whose signatures differ"), at the statement, replacing the internal `unsupported` error for arrays.
5. **The bootstrap**, mirroring steps 2 to 4 in ir/represent.py, with its own goldens reviewed the same way.
6. **The dual-entry plan**: written as its own document, not started.
7. **Checks**: the arm64 fixed point per step; tools/check and the C fixed point at the end; benchmarks.md gets a
   before-and-after for the MLton suite at --scale 0.25, since fewer proxies may change times.
8. **Docs**: c-representation.md §5 says when shared data passes unchanged; ir.md §8.3's `cast` row names records'
   none; the task-list entry is removed.
