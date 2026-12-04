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
| 4.5 | `eq` in 31 modules, `alignUp` in three | open; the nine `put`s are gone, the `put`s and `copied`s left are unrelated local names | step 2 |
| 4.6 | `~1`/`~2` sentinels | open | step 3 |
| 4.7 | parallel arrays | done | — |
| 4.8 | text as a hash key | open; `common/keys` (interned int sequences) already exists | step 5 |
| 4.9 | exhaustive opcode lists | done | — |
| 4.10 | a tuple copied to change one field | open: `runtimeFunctions.fresh` and `registration` each list all six fields | step 2 |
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
2. **Small compiler items:**
   - one `eq` in `questlang/common/strings`, imported by the 31 modules;
   - one `alignUp` (in `repr/layout` or `common`) for the three copies;
   - `runtimeFunctions.fresh` and `registration` over one
     `withFlags(f fresh registration)`, so the six fields are listed once;
   - `shapes.kindIs(s shapes.shapeX)` (192 uses) becomes `s.kind?shapeX`,
     and `kindIs` goes. The constants stay, since they're what builds a
     shape;
   - `ir/describe`'s `arm.converted` becomes an option of two cases;
   - `ir/describe`'s `unitTypes` (about 200 lines) moves to
     `codegen/c/declarations`, its one user.
3. **Sentinels:** named constants (`none`, `unaccessed`, `conflicting`, `many`)
   and an `isNone` where `~1` and `~2` mean something, in the passes and the
   selector; the arrays stay plain ints.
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
