# Int and String maps and sets in collections, and the release's other library additions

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

Chosen over a module of their own (`collections/keyed`), which would have kept `hashMap`'s and `hashSet`'s
interfaces as they are at the cost of a third import wherever a table is made (the user's decision, 2026-12-04).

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

## 4. Also in the release

**`hashMap.mapValues`.** `mapValues: All(K::TYPE V::TYPE W::TYPE) All(m: T(K V) f: All(v: V) W) T(K W)`: `map`'s
result, `f` given each value alone, as `vector.map` gives an element, so that a function of the value can be passed
as it is (`hashMap.mapValues(m conv.int)`). It goes beside `map` in `hashMap`'s interface, with its test in step 1's
and an entry in libraries.md §2.2. (`sortedMap` has a `map` too, which could get a `mapValues` alike; `linkedHashMap` has
none.)

**A multidimensional array.** Quest has `Array(A)` alone, one dimension, built in (Cardelli's); a grid today is an
array of arrays, or a tuple of a flat array and its sizes, which `benchmarks/mlton/matrix-multiply` writes for
itself. Since the language and the flat `lib/*.quest` stay as Cardelli has them, any of these is a library module.
The alternatives:

| | What it is | For | Against |
|---|---|---|---|
| A. Arrays of arrays, with helpers | `util/arrays` gains `make2(rows cols init)` and the like over `Array(Array(A))` | No new type; `a[i][j]` reads as it does | Rows may be jagged or shared; two loads and two bounds checks per element; no whole-grid operations; a row is a separate object |
| B. `Matrix(A)`, two dimensions alone | `collections/matrix`: an abstract `T(A)` of rows, cols, and a flat row-major `Array(A)`; `get(m i j)`, `set(m i j x)`, `rows`, `cols`, `fill`, `map`, `fromRows`, `row`, `transpose` | Simple, and fast: one allocation, one load and an index computation per element, each index checked against its own dimension; what matrix-multiply writes by hand | Stops at two; a third dimension is another module or back to arrays of arrays; "matrix" promises arithmetic it would not have |
| C. Dylan's array: any rank | `collections/array`-like module (named apart from `Array`): an abstract `T(A)` of its dimensions and a flat row-major `Array(A)`, rank 0 and up; `dimensions`, `rank`, `size`, `rowMajorIndex`, and `get(a indices)` | One type for every rank, rank 0 included, as Dylan has; whole-array operations once | Quest has no variable arguments, so `aref(a i j)` becomes `get(a array of i j end)`, an allocation per access unless escape analysis removes it; a rank checked at run time, not by the type |
| D. C with fixed-rank access | C's type, plus `get2(a i j)`/`set2`, `get3`/`set3` (and `get1`) that take the indices as arguments and fail if the rank differs | Dylan's generality, and access at B's cost for the ranks programs use | Two ways to index; a rank mismatch is a run-time error, not a type error |
| E. Strided views | C or D with strides and an offset, so a row, a column, a transpose or a slice shares its storage, as NumPy's do | Views without copying | A view aliases its base, which every mutating operation must document; more to get right than a first version needs |
| F. In the language | `Array2(A)` built in, `a[i, j]` | The best syntax and code | Not Cardelli's Quest: ruled out (stay-true-to-Cardelli) |

The type itself, in B, C and D, should be abstract, so that its representation (and E's strides, later) can change;
row-major, as Dylan's and C's are; and every index checked against its own dimension, since a flat check alone lets
`(0, cols)` read `(1, 0)`. None of them is inlined into the compiler's callers as `vector` is (`modules/inlined`), so
each access is a call until the inliner takes it, which matters for B and D's speed and is the same for each.

**Decided (the user, 2026-12-04): both B and D.** `collections/ndArray` is D: Dylan's one type of any rank,
`dimensions`, `rank`, `size` and `rowMajorIndex`, the general `get(a indices)` and `set`, and `get1`/`set1`,
`get2`/`set2` and `get3`/`set3`, its strides kept inside the abstract type so that views (E) can come later without a
change. `collections/matrix` is B, the two-dimensional type, where operations that only a matrix has belong:
`rows`, `cols`, `row`, `column`, `transpose`, `identity`, and arithmetic over `matrix.T(Real)` alone (`add`,
`subtract`, `scale`, `multiply`, and a matrix times a vector), as plain functions of that type, since an operation
need not be generic over the element.

A matrix times a vector takes the vector either way a program holds one (the user, 2026-12-04):
`timesArray(m: T(Real) x: Array(Real)): Array(Real)` and `timesVector(m: T(Real) x: vector.T(Real)): vector.T(Real)`,
each failing unless the vector's length is the matrix's cols, and giving a new one of the matrix's rows; so `matrix`
imports `collections/vector`.

The two are independent (the user, 2026-12-04): `matrix.T(A)` is abstract over its own rows, cols and flat
row-major `Array(A)`, with its own `get(m i j)` and `set(m i j x)`, each index checked against its own dimension, and
imports nothing of `ndArray`. Conversions between them, if wanted, copy (`ndArray`'s side, so that `matrix` stays
on its own).

Each gets a test in every mode and an entry in libraries.md §2; the arithmetic is checked against results computed
apart (a 3x3 product and an identity). Which arithmetic goes in this release, beyond `multiply` and `transpose`, is
open; a determinant or a solver is later, if wanted.

## 5. Design decisions for the release (the user, 2026-12-04)

1. **Text.** Echo stays as it is: an abstract `matrix.T` or `ndArray.T` echoes as `<hidden>`. Each gets a `toString`
   function, and `matrix` a `format` function that writes its rows with aligned columns. Every collection gets a
   `toString` function too (`vector`, `deque`, `hashMap`, `hashSet`, `linkedHashMap`, `sortedMap`, `sortedSet`,
   `heap`, `btree`, `bitset`), and so does `util/arrays` for an `Array(A)`, each taking a function for each type
   parameter, since Quest has no type classes and nothing formats a value by its type: `vector.toString(v conv.int)`,
   `hashMap.toString(m conv.int f)`. The text is meant to be easy to read, not to mirror echo (the user, 2026-12-04):
   a sequence or a set is `[1, 2, 3]`, a map `[1="a", 2="b"]`, an empty one `[]`; a matrix is its rows,
   `[[1, 2, 3], [4, 5, 6]]`, and an `ndArray` nests alike by rank (rank 0 is its element alone). The order is the
   collection's own (insertion for `linkedHashMap`, the table's for the hash ones, sorted for the sorted ones, a
   heap's array order). Strings are written as the formatter writes them, so a caller wanting quotes passes a
   quoting function.
2. **Errors.** An index out of range raises `arrayOp.error`, as an array's does; shapes that do not agree (a product
   of 2x3 and 2x3, a vector of the wrong length, `fromNdArray`-like conversions) raise each module's own
   `shapeError: Exception(String)`, whose text says which dimensions disagreed.
3. **Copies.** `matrix.row`, `column` and `fromRows`, and `ndArray.fromArray(dims data)`, copy. libraries.md notes for
   each module that views sharing storage (a row, a column, a transpose, a slice) could come later, which `ndArray`'s
   strides, kept inside its abstract type, leave room for.
4. **Rank 0 and empty dimensions.** `ndArray` allows rank 0 (one element) and dimensions of 0 (no elements); `matrix`
   allows 0xn and nx0.
5. **Arithmetic.** `add`, `subtract`, `scale`, `multiply`, `transpose`, `identity`, `timesArray` and `timesVector`,
   over `matrix.T(Real)`, and nothing more in this release.
6. **Whole-array operations.** Both modules have `fill`, `copy`, `equal(a b eq)`, an `iter.T` of the elements in
   row-major order, and `forEach` and `map`, which give the function the element's indices (`matrix.map(m f(i j x))`,
   `ndArray.map(a f(indices x))`), with `mapValues`, which gives it the element alone, as `hashMap` has both.
7. **`sortedMap.mapValues`,** as `hashMap`'s.
8. **Keyed types beyond the hash collections.** `sortedMap` gains `IntMap(V)`, `StringMap(V)`, `newIntMap(:V)` and
   `newStringMap(:V)`, and `sortedSet` gains `IntSet`, `StringSet`, `newIntSet()` and `newStringSet()`, ordered by
   the Int's and the String's own comparison (the user, 2026-12-04).
