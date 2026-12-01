# Review of questlang/ and lib/ (2026-12-01)

A list of future improvements, from a review of the self-hosted compiler
(`questlang/`, 113,000 lines) and the library (`lib/`, 21,000 lines) at
`0b3dd6f74`. Nothing here has been changed in the tree. §1 says how the
review was made and what it covered. §2 has the bugs found, §3 code that is
right today but fragile, and §4 optimizations that are missed. §5 to §8 are
about how the code reads: repeated patterns and the abstractions that would
replace them, what the code wants of the language, the largest functions and
files, and the library. §9 lists tests to add.

## 1. Method and coverage

Two methods, since the tree is too large to read whole at the care a
wrong-code bug needs:

- **Reading for wrong code,** line by line, where a mistake makes a program
  compute the wrong thing: the SSA's passes and the arm64 backend.
- **Differential testing.** Nine programs written to stress what the reading
  suggested was weak (aliasing across calls in loops, exceptions with mutable
  state, bounds checks at their edges, generic code at each scalar class,
  arithmetic and branches at their limits, top-level globals, local
  recursion, functions in shared data across a module), each run in the
  interpreter, the JIT, arm64 ahead of time, C, ssac, WebAssembly and a
  whole-program build, and for the module in mixed-backend builds. The
  interpreter's output is the reference.

| Area | Lines | How it was reviewed |
|---|--:|---|
| `ssa/passes` (constants, valueNumbers, escape, promote, loops' hoisting, bounds and cells, conditions, selects, nanChecks, tailCalls, accumulate; scalars in part) | 6,500 | read line by line |
| `ssa/nodes`, `runtimeFunctions`, `build/calls` in part | 1,700 | read |
| `codegen/arm64` select, encode, peephole; codegen's frame code | 3,000 | read line by line |
| `ir/simplify`, `ir/contify` in part | 1,700 | read |
| `ir/represent` in part, `typechecker/control` and `bindings` in part | 700 | read for style |
| `lib/collections` hashMap and deque, `lib/util` sort and maybe | 1,100 | read |
| every backend's generated code | | differential tests only |
| `codegen/machine/regalloc`, `codegen/c`, `wasm`, `ir/lower`, `inline`, `specialize`, `closure`, `unbox`, `describe`, `thunks`, `interpreter`, `types`, `typechecker`, `syntax`, `modules`, `build`, `driver`, `format`, `lsp`, `jit`, `values`, `repr`, and the rest of `lib` | 100,000 | counted and measured (§5, §7), not read |

So §2's list is what these methods found, not all there is. The differential
tests agreed everywhere but at the two bugs below, which says the backends
are consistent on what the tests cover; the unread code is covered only that
far.

## 2. Bugs

### 2.1. A loop reads a stale global after a call writes it (wrong code)

**Severity: high.** Silent wrong results. In the SSA backends: the JIT, which
is how `quest FILE` runs a program, arm64 ahead of time, and ssac. The C
backend and WebAssembly are right.

A top-level `var` passed by address to a function called in a loop is read
before the loop, once, and never again:

```
let say(s: String): Ok = writer.putString(writer.output s <> "\n")
let rec bump(var c: Int n: Int): Ok = if n > 0 then begin c := c + 1 bump(@c n - 1) end end
let fs = array of bump end
let var count = 0
for i = 1 upto 3 do
    fs[0](@count 1)
    say(conv.int(count))
end
```

The interpreter prints `1`, `2`, `3`; `quest FILE` prints `0`, `0`, `0`.
The same happens to a `while` loop's condition, to a global `Real` or `Bool`,
and to a global array replaced by the call, where the loop goes on reading
the old array. In a program compiled ahead of time the top-level `var` is not
a global, so the program above is right there, but a module's is, and a loop
in a module's initialization is wrong in arm64 and ssac alike:

```
module glob : Glob
export
    let rec bump(var c: Int n: Int): Ok = if n > 0 then begin c := c + 1 bump(@c n - 1) end end
    let fs = array of bump end
    let var count = 0
    let total: Int =
        begin
            let var t = 0
            for i = 1 upto 3 do
                fs[0](@count i)
                t := t + count
            end
            t
        end
end
```

`glob.total` is 10 in the interpreter and through C, and 0 through arm64,
ssac and the JIT.

**Cause.** `ssa/passes/loops/hoisting`, `steady` and `storedGlobals`: a load
of a global (`g_...`) is taken to read the same on every pass unless the
loop stores to the symbol directly, on the comment's ground that "only its
module's initialization writes a global". The loop is that initialization,
and a callee given the address writes it. `QUEST_SKIP_PASSES=loops` gives the
right output.

**Fix.** A global's load is steady only if no call in the loop can write it:
either the loop calls nothing that writes memory
(`runtimeFunctions.callWrites`), or the function uses the symbol's address
only as the address of its own loads and stores, which is the test the
constants pass makes (`ruledOut`). `loops/cells` has the same comment
(`baseOf`); it is safe only because it refuses loops with calls that aren't
calm, and should say so.

### 2.2. A whole-program build fails to link with an explicit library import

**Severity: medium.** A build failure, not wrong code.
`quest compile --whole-program` ends in duplicate symbols when the program,
or one of its modules, imports one of `real`, `ascii`, `string` or `word` by
name and uses it:

```
import real : RealOp
writer.putString(writer.output conv.bool(real.greater(3.0 1.0)) <> "\n")
```

```
duplicate symbol '_qv_real_greater' in: program.o, real.o
duplicate symbol '_qm_real' ...
duplicate symbol '_qv_mod_real_init' ...
```

`conv` and `list` are fine, the same names used through the prelude are
fine, and run mode (`quest --whole-program FILE`) is fine. The compiler at
`3b7b4b41c` fails the same way, so it is not new. The module is both merged
into the program's unit and linked from its object; `driver/whole` merges
"each imported module with a source", and these are also among the modules
ir.md §4 says are compiled apart. Nearly every module of the compiler
imports `stringOp = string : StringOp`, so the compiler itself probably
can't be built whole this way; that wasn't tried.

### 2.3. Differences that may be intended

- **Recursion depth.** The interpreter raises `stack.overflow` at a depth
  under 5,000 where compiled code runs 200,000 deep. A program right in one
  is wrong in the other.
- **An option's ordinal out of range** (`option ordinal(10) of Color end`)
  is a fatal error that `try ... else` doesn't catch, in every mode, where an
  array's index out of range is an exception.

## 3. Fragile code

Right today, by a condition somewhere else that nothing checks.

- **`codegen/arm64/select`, `addConst`.** Its third case, `{0 - n} < 4096`,
  is true of every positive `n` that reaches it, and would emit a `sub` of a
  negative immediate. Both callers test `immediate` first, which keeps such
  an `n` out. The case should say `{n < 0} andif {{0 - n} < 4096}`.
- **`codegen/arm64/encode`, `opCmpImm`.** No range check: an immediate of
  4,096 or more that isn't a multiple of 4,096 overflows into the next
  field. `add` and `sub` go through `addSubImmediate`, which raises
  `unencodable`; `cmp` should too. The pair forms' offset (`field(n / 8 7)`)
  is unchecked as well.
- **`ssa/passes/selects`, `through`.** If a branch's two targets were one
  block without parameters and the graph listed the predecessor once, the
  block's instructions would be appended twice. Whether the graph can list it
  once should be settled and asserted.
- **`ssa/passes/loops/cells`.** A cell kept in a stack slot across a loop is
  stored back on each edge that leaves it. A stack overflow raised inside a
  calm runtime call leaves by no edge, and a handler would read the cell
  stale.
- **`ir/simplify`, `letStatement`.** It tests `x.v.isMutable` in places,
  though a mutable variable is declared by `sVarDecl` and is never an
  `sLet`'s. The one place that doesn't test it (`copied`) is right for that
  reason alone. An assertion at the top would say so once.
- **`ssa/runtimeFunctions`.** A wrong entry in the effects table is wrong
  code in value numbering, cells and constants. The prototypes are checked
  against `quest_runtime.h`; the effects are checked by nothing.

## 4. Missed optimizations

- **`ssa/passes/conditions`.** Facts are kept in one map by the comparison's
  text and visited in the graph's order. A branch's false arm overwrites the
  fact its true arm made, so a block the true arm dominates, visited later,
  finds a fact from a block that doesn't dominate it and decides nothing. A
  walk of the dominator tree with the facts scoped to it would keep them.
- **`codegen/arm64/peephole`, `pairable`.** `b.t isnot a.t` is needed for
  loads only. For stores it refuses `stp xzr, xzr`, the zeroing of two
  adjacent words, which escape analysis's slots do word by word.
- **`codegen/arm64/select`, `addConst`.** A negative multiple of 4,096 takes
  a `mov` and an `add` where a shifted `sub` would do.

## 5. Repeated patterns, and what would replace them

Counted over both trees. Each is small where it stands; together they are
most of what makes the code long.

### 5.1. `maybe.isSome` then `maybe.unwrap` (2,309 and 2,396 uses)

`maybe.T` is abstract in its interface, so no client can `case` on it. Every
use tests and then unwraps, often several times in one expression:

```
if maybe.isSome(defs[v]) andif ssa.isOp(maybe.unwrap(defs[v]) ssa.opNull) then ...
```

The test and the unwrap are apart, so nothing ties the unwrap to the test,
and the value is named again each time. Three changes, in order of reach:

- **Make `maybe.T` manifest** (`Def T = Fun(A::TYPE) Option none some with
  val: A end end`), so that `case m when some with x then ... when none ...`
  works. The option's layout is unchanged.
- **Add combinators** for what a `case` is heavy for: `maybe.map`,
  `maybe.bind`, `maybe.exists(m p)`, `maybe.each(m f)`, `maybe.orElse`. The
  line above becomes `maybe.exists(defs[v] fun(i) ssa.isOp(i ssa.opNull))`.
  The inliner already makes such calls free.
- **A binding form in the language** would serve best (§6).

### 5.2. Loops that compute a flag or search

283 loops set a flag; 1,805 `for` loops run over an array's extent and 958
over a vector's length.

```
let var found = false
for i = 0 upto {extent xs - 1} do if p(xs[i]) then found := true end end
found
```

It doesn't stop when it finds one, and it takes four lines to say `any`.
`util/iter` has `any`, `all`, `find`, `count` and `fold`, and `vector` has
`map`, `filter` and `fold`; the compiler uses `iter` twenty times in all.
`arrayOp` has only `new`, `size`, `get` and `set`, and arrays are what the
compiler loops over most.

- Add `arrayOp.any`, `all`, `find`, `findIndex`, `count`, `map`, `forEach`,
  `fold`, and the same for `vector` where missing, and use them.
- Or a `for x in xs do ... end` over anything with an iterator, compiled as
  the index loop is.

### 5.3. Filtering a vector in place

50 uses of `vector.clear` and 22 of `let kept = vector.new`. Every pass that drops instructions builds `kept`, clears the block's
vector, and appends `kept` back (valueNumbers twice, constants, escape,
promote, hoisting's `removeMoved`). `vector.retain(v keep)`, and over it
`ssa.keepInstructions(blk keep)`, would be one line at each.

### 5.4. Results that must be thrown away

61 uses of `let ignored =` and 53 of `begin hashMap.insert(...) ok end`.
`hashMap.insert` and `hashSet.insert` return whether the key was new, and a
statement must be `Ok`. Nine modules define their own `put` to get round it.
A `hashMap.put` and `hashSet.add` returning `Ok` belong in the library; or
the language could let a block discard a value.

### 5.5. Helpers defined again in each module

- `let eq(a: String b: String): Bool = stringOp.equal(a b)` in 31 modules. A
  string equality operator, or one `eq` in `common`, would do.
- `alignUp` in three modules, `put` in nine, `copied` (an array's copy) in
  several.

### 5.6. Sentinels where a `maybe` or an option would say more

`~1` for "none" in arrays of ints throughout the passes and the selector
(`indexOf`, `carryOf`, `slotAt`, `ptr`, `exact`), and two sentinels with two
meanings in places: promote's `kind` is `~2` before any access and `~1` once
two types meet; escape's `bound` is `~1` for none and `~2` for many. The
arrays are plain ints for speed, which is a fair reason; named constants
(`none`, `unaccessed`, `conflicting`) and one `isNone` would keep the speed
and say what is meant.

### 5.7. Parallel arrays for what is one record

`escape.State` holds `allocValue`, `allocBytes`, `alive` and `reasons`,
four arrays indexed alike; `scalars.State` has six such vectors for an
origin. An `Array(Candidate)` of tuples with `var` components would name
the thing and let a function take one.

### 5.8. Text as a hash key

Value numbering's key for an instruction, the conditions pass's key for a
comparison, bounds' `Form`, the constants pass's `siteKey`, and simplify's
load key are each built by concatenating `conv.int` and names. It works and
it can be printed, but it allocates a string for each instruction, and what
makes two keys equal is spread through the code that builds them. A key
type with its own `equal` and `hash`, or a pair-of-ints map in
`common/maps`, would be faster and would put the rule in one place.

### 5.9. A case listing every opcode to say `false` (22 places)

`ssa/nodes` has `OpInfo` "so that the passes and the backends read rather
than list opcodes". Several predicates aren't in it and list all fifty
opcodes: hoisting's `reinterprets`, tailCalls' derived-address case, the
selector's `condition`, `fuses` and `bitOf`'s `source`, peephole's
`conditional`. Each is a fact about an opcode. Either add them to `OpInfo`
(`reinterprets`, `derivesAddress`, the backend's own in a table of its own),
or let these use `else`: the exhaustive list protects nothing when the
answer for a new opcode would be `false` anyway.

### 5.10. A tuple copied to change one field

`runtimeFunctions.fresh` and `registration` each rebuild a six-field tuple
to set one field, and `ssa.copyInst` exists so that a field added to `Inst`
is copied everywhere. A functional update (`t with fresh = true`) is what
these want (§6).

### 5.11. State in module-level variables and the environment

- `selects.converted` is a module-level vector that `selectUnit` fills and
  `straightenUnit` reads later; `represent` has `planning`, `adapting` and
  `alikeness` the same way. Each is a hidden argument between two calls, and
  one reason the units can't be compiled in one process at once.
- `passNames.skipped` splits `QUEST_SKIP_PASSES` each time it is called;
  `simplify.setting` reads `QUEST_INLINE` when the module starts. One record
  of settings, read once by the driver and passed down, would make both
  explicit and testable.

### 5.12. Linear searches where a map is at hand

`runtimeFunctions.callWrites`, `function` and cells' `calm` scan the table by
name for each call instruction, beside `byName`, a map of the same table.

## 6. What the code wants of the language

The patterns above come from a few things Quest lacks. Each is a language
change, and so a larger decision than the library's.

- **Binding when testing.** `if let x = m then ...`, or a `case` on a
  manifest `maybe.T`, removes §5.1 at the root.
- **Functional update of a tuple or record:** `t with a = 1 end` (§5.10).
- **Iteration over a collection:** `for x in xs` (§5.2).
- **An early exit from a function.** Without one, a function that can finish
  early keeps a `let var early = maybe.none(...)` and tests it at the end
  (`typechecker/bindings.elaborateFun`), or nests each step inside the last
  one's `else`, which is where the deepest nesting in the tree comes from
  (§7).
- **A type for what doesn't return.** `diagnostics.fail(:Ok "...")` takes a
  type argument so that it can stand where any type is wanted, and the IR
  needs `sUnreachable` after it. A bottom type would make it
  `diagnostics.fail("...")` anywhere.
- **Named arguments, or flags as options.**
  `symbols.newValueSymbol(binder binderT false false false c.functionDepth 0)`
  can't be read without the definition.
- **Operator precedence.** Binary operators have none and group to the
  right: `x * 100 + y` is `x * (100 + y)`. The code is braced where it
  matters, but `sort`'s `low + {high - low} / 2` is right only because of the
  grouping, and three of this review's own tests were wrong the first time.
  A warning for an unbraced mix of operators would cost nothing at run time.
- **Dispatch that keeps the case.** Many functions take a whole node, `case`
  on its form again, and end with `else checks.unexpected("a function" ...)`
  for the cases their caller already excluded (`elaborateFun`,
  `checkPolymorphicFun`). If the dispatcher passed the case's payload (`x`,
  of the case's type), those branches and their error paths would go.

## 7. Size and shape

The longest definitions, in lines:

| Lines | Definition |
|--:|---|
| 904 | `wasm/runtime.runtimeModule` |
| 442 | `build/engine.unflushedBuildModules` |
| 365 | `wasm/codegen.intrinsic` |
| 340 | `driver/options.options` |
| 293 | `types/canonical.newGraph` |
| 287 | `interpreter/treewalk.evalIn` |
| 278 | `ssa/build/adapters.funTypeAdapters` |
| 275 | `ssa/passes/valueNumbers.numberFunction` |
| 263 | `wasm/codegen.externalCall` |
| 256 | `types/subtyping.structural`, `codegen/c/declarations.emitFunTypeAdapters` |
| 249 | `ssa/passes/promote.promoteFunction` |

- **One function, several phases.** `numberFunction` collapses trivial
  parameters, numbers values over the dominator tree, drops parameters, and
  removes dead instructions, all as closures over one scope. Each phase is a
  function of the `Function` and a small result; apart, each could be tested
  and timed alone. `promoteFunction` and `checkFunction` (nanChecks) are the
  same shape.
- **The largest files.** `wasm/codegen` is one module of 6,305 lines,
  `codegen/c/printer` 3,599, `ir/lower` 2,475. The SSA builder was split
  into `build/calls`, `control`, `aggregates`, `objects` and `values`; the
  WebAssembly backend and the C printer would divide along the same lines.
- **Nesting.** Lines indented 40 columns or more: `typechecker/bindings`
  146, `types/subtyping` 85, `typechecker/aggregates` 73,
  `codegen/c/declarations` 66. In `bindings` it is the lack of an early exit
  (§6): each check that passes opens another level.
- **Three consumers of the IR.** The C printer, the SSA builder and the
  WebAssembly backend each implement every IR operation. arm64.md §7 lists
  where the SSA takes each of the C printer's decisions; a like table for
  WebAssembly, and shared helpers in `repr` for what all three compute (a
  slot's offset, a tag's number), would make a new operation one place's
  work less often three.

The comments are a strength throughout: nearly every definition says what it
is for and why, and the passes' interfaces state their conditions precisely
enough that this review could check the code against them.

## 8. The library

- **`collections/hashMap`:** read whole; the probing, tombstones and rebuilds
  are right. A deleted entry's key and value stay in the dense arrays until
  the next rebuild, and `rebuild` fills the new arrays' unused slots with
  entry 0's, deleted or not, so a deleted value can stay alive longer than
  the caller expects.
- **`collections/deque`:** right. `forEach` raises if the deque changes under
  it; `iter` doesn't check, and would skip or repeat.
- **`util/sort`:** right. Each of `bisectRight`, `bisectLeft` and `binarySearch` is written twice, for an
  array and for a vector, six loops in all. One over a length and a `get`
  would serve both, inlined.
- **`arrayOp`** needs the higher-order functions (§5.2).
- **`util/maybe`** needs to be manifest and to have combinators (§5.1).
- **Collections that return a flag** need forms that return `Ok` (§5.4).
- Not read: `realmath`, `bignum`, `json`, `regexp`, `realconv`, `strutil`,
  `format`, `text`, `datetime`, `btree`, `files`, and the rest. `btree`'s
  delete and `realconv`'s rounding are where a reading would start.

## 9. Tests to add

- **§2.1's two programs** as run tests, with a `while` loop's condition and a
  global array replaced by the call.
- **§2.2's program** as a whole-program compile test, and one for each
  library module that is compiled apart.
- **Top-level code and module initialization.** The benchmarks and the
  compiler's own build run inside functions, so the loop passes see little
  of the code that runs at top level, where a `var` is a global. §2.1 lived
  there. A group of tests whose loops, tries and calls are at top level and
  in a module's initializers would cover it.
- **A differential harness** that runs each run test's program in every mode
  and compares outputs, rather than each against its own golden. The nine
  programs this review wrote are a start: aliasing across calls in loops,
  exceptions and mutable state, bounds checks' edges, generic code at each
  scalar class, arithmetic limits, top-level globals, local recursion, and
  functions in shared data across a module in mixed-backend builds.
- **The runtime functions' effects** (§3): a test that runs each function
  under a harness that detects a write or a raise the table denies.
- **The encoder's immediates** (§3): each instruction form at its limits
  against the assembler's bytes.
