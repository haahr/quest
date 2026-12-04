# Plan: the repeated patterns of questlang-review.md §4 that are left

[questlang-review.md](questlang-review.md) §4 lists patterns that recur
through the self-hosted compiler. Several were done by the review-patterns
plan (§4.2 for vectors, §4.3, §4.4, §4.7, §4.9, §4.12). This plan takes the
rest, except what needs `util/maybe`'s `T` made manifest (§4.1's first
change), which waits for the user.

## 1. Where each item stands

| § | Item | State | Here |
|---|---|---|---|
| 4.1 | `isSome` then `unwrap` (1,756 and 2,426 uses) | combinators added; `orElse` used where it reads better | steps 1 and 6; manifest `maybe.T` waits |
| 4.2 | flag and search loops over arrays | vectors done; arrays by `util/arrays` | steps 1 and 6 |
| 4.3 | filtering in place | done; the loops left need more than a filter | — |
| 4.4 | discarded results | done; `bitset.add` for the inserts | steps 1 and 6 |
| 4.5 | `eq` in 31 modules, `alignUp` in three | kept as local names (step 2 says why); the nine `put`s are gone | — |
| 4.6 | `~1`/`~2` sentinels | done where two meanings met | step 3 |
| 4.7 | parallel arrays | done | — |
| 4.8 | text as a hash key | done, through `common/keys` | step 5 |
| 4.9 | exhaustive opcode lists | done | — |
| 4.10 | a tuple copied to change one field | done: `runtimeFunctions.withFlags` | step 2 |
| 4.11 | module-level state and environment reads | done | step 4 |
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
4. **Hidden state** (done):
   - `selects` keeps no list between its two passes: `straightenUnit`
     finds the functions `selectUnit` converted from their code, a block
     ending in selects and a jump, which only that pass makes;
   - `represent`'s `planning`, `adapting` and `alikeness` are a `Planner`
     made for each unit and held in the `Representer`; the plan functions
     take it, and `plan` left the interface, which nothing outside used;
     `typeVarsMemo` stays, a memo of a pure function;
   - `QUEST_SKIP_PASSES` is read once, when `passNames` starts, rather than
     for each function three passes run on again. `QUEST_INLINE` already
     was, so neither needed a settings record;
   - `ir/lower`'s module records, of a module and of the REPL's phrases,
     are made by one `memberRecord`. The review's third walk computes the
     exports, another job;
   - `Thunker` is `unit` and four records, `ThunkCache`, `KnownVariables`,
     `Lambdas` and `Hoisted`; the descriptor-parameter loops are two
     helpers (the adapters' and the fresh ones, two kinds of loop), and
     `passing` sets a call's descriptors.
5. **Text keys** (done): value numbering's keys, conditions' comparison
   key, bounds' `Form.base`, constants' sites and simplify's load key are
   interned through `common/keys`; no key's text was printed or iterated in
   an order that mattered. MEASURE
6. **Using step 1 in the compiler:**
   - `maybe.orElse` where the fallback is a plain value (5); not where it
     is a call, which `orElse` would make every time;
   - `bitset.add` for the discarded inserts;
   - `util/arrays` for 38 loops over arrays: 28 one-line flag loops
     (`any`, `all`, often as the body of a module's own `contains` or
     `mentions`), 4 counts and 6 index searches. Left: the searches that
     keep the last match (stopping at the first could change them), loops
     that use the index for more than the element, about 70 flag loops
     written over several lines, and the searches for an element
     (`arrays.find`), which would convert the same way;
   - Not `maybe.exists` (157 one-line uses) or `maybe.map`: in Quest each
     needs a lambda with its parameter's type, which says no less than the
     test and unwrap it would replace, and makes a closure in the selector's
     and the type checker's hot code.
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
