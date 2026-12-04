# Plan: the repeated patterns of questlang-review.md §4 that are left

[questlang-review.md](questlang-review.md) §4 lists patterns that recur
through the self-hosted compiler. Several were done by the review-patterns
plan (§4.2 for vectors, §4.3, §4.4, §4.7, §4.9, §4.12). This plan takes the
rest, except what needs `util/maybe`'s `T` made manifest (§4.1's first
change), which waits for the user.

## 1. Where each item stands

| § | Item | State | Here |
|---|---|---|---|
| 4.1 | `isSome` then `unwrap` (1,756 and 2,426 uses) | open | step 1 adds combinators; manifest `maybe.T` waits |
| 4.2 | flag and search loops over arrays | vectors done | step 1 adds `util/arrays`, step 6 uses it |
| 4.3 | filtering in place | done; the loops left need more than a filter | — |
| 4.4 | discarded results | done but `bitset.insert` (13) | step 1 adds `bitset.add` |
| 4.5 | `eq` in 31 modules, `alignUp` in three | kept as local names (step 2 says why); the nine `put`s are gone | — |
| 4.6 | `~1`/`~2` sentinels | done where two meanings met | step 3 |
| 4.7 | parallel arrays | done | — |
| 4.8 | text as a hash key | open; `common/keys` (interned int sequences) already exists | step 5 |
| 4.9 | exhaustive opcode lists | done | — |
| 4.10 | a tuple copied to change one field | done: `runtimeFunctions.withFlags` | step 2 |
| 4.11 | module-level state and environment reads | open | step 4 |
| 4.12 | linear searches | done | — |
| 4.13 | curried signatures in `lib/` (204); `isNamed` dead | `isNamed` is live (the reflexivity rule uses it) | step 7 asks; `isNamed` stays |
| 4.14 | third reading: six items | open | steps 2, 4 and 8 |

## 2. Steps

1. **Library additions** (`lib/util` and `lib/collections`, this
   project's; Cardelli's flat `lib/*.quest` untouched):
   - `maybe.map`, `bind`, `exists`, `each`, `orElse`, with `T` still
     abstract;
   - `util/arrays`: `any`, `all`, `find`, `findIndex`, `count`, `map`,
     `forEach`, `fold` over `Array(A)`;
   - `bitset.add`, returning `Ok`.

   Each gets its own tests, in every mode. The compiler can use them only
   once a release has them, because the release compiler builds stage 1
   against its own `lib/`: so push, and cut a release, before step 6.
2. **Small compiler items** (done):
   - `runtimeFunctions.fresh` and `registration` go through one
     `withFlags`, so the six fields are listed once;
   - `shapes.kindIs(s shapes.shapeX)` (170 uses) became `s.kind?shapeX`,
     the two with a kind in a variable `sameKind`, and `kindIs` went;
   - `InspectArm.converted` is an `Array(nodes.Conversion)` (`copied`,
     `component`, `mentions`) instead of optional strings.

   Not done, and why:
   - the 31 `eq`s are each a one-line local name for `stringOp.equal`, like
     the `Let Type = model.Type` lines beside them: a shared one would save
     no lines and put a module boundary in front of the compiler's
     commonest comparison. The three `alignUp`s are the same;
   - `unitTypes` is `ir/describe`'s own: the describe pass calls it to fill
     `staticData.types`, so it has no other module to move to.
3. **Sentinels** (done where a sentinel had two meanings): promote's
   `kind` names `unaccessed` (`~2`) and `conflicting` (`~1`, also for
   `stored`), and escape's `bound` names `unbound` and `many`, as local
   constants so they stay immediates. A lone `~1` for "no index" in an
   int array (some 400 across the compiler) is the idiom the arrays are
   read by, and stays.
4. **Hidden state:**
   - `selects.converted` and `represent`'s `planning`, `adapting` and
     `alikeness` become arguments, or a state the caller holds;
   - `QUEST_SKIP_PASSES` and `QUEST_INLINE` are read once into a settings
     record that the driver passes down;
   - `ir/lower`'s three walks over a module's members become one function;
   - `ir/thunks`' `Thunker` splits into its four jobs, and the adapters'
     descriptor-parameter loop becomes one helper.
5. **Text keys:** value numbering's instruction key, conditions' comparison
   key, bounds' `Form`, constants' `siteKey` and simplify's load key go
   through `common/keys` (or a pair-of-ints key) instead of concatenated
   strings. Measure the compiler's build time before and after: this is
   its hot code.
6. **Using step 1 in the compiler** (after the release):
   - `maybe.exists`, `map` and the rest where a test and an unwrap name the
     same value;
   - `util/arrays` for the array loops that only compute a flag or search;
   - `bitset.add` for the 13 discards.

   Mechanical, module by module.
7. **Curried signatures in `lib/`** change every caller's type arguments,
   and the compiler's own calls would have to follow a release. That is a
   decision for the user, not part of this plan.
8. **Not done:**
   - `writer.T`, `reader.T` and `Word.T` stay known by name: an external
     type declared in their modules is docs/extensions.md's work, larger
     than a pattern's fix, and touches every backend's runtime.
   - `ir/clone`'s and `ir/walk`'s listings stay: the type checker makes
     sure each covers every field, and a shared description would need
     reflection Quest lacks.

## 3. Checking

Every step except 5 should leave the compiler's output unchanged: the fixed
point holds, and so does a byte comparison of the compiler built by old and
new drivers. Step 1 adds library tests. Step 5 must be measured. Then run
`tools/check` once at the end, and push.
