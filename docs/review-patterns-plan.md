# Plan: six of questlang-review.md §5's patterns

This plan covers six items from [questlang-review.md](questlang-review.md) §5:
- §5.2, for vectors only: loops that compute a flag or do a search.
- §5.3: filtering a vector in place.
- §5.4: results that must be thrown away.
- §5.7: parallel arrays that hold what is one record.
- §5.9: cases that list every opcode just to answer `false`.
- §5.12: linear searches where a map is at hand.

Every step except the first is a refactoring of `questlang/` that must not change the compiler's output. The two
compilers policy does not apply: the bootstrap has no copy of any of this code.

## 1. What the code does now (counted at `103e5be8`)

- **§5.2, vectors:** 83 loops over a vector's length compute a flag (62), an index or a `maybe` (11), or a count
  (10). Most read like `types/env`'s `listed` loop: a pure test over each element. `vector` has `forEach`, `map`,
  `filter`, `fold`, `filterMap` and `iter`, but nothing that searches. `util/iter` has `any`, `all`, `find` and
  `count` over an iterator.
- **§5.3:** 22 places build a `kept` vector, clear the original, and append `kept` back:
  - the SSA passes: constants, valueNumbers, hoisting's `removeMoved`, promote (three), scalars, concats,
    trampolines
  - blockParams, cfg
  - the register allocator, the machine
  - IR lowering, thunks
  - wasm codegen
  - the parser engine, the driver, the REPL
  - module elaboration, inlined (two)
- **§5.4:**
  - 82 `begin hashMap.insert(...) ok end` and `begin hashSet.insert(...) ok end` (52 and 30).
  - 22 `let ignored = hashMap.insert / hashSet.insert` (16 and 6).
  - Five local `put` helpers wrap `hashMap.insert`: in peephole, values, the C printer, arm64 codegen and the
    tokenizer. One local `add` wraps `hashSet.insert` (expected).
- **§5.7:** `escape.State` has six per-candidate arrays: `allocValue`, `allocBytes`, `alive`, `reasons`, `selfHas`
  and `selfOff`. `scalars.State` has six per-origin vectors (`originValue`, `originDatum`, `originWords`,
  `originData`, `stores`, `lastStore`) and three per-origin arrays that are replaced as a group (`parent`, `dead`,
  `reasons`).
- **§5.9:** 26 opcode arms list ten or more opcodes. The nine builders in `ssa/nodes` that make `OpInfo` are
  exhaustive on purpose: they are where a new opcode's facts get decided. Of the rest, these list everything that
  answers no:
  - `reinterprets` in hoisting
  - `mark`'s address derivation in tailCalls
  - in the arm64 selector: `condition`, `fuses` and `bitOf`'s `source`
  - `conditional` in peephole
  - `withLabel` in minst

  The printer, the parser and the verifier give each opcode its own answer, so they are a different pattern.
- **§5.12:**
  - `runtimeFunctions.function` and `callWrites` scan `functions` by name, next to `byName`, a map of the same
    table.
  - cells' `calm` and barriers' `kinds` scan `runtimeFunctions.functions` from outside the module.

## 2. Decisions

1. **New in `collections/vector`:**
   - `any(v p)`, `all(v p)`, `find(v p): maybe.T(A)`, `findIndex(v p): maybe.T(Int)` and `count(v p)`, named as
     `util/iter` names them.
   - `retain(v keep)`, which keeps the elements `keep` accepts, in order, in place. It calls `keep` once per
     element, first to last, so a predicate with side effects behaves as the loops it replaces do.
   - `findIndex` returns a `maybe`, not `~1`, which is §5.6's advice.
   - `vector` is one of the three inlined modules, so these calls cost what the loops did. Step 8 measures it.
2. **No `ssa.keepInstructions`.** It would only rename `vector.retain(blk.insts keep)`.
3. **New in the hash libraries:** `hashMap.put(m k v): Ok` and `hashSet.add(s x): Ok`. The local helpers go. And
   `vector.removeLast(v): Ok`, `pop` without the element, for the 14 pops whose element is thrown away.
4. **Loops that don't fit stay loops:**
   - valueNumbers' sweep runs back to front and decrements use counts as it goes.
   - constants' filter needs each instruction's index.
   - A search loop that also does other work, or that sets variables a closure can't capture, stays too.
5. **§5.9 splits two ways:**
   - **Facts about an SSA opcode that the passes share become `OpInfo` fields,** decided once in `ssa/nodes`'s
     exhaustive builders:
     - `reinterprets`: changes no bits (`toVal`, `fromVal`, `ptrToInt`, `intToPtr`).
     - `addressFrom: Array(Int)`: the arguments whose pointer the result may carry. tailCalls' `mark` reads it.
       bitOf's `source` reads `reinterprets` or `opCopy`.
   - **The arm64 backend's own cases** (`condition`, `fuses`, `conditional`, `withLabel`) take `else`. Their
     default is the answer a new opcode would get anyway.
6. **§5.12:** `runtimeFunctions` exports `lookup(symbol): maybe.T(Function)` over `byName`. `function`,
   `callWrites`, `returnsFresh`, `registers`, cells' `calm` and barriers' `kinds` use it, and nothing outside the
   module scans `functions` by name.
7. **§5.7's records:**
   - escape gets `Candidate = Tuple value bytes var alive var reason selfHas selfOff end`.
   - scalars gets `Origin`, with its six per-origin fields and `var parent`, `var dead`, `var reason`.
   - Both hold an `Array` or a `vector` of their record.

## 3. Steps

The library has to come first: `questlang/` builds against the release's `lib/` (release-compiler.md §2), so the
compiler can't use the new functions until a release carries them. Steps 4, 5 and 6 don't use the library, so they
can be done while the release is being cut.

1. **The library.**
   - Add the vector functions, `vector.removeLast`, `hashMap.put` and `hashSet.add`, with docstrings.
   - Write one stdlib test covering each function, including `retain`'s call order and an empty vector.
   - Add the functions to docs/libraries.md §2.1–2.3.
   - Run tools/check: an existing library changes, so every suite applies.
2. **Push and release.** Push step 1 (with your approval), then cut a release with `tools/release --publish`.
3. **§5.4.**
   - Replace the 104 discarded inserts with `put` and `add`, and the 14 discarded pops with `removeLast`.
   - Delete the six local wrappers.
4. **§5.12.** Add `lookup`, then convert the six uses.
5. **§5.9.**
   - Add the two `OpInfo` fields, in the builders and in the interface's docstrings.
   - Change hoisting, tailCalls and `bitOf` to read them.
   - Change the four backend cases to `else`.
6. **§5.7.** Convert escape's and scalars' records.
7. **§5.3 and §5.2.**
   - Change the in-place filters to `retain`.
   - Change the search loops over vectors to `any`, `all`, `find`, `findIndex` and `count`.
   - Record the ones left as loops, and why, in the step's commit message.
8. **Check and measure.**
   - For each step, the ir_core and ssa goldens are unchanged, and the arm64 fixed point holds.
   - Measure the compiler's instructions as benchmarks.md §49.1 does: stage 2 compiling hamlet, mlyacc,
     model-elimination and raytrace with `QUEST_GC_NEVER=1`. The bar is no worse than 1.01; a step that misses it
     is examined, not kept as is.
   - At the end: the C fixed point with bootstrap stage 1, and tools/check.
9. **The review.** Mark §5.2 (for vectors), §5.3, §5.4, §5.7, §5.9 and §5.12 as done in questlang-review.md, with
   their commits. Then delete this plan.

Steps 3–7 are each one commit. Each touches its own files, apart from the review's table in step 9.
