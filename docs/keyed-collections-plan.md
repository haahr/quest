# Int and String maps and sets in collections

A plan to move `questlang/common/maps`' four types and their constructors into the library, reversing the decision
that kept them in the compiler, and to drop that module. It is deleted when it is done.

## 1. What there is

`questlang/common/maps` (24 lines) defines, over `collections/hashMap` and `collections/hashSet`:

- `IntMap(V)` and `StringMap(V)`, transparent operators for `hashMap.T(Int V)` and `hashMap.T(String V)`, and
  `IntSet` and `StringSet` for `hashSet.T(Int)` and `hashSet.T(String)`;
- `newIntMap(:V)`, `newStringMap(:V)`, `newIntSet()` and `newStringSet()`, which supply the key's equality and hash
  (`a is b` and `hash.int`; `stringOp.equal` and `hash.string`);
- `intIsOneOf(n xs)`, a linear search of an `Array(Int)`, which is not a map or a set.

130 of `questlang/`'s files import it, with 839 uses; `intIsOneOf` has 6, in `types/dump`, `types/model`, `ir/verify`
and `ir/printer`. compiler-organization.md §8 makes the types the rule for tables keyed by an id or a name. Outside
`questlang/`, 14 files build such tables by hand with `hashMap.new(:Int ...)` or `hashSet.new(:String ...)`
(`lib/dynamic`, `lib/util`, and tests).

## 2. Where they go

Into the modules whose types they are: `hashMap` gains `IntMap(V)`, `StringMap(V)`, `newIntMap(:V)` and
`newStringMap(:V)`, and `hashSet` gains `IntSet`, `StringSet`, `newIntSet()` and `newStringSet()`. The types stay
transparent, so every operation of `hashMap` and `hashSet` applies to them as it is, and a program's uses read
`hashMap.IntMap(String)` and `hashSet.newIntSet()`. 102 of the 130 files that import `common/maps` already import `hashMap` or `hashSet` for
their operations, so most lose an import rather than change one.

The alternative is a module of its own (`collections/keyed`, say, with the names as they are now:
`keyed.IntMap(V)`). It keeps `hashMap`'s and `hashSet`'s interfaces as they are, at the cost of a third import
wherever a table is made and used. Placing them in `hashMap` and `hashSet` is the recommendation; the choice changes
only the names in steps 1 and 2.

`intIsOneOf` goes, its six calls becoming `arrays.any(xs fun(e: Int): Bool e is n)` from `util/arrays`, which the
current release has (4dd2ce16). That allocates a closure per call where the loop did not; step 2 measures it, and if
it costs more than 1% (`types/model`'s call is in substitution) that one call keeps a loop of its own, local to
`types/model`.

## 3. Steps

The library comes first and is released before the compiler uses it, since stage 1 compiles `questlang/` against the
release's `lib/` (compiler-organization.md §8).

1. **The library.** `hashMap` and `hashSet` gain the types and constructors (§2), with doc comments, at the
   positions their interfaces' sections give them. A test, `tests/source/stdlib/keyed_collections.quest`, makes each
   and runs the operations through each type (insert, find, delete, iteration, a set's membership), golden in every
   mode; docs/libraries.md §2.2 and §2.3 list them. `lib/dynamic`'s and `lib/util`'s hand-built Int and String tables
   use them. Checked by tools/check (every suite: `lib/` changed), pushed, and released (`tools/release --publish`).
   *Done when* the release holds them.
2. **The compiler.** A script rewrites `questlang/`: `maps.IntMap`, `maps.StringMap`, `maps.newIntMap` and
   `maps.newStringMap` to `hashMap.`, `maps.IntSet`, `maps.StringSet`, `maps.newIntSet` and `maps.newStringSet` to
   `hashSet.`; the `questlang/common/maps` import removed, and `collections/hashMap` or `collections/hashSet` imported
   where a file now needs it and lacks it. `intIsOneOf`'s six calls become `arrays.any` (§2). `questlang/common/maps`
   is deleted, and the tree is formatted (`./quest fmt -w`). Instructions retired by stage 2 compiling hamlet,
   mlyacc, model-elimination and raytrace (`QUEST_GC_NEVER=1`), before and after, show the change's cost, which
   should be nothing but `arrays.any`'s. *Done when* tools/check passes, with the C fixed point.
3. **The docs.** compiler-organization.md: the tree's `common/maps` line goes, and §8's rule names `hashMap`'s and
   `hashSet`'s types, its history kept ("made so on 2026-11-26 ... moved to the library on ..."). questlang-review.md
   §4.8's pair-of-ints map in `common/maps` becomes one in `collections`. With step 2's commit or after it.

Steps 2 and 3 are one push; nothing outside `questlang/` and the docs changes in them, so the bootstrap is untouched
(it has no `common/maps`, and compiles `lib/` as it is).
