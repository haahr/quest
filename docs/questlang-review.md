# Review of questlang/ and lib/ (2026-12-01)

A list of future improvements, from two independent reviews of the self-hosted
compiler (`questlang/`, 113,000 lines) and the library (`lib/`, 21,000 lines)
at `0b3dd6f74`, combined into one report. Nothing here has been changed in the
tree. §1 says how the reviews were made and what they covered. §2 has the bugs
found, §3 code that is right today but fragile, and §4 optimizations that are
missed. §5 to §8 are about how the code reads: repeated patterns and the
abstractions that would replace them, what the code wants of the language, the
largest functions and files, and the library. §9 lists tests to add.

## 1. Method and coverage

Three methods, since the tree is too large to read whole at the care a
wrong-code bug needs:

- **Reading for wrong code,** line by line, where a mistake makes a program
  compute the wrong thing. A first pass took the SSA's passes and the arm64
  backend; a second took the rest of the pipeline from the typed tree to
  machine code; a third took what the second had left of the IR's passes,
  the representation layer and the SSA's builder; a fourth took the
  tree-walking interpreter, and the parts of the C printer and of
  WebAssembly's code generator where each does more than translate; a
  fifth took the type checker's `bindings` and `aggregates`, against
  docs/type-system.md; a sixth took the rest of the type checker, and most
  of `types/canonical` and of `interpreter/irinterp`; a seventh took the
  inference of type arguments, `types/kinds`, and, in the C runtime, the
  run-time subtyping and the proxies; an eighth took the writing of
  canonical forms, and more of the C runtime: conversions between layouts,
  descriptor instantiation, view maps, the raising of exceptions, and the
  collector's barriers, log, cards and marking; a ninth took the rest of
  the collector, serialization, the library's C, printing and the
  tracebacks, with four probe programs for what the reading suspected
  (§2.22 to §2.25).
- **Static sweeps across all 546 `.quest` files** for Quest-specific traps
  (right-associative operator precedence, infix `mod`, string identity `is`,
  `minInt` negation) and idiom/complexity metrics (§5, §7).
- **Differential testing.** Fifty-two programs written to stress what the
  reading suggested was weak, now `tests/differential/`, each run by
  `tools/differential` (docs/testing.md §2.11) in twelve modes: both
  tree-walking interpreters, the IR interpreter at two stages, the JIT,
  arm64 ahead of time, C, ssac, WebAssembly, a whole-program build, and the
  REPL compiled and interpreted; those with a module in mixed-backend
  builds too. No mode is the reference: the modes are grouped by what they
  print. They cover: aliasing across calls in loops, exceptions with
  mutable state, bounds checks at their edges, generic code at each scalar
  class, arithmetic and branches at their limits, top-level globals, local
  recursion, functions in shared data across a module, stores of a
  subtype's value into a supertype's location, bounded abstract types used
  at their bounds, identity, the order of evaluation, adapters of every
  kind, exported `var`s of each type, functions held in `var`s, equal
  recursive types written four ways, shadowing after a closure is made,
  Reals and Ints at their zeros and limits, and, in a dozen programs,
  Quest's higher-order types (below).
- **Higher-order types and kinds,** which the tree's own tests and code
  hardly use. Programs modelled on what such type systems are used for
  elsewhere: type classes as dictionaries over an operator (functors and
  monads for lists, options, arrays, the identity, a composition, a state
  transformer by partial application); the fixed point of a functor and
  its fold; type-level numerals (`Twice(Thrice(Box))`); heterogeneous lists
  of nested pairs; Church numerals, booleans, pairs and lists, instantiated
  at their own types; operators with bounded parameters, and bounds that
  name earlier parameters; packages whose type component is an operator,
  chosen at run time; operators of operators of operators; a module's
  abstract operators, each held another way, used by code generic in an
  operator on both sides of the interface; values of an application seen
  at a supertype's through generic code. Every one type-checks as written
  and, but for §2.10 and §2.19, runs alike in every mode.
- **Soundness probes.** Ten files of phrases that must be refused
  (a hundred and sixty in all, twenty-three of them of kinds and
  operators: an operator where a type is wanted and the reverse, arity,
  bounds on operators'
  parameters, an unknown operator's variance, two operator parameters or
  two packages' components taken for each other, rank-2 arguments,
  compositions and numerals of the wrong shape; the rest: `var`
  components and fields, arrays, `var` and `out` parameters and arguments,
  options, exceptions, bounds, recursive types, joins, assignments to what
  is immutable, captures, exhaustiveness, constructors, path types that
  outlive or are taken for one another, names bound twice, operators
  written where types of values are wanted). The type checker refused all
  but §2.5, the duplicates of §2.6, the four escapes of §2.8, and the
  annotations of §2.21; §2.7 and §2.14 are the other holes known.
  Four things it refused that a reader coming from such languages might
  expect are in §6.1.

| Area | Lines | How it was reviewed |
|---|--:|---|
| `ssa/passes`: every pass but `interrupts` | 7,900 | read line by line |
| `ssa/nodes`, `runtimeFunctions`, `barriers`; all of `ssa/build` | 6,200 | read line by line |
| `codegen/arm64` select, encode, peephole, target; codegen's frame code | 3,100 | read line by line |
| `codegen/machine` regalloc and machine | 2,100 | read line by line |
| `ir`: lower, represent, describe, thunks, simplify, contify, inline, specialize, closure, unbox, slots, clone, opened; walk's analyses | 13,200 | read line by line |
| `repr` layout, shapes, genericLayout | 1,750 | read line by line |
| `types/subtyping` | 800 | read line by line |
| `codegen/c/ssac` in part, `modules/elaboration` in part | 800 | read |
| `typechecker/control` and `bindings` in part | 300 | read for style |
| `lib/collections` hashMap, vector and deque; `lib/util` sort, rational and maybe | 1,600 | read |
| `interpreter/treewalk` | 1,400 | read line by line |
| `typechecker`: all but `nearMiss` and the printers; `types/kinds` | 6,800 | read line by line |
| `runtime/quest_types.c` (subtyping), `quest_views.c` (all but record dictionaries); `runtime/wasm/core`'s `valIs` and instantiation | 1,700 | read line by line |
| `runtime/quest_gc.c` and `quest_gc.h`, `quest_serialization.c`, `quest_stdlib.c`, `quest_runtime.c`, `quest_os.c`, `quest_print.c`, `quest_exceptions.c` | 8,200 | read line by line |
| `types/canonical`: all but its cache and `mayRecur` | 1,400 | read line by line |
| `interpreter/irinterp`: all but primitives, addresses and tuples | 950 | read line by line |
| `codegen/c/printer`: barriers, primitives, statements, `try` and `volatile` | 700 | read line by line |
| `wasm/codegen`: raises, arrays, primitives, tail calls, accumulation, concatenation, statements | 1,100 | read line by line |
| the type checker's rules, kinds and operators among them | | soundness probes |
| compiled interfaces (`.qi`) against their sources | | differential tests |
| `types/canonical` | | differential tests of equal types |
| every backend's generated code | | differential tests |
| all 546 `.quest` files (`questlang/` and `lib/`) | 134,300 | static sweeps & metrics (§2, §5, §7) |

Still not read: `ssa`'s cfg, blockparams, statics and verifiers; `repr`
staticdata, objectLayout, descriptors and digests; four fifths of
`codegen/c`'s printer, and its declarations; four fifths of `wasm/codegen`
(6,300 lines in one file), and its runtime; `interpreter/irinterp`; the type
rest of `types` (model,
reduce, kinds); `syntax`; `modules`; `build`, `driver`, `jit`, `lsp`,
`format`, `values`; and most of `lib`. The differential tests cover what
these generate only as far as the fifty-two programs go. And the C
runtime, 12,600 lines that every native mode links, is read but for
`quest_runtime.h`'s inline helpers (1,200), `quest_readline.c` and
`quest_code.c`. The interpreters call the same C for the library, so no
differential mode disagrees with another about most of it: §2.22 and
§2.23 are wrong in every mode alike, and were found by reading. The
collector, the tracebacks and the operating system's library had no bug
found in them. What was read
of the C printer and of `wasm/codegen` was right, and both agree with the
SSA's builder on every program; each is still a second and third writing
of what the builder does, with only the tests to hold it to that.

So §2's list is what these methods found, not all there is. The differential
tests agreed everywhere but at §2.1 to §2.11 and §2.15 to §2.19, and on
whether two
string literals of the same text are one string, which
docs/extensions.md leaves unspecified (its account of which mode shares
them is the wrong way round: compiled code shares them, the interpreter
doesn't).

## 2. Bugs

### 2.1. A `var` read as an operand is read too late (wrong code, both compilers)

**Severity: high.** Silent wrong results in every compiled mode: the JIT,
arm64, ssac, C, WebAssembly and whole-program builds, and the bootstrap
compiler's binaries too. Both tree-walking interpreters are right.

Operands are evaluated left to right, but a mutable variable used as an
operand is not read when its turn comes. It is read when the operation
runs, after the operands to its right. If one of those assigns the
variable, in a block or through a call given its address, the earlier
operand sees the new value:

```
let rec bump(var c: Int n: Int): Int = if n > 0 then bump(@c n - 1) else begin c := c + 100 c end end
let rec pair(a: Int b: Int n: Int): Int = if n > 0 then pair(a b n - 1) else {a * 1000} + b end
let f(): String =
    begin
        let var x = 1
        let r1 = x + begin x := 10 x end
        let var y = 1
        let r2 = pair(y bump(@y 2) 2)
        let var z = 1
        let a = array of z begin z := 2 z end z end
        conv.int(r1) <> " " <> conv.int(r2) <> " " <> conv.int(a[0]) <> conv.int(a[1]) <> conv.int(a[2])
    end
```

| | interpreted | compiled |
|---|---|---|
| `x + begin x := 10 x end` | 11 | 20 |
| `pair(y bump(@y 2) 2)` | 1101 | 101101 |
| `array of z begin z := 2 z end z end` | 1, 2, 2 | 2, 2, 2 |
| `record a = m b = begin m := 7 m end c = m end` | 1, 7, 7 | 7, 7, 7 |
| `arr[j] := begin j := 1 99 end` | stores `arr[0]` | stores `arr[1]` |
| `t.v := begin t := other 7 end` | stores into the first tuple | stores into `other` |
| `g(begin g := h 5 end)`, `g` a `var` | calls the old `g` | calls `h` |
| `for i = 1 upto n do n := 3 end`, `n` starting at 5 | 5 passes | 3 passes |

The last is a loop's bound: the comment in `forLoop` says "start and stop
are evaluated once before the loop", and the bound is tested on each pass
against the variable as it then is. A body that sets `n` below the counter
never meets the bound, and the loop runs until the counter wraps. The same
happens at top level, where the variable is a global.

**Cause.** `ir/lower`, `valueForm`: a read of a mutable variable
(`exprDerefCell` of one) returns the variable's own atom
(`copyInto(l va(target) into)`, which copies nothing when `into` is none).
The operation that takes the atom reads the variable where it runs.
`--stop-after run_ir_core` already prints the wrong results, so the IR is
wrong as lowered, and the bootstrap's `ir/lower.py` lowers the same way. A
variable held in a box (one a closure captures, or a phrase unit's slot) is
read by a `tuple_field` into a let, and is right.

**Fix.** Where a mutable variable is read as an operand, bind its value to a
fresh immutable variable there (`let t = x`), in both compilers. The
simplifier keeps such a let (its copy propagation takes only immutable
sources), so the cost is a move where no later operand could write the
variable; lowering can leave the atom as it is when every operand after it
is a constant or a variable.

### 2.3. A call of an exported function `var` calls the function it first held (wrong code)

**Severity: high.** Wrong output in every compiled mode. An interface may
declare a `var` (docs/modules.md), and one of function type, called through
its module, calls the function the module's initializer left in it,
whatever has been stored since:

```
interface Steps export
    var step: All(x: Real) Real
    half(x: Real): Real
end
module steps : Steps import real : RealOp export
    let half(x: Real): Real = x // 2.0
    let var step: All(x: Real) Real = half
end
```

```
import steps : Steps
say(conv.real(steps.step(1.0)))
steps.step := fun(x: Real): Real x ++ 100.0
say(conv.real(steps.step(1.0)))
let f = steps.step
say(conv.real(f(1.0)))
```

| | prints |
|---|---|
| both interpreters | `0.5 101.0 101.0` |
| JIT, arm64, C, ssac, mixed builds | `0.5 0.5 101.0` |
| WebAssembly | fails to link: ``unknown import: `steps::step` has not been defined`` |

A polymorphic one is the same (`vars.poly(:Int)(4)` after
`vars.poly := ...`). The value read rather than called (`let f = steps.step`,
or passed as an argument) is right, and so are exported `var`s of every
other type tried (Real, Bool, Char, String, a record, an option, an array),
read, assigned, and passed by `@`, in every mode. The JIT got a second
program of the same kind right, where the `var` first held a `fun`
expression rather than a named function; why wasn't looked into.
tests/source/modules/exported_vars.quest has an Int `var` only.

**Cause.** `ir/lower`, `calleeOf` (line 756). Any callee written `m.field`
becomes a call of the module's member, which the backends make a direct
call of the member's exported entry point: the function bound when the
initializer ended. `select` (line 971), which lowers the same expression
as a value, tests `isVarField(target.type field)` first and reads the
module record's field; `calleeOf` has no such test. Calls and type
applications both go through it.

**Fix.** In `calleeOf`, a member that is a `var` field takes the path of
any other expression (`value(l func none)`), and so is read by `select`.
`ir/thunks`' `knownMember` and `ssa/build/unit`'s exported entry points
both assume a member of function type never changes; each should skip a
`var` member, or say why it need not.

### 2.4. A closure sees a later binding that shadows a variable it names (wrong result, both interpreters)

**Severity: high**, since the interpreter is what the tests and this review
compare the compilers with. A closure that names a variable of an enclosing
scope, made in a block before a `let` of the same name, reads the new
binding in both interpreters. Compiled code reads the one in scope where
the closure was written, which is right:

```
let x = 1
let inBlock(): Int =
    begin
        let g() = x
        let x = 2
        g() + {x * 10}
    end
let ofParam(y: Int): Int = begin let g() = y let y = 50 g() + y end
let inTuple(): Int =
    begin
        let t = tuple let f = fun(): Int x let x = 7 end
        t.f() + {t.x * 10}
    end
```

| | `inBlock()` | `ofParam(3)` | `inTuple()` |
|---|---|---|---|
| JIT, arm64, C, WebAssembly, whole-program | 21 | 53 | 71 |
| `quest --no-jit`, `questboot` | 22 | 100 | 77 |

The same happens in a loop's body, a case's arm and a try's body.

**Cause.** `interpreter/treewalk`, `evalScopedBinding`. A frame maps names
to values, and a closure keeps the frame it was made in. A binding gets a
frame of its own only when its name is already bound in that same frame
(`declaresName`), which is the case its comment describes
(`let x = 1  let g() = x  let x = 2`). When the earlier `x` is in an
enclosing frame, the new one is added to the frame `g` holds, and `g`
finds it first. `evalTuple` adds each label to one frame in the same way.

**Fix.** Give a binding its own frame whenever its name is bound in any
enclosing frame (a `lookup` that doesn't load modules), or resolve
variables by symbol rather than by name. The type checker knows when a
binding shadows, and could mark the binding.

### 2.5. A recursive value may read itself before it is bound (both compilers)

**Severity: medium.** The C backend prints an uninitialized word; every
other mode fails, each in its own way. docs/type-system.md §6.10 says a
`let rec` of a value must be a constructor or an abstraction. The type
checker doesn't enforce it, and a constructor's components can read the
variable anyway:

```
let rec c: Int = c + 1
let rec t: Tuple x: Int y: Int end = tuple let x = 1 let y = t.x + 1 end
```

| | |
|---|---|
| `quest compile --backend c` | prints `70368744213048` for `c`, and the like for `t.y` |
| both interpreters | `error: Undefined runtime symbol 'c'` |
| JIT, whole-program | `ssa: unsupported: a use of variable c (12), which nothing binds` |
| WebAssembly | `wasm: unsupported: the variable c, which has no value here` |

**Fix.** In the type checker: a recursive value's own name, and its
group's, may appear only inside a function in its right-hand side, and
the right-hand side must be a constructor or a function.

### 2.6. A name bound twice in one construct is accepted (wrong code, both compilers)

**Severity: high.** The type checker refuses a variant type with a tag
twice, and a `let ... and` group with a name twice. It accepts every other
duplicate tried, and the modes then disagree about what the program means:

```
let rec mk5(n: Int): Record a: Int a: Int b: Int end =
    if n > 0 then mk5(n - 1) else record a = 1 a = 2 b = 3 end end
let rec mk6(n: Int): Tuple a: Int a: Int end =
    if n > 0 then mk6(n - 1) else tuple let a = 1 let a = 2 end end
Def D7 = Option a a b end
```

| | `r5.a`, `r5.b` | `t6.a` | `ordinal(option a of D7 end)` |
|---|---|---|---|
| both tree-walking interpreters | `2 3` | `2` | `0` |
| the IR interpreter | `2 3` | `1` | `1` |
| JIT, arm64 | `0 3` | `1` | `1` |
| C | does not compile: `duplicate member 'qf_a'` | | |
| WebAssembly | an invalid module: `type mismatch: expected i32, found eqref` | | |

Also accepted, with every mode agreeing on the last binding: a function's
parameter (`d3(x: Int x: Int)`), a type parameter (`d4(A::TYPE A::TYPE)`),
an operator's parameter (`Def D11(X::TYPE X::TYPE) = X`), and an auto
type's component. A record literal checked against a record type
(`let r: Record a: Int end = record a = f() a = g() end`) never evaluates
the first `a`'s value, in any mode.
`tests/differential/duplicate_names.quest` has all of these.

**Cause.** No check. `typechecker/aggregates`, `elaborateRecord`, says so:
"if a name appears more than once, the last binding wins", for the
fields the expected type names, and then appends every binding the
expected type doesn't name, duplicates included. `checks.checkDistinctNames`
exists and is called for simultaneous declarations only.

**Fix.** Call it for a record's fields (in a literal and in a type), a
tuple's labels, an option type's cases, an auto type's components, and
the parameter lists of functions, types and operators. A tuple's labels
are the one case to decide: a later label is in scope for later
components as a later `let` is, so a duplicate could be read as
shadowing, but then `t.a` must mean one of them in every mode.

### 2.7. The REPL redefines a package's slot under values of its type (type-system soundness)

**Severity: medium.** At an interactive top level a `let` of a name whose
earlier binding has an equal type takes over its slot, so that functions
defined earlier see the new value (docs/type-system.md §6.10). A package
(a tuple with a type component) is such a value, and types rooted at it
(`k.C`) then name another type than they did:

```
>> let k = asList
>> let x = k.add(:Int)(k.add(:Int)(k.add(:Int)(k.empty(:Int) 1) 2) 99)
>> let count(c: k.C(Int)): Int = k.count(:Int)(c)
>> say(conv.int(count(x)))
3
>> let k = asStack
>> say(conv.int(count(x)))
```

`count` was checked against the first `k`, and `x` is a list. After the
redefinition `count` reads the slot, finds `asStack`, and counts a list as
a stack: the JIT prints `99` (the list's head, read as a stack's size),
and the interpreter stops with `Cannot select field 'used' from Option`.
In a file the second `k` shadows the first and both lines print 3.
`tests/differential/redefined_package.quest`.

A module declared again at the REPL does the same. (An earlier version of
this section said it was sound; the test behind that was void, its
modules having failed to compile.)

```
>> interface Box export T::TYPE make(n: Int): T show(t: T): String end
>> module box : Box export Let T = Int ... end
>> let held = box.make(41)
>> module box : Box export Let T = String ... let show(t: T): String = t <> "!" end
>> say(box.show(held))
```

`held` keeps the type `box.T`, which now names the second module's type,
and the call is accepted. The interpreter stops with `Operator '<>'
requires String operands, got Int and String`; the JIT's REPL prints
nothing more. An auto value made at the first `box.T` and inspected
`when box.T` after the redefinition matches as well, since the runtime
compares abstract types by their names (`runtime/quest_types.c`, the
opaque case of `quest_subtype_in`).

**Cause.** `typechecker/bindings`, `declareLet`: the slot is reused when
the types are equal and the `var`-ness is the same. `Collection` equals
`Collection`; that types have been rooted at the old value is not asked.

**Fix.** A binding whose type has type components (or contains one, in a
tuple or record) is never redefined in place: it shadows, as a binding of
another type does, with the same warning. A module declared again is a new
module, whose abstract types are not the old one's: bindings whose types
name the old ones keep them, under a name that can no longer be written,
or go, as the bindings of a failed input do.

### 2.8. A type can outlive what binds it, four ways (type-system soundness, both compilers)

**Severity: high.** A path type `k.C` names the type component of the
package bound to `k`, and is sound while `k` is one value. The checker
refuses a block, function or branch whose type is rooted at one of its own
variables (`escape.checkNoEscapingPathTypes`), and thirteen direct
attempts were refused. Three indirect ones are not. Each lets two values
made by different packages share one type, and code then reads one
representation as the other: with a list and a counted pair,
`b.count(a.value)` prints `0` under the JIT and C, `5` under WebAssembly,
and stops both interpreters with
`Cannot select field 'count' from Option`.

- **Past a shadowing binding.**

  ```
  let f(n: Int) =
      begin
          let k = pick(n)
          let made = tuple let value = k.single(:Int)(99)
                           let count = fun(c: k.C(Int)): Int k.count(:Int)(c) end
          let k = 0
          made
      end
  ```

  `typechecker/control`, `elaborateBlock`, takes the block's variables from
  `blockScope.values`, a map by name. The second `k` has replaced the
  first in it, so `made`'s type, rooted at the first, is not seen to
  escape. `bindings.valueIds` reads a function's scope the same way.
- **Through an inferred type argument.** `id(begin let k = pick(n) ... end)`:
  the escape check runs only where no type is expected. As the argument of
  a generic call the block is checked against the call's metavariable,
  which is then solved to the path type, and the call's result has it.
  A case's arm is the same.
- **In a parameter's type.**
  `fun(m: Collection cell: Tuple var v: Opt(m.C(Int)) end): Int ...` is
  accepted: `bindings.declareFunParams` declares each parameter before
  elaborating the next one's annotation, and the escape check looks at the
  result's type alone. (`let rec` refuses the same signature, since
  `annotatedParams` declares none: `Undefined identifier 'm' in type
  path`.) The function's type then names a parameter no caller sees, and
  `twice(T::TYPE)(g: All(m: Collection cell: Tuple var v: Opt(T) end) Int)`
  infers `T` to be it and passes one cell with two packages.

The fourth is of type parameters, not packages:

- **An inferred type argument may be a parameter bound inside the
  argument's own type.**

  ```
  let weird(A::TYPE)(f: All(X::POWER(Named)) All(x: X)
          Tuple v: A show: All(a: A) String end): String = ...
  weird(fun(X::POWER(Named))(x: X): Tuple v: X show: All(a: X) String end
      tuple let v = x let show = fun(a: X): String a.name end)
  ```

  `weird`'s parameter must give one type `A` whatever `X` is, and its body
  rightly passes one call's `v` to another's `show`. The function passed
  gives `X` itself. Comparing the two All types renames both sides'
  quantifiers to one fresh variable, and the metavariable for `A`, met
  under it, is solved to that variable: a metavariable has no record of
  the binders it was made outside (`typechecker/application`,
  `inferredTypeApp`; `types/subtyping`). Written out, `weird(:Int)(...)` is
  refused. Accepted, `show` at one record type reads the other's value:
  the interpreters print `one two one`, every native mode prints nothing
  (the program dies), and WebAssembly traps in `viewRecordField`.

`tests/differential/escaping_path_type.quest`,
`dependent_parameter_type.quest` and `extruded_type_parameter.quest`.

**Fix.** Collect a scope's variables by symbol, including those a later
binding shadowed; run the escape check on the solved type of every block,
arm and function result, expected or not, when the expected type held a
metavariable; and refuse a parameter's type that is rooted at an earlier
parameter, as a result's is refused. For the fourth, a metavariable
records how many binders enclose the call it was made for, and may not be
solved to a type with a variable bound inside them.

### 2.9. Compiled `inspect` does not match a curried `All` type with its uncurried equal (wrong result)

**Severity: medium.** `All(A::TYPE) All(B::TYPE) T` and `All(A::TYPE B::TYPE) T`
are one type (docs/type-system.md §3.1 and §6.4), and the checker treats
them so. At run time compiled code does not:

```
Def Curried = All(A::TYPE) All(B::TYPE) All(x: A y: B) A
Def Uncurried = All(A::TYPE B::TYPE) All(x: A y: B) A
inspect a when Uncurried with x then "uncurried" else "other" end
```

With `a` made as `auto :Curried with ...`, the interpreters and the IR
interpreter answer `uncurried`; the JIT, arm64, C, ssac, WebAssembly, a
whole-program build and the compiled REPL answer `other`. A renamed
parameter, an unrolled recursive type, reordered cases and fields, and an
operator's application all match in every mode
(`tests/differential/inspect_equal_types.quest`).

**Cause.** `types/canonical`, `canonicalNode`: an All type is a node whose
shape is the count of its own quantifiers (`sAll with count`), so the
curried type is a one-quantifier node over another and the uncurried one
a two-quantifier node. Their canonical forms differ, and descriptors are
made from canonical forms. `types/subtyping` flattens nested All types
before comparing them (`flattenAll`); the canonical form does not.

**Fix.** Flatten nested All types in `canonicalStructure`. The same should
be asked of type operators (`sOperator with count`:
`Fun(A::TYPE) Fun(B::TYPE) T` and `Fun(A::TYPE B::TYPE) T`), which no
program here told apart.

### 2.10. In code generic in an operator `F`, the run-time type of `F(A)` is not its instance's (wrong result, every backend)

**Severity: medium.** Code generic in a type operator has a descriptor for
`F(A)` wherever a value's type matters at run time. In compiled code that
descriptor is never the type `F` gives at `A`:

```
Def Id(X::TYPE) = X
let rec same(F::ALL(A::TYPE) TYPE A::TYPE)(p: F(A) q: F(A) n: Int): Bool =
    if n > 0 then same(:F :A)(p q n - 1) else p is q end
let rec wrap(F::ALL(A::TYPE) TYPE A::TYPE)(x: F(A) n: Int): Any =
    if n > 0 then wrap(:F :A)(x n - 1) else auto :F(A) with let value = x end end
```

| | interpreters | JIT, arm64, C | WebAssembly |
|---|---|---|---|
| `same(:Id :Real)(1.5 1.5)` | true | true | false |
| `same(:Id :Real)(0.0 ~0.0)` | true | false | false |
| `same(:Opt :Real)` of two `none`s | true | true | false |
| `inspect wrap(:Id :Real)(1.5) when Real ...` | matches | `other` | `other` |
| `inspect wrap(:Box :Int)(...) when Box(Int) ...` | matches | `other` | `other` |

The same code over a plain type parameter (`T::TYPE`) is right in every
mode. `tests/differential/operator_identity.quest`.

**Cause.** A descriptor has a kind for each form of type of values, and
none for an operator or its application: `F(A)` with `F` a type parameter
is described as an opaque type and is not reduced when `F`'s descriptor
arrives (`runtime/quest_views.c`, `quest_identity_type`; the WebAssembly
core's `identityType` mirrors it exactly, and its `valIs` is
`quest_val_is` line for line). The native modes answer `is` rightly only
where equal values have equal bits, which unboxed Reals mostly do and
the two zeros don't; WebAssembly boxes Reals and is wrong for all of
them. `inspect` compares the descriptors themselves and fails everywhere.

**Fix.** Either an operator's descriptor and an application that reduces
when instantiated, or, in `ir/describe`, no template for a type whose
constructor is a type parameter: a function generic in an operator would
then be given, with `F`, the descriptors of the applications it uses.

### 2.11. An interface's `f(A::TYPE)(): T` means three things

**Severity: medium.** A signature with type parameters and an empty
parameter list is read differently by each path, and a module that
exports one cannot be both compiled and imported:

```
interface Sig export
    T::ALL(A::TYPE) TYPE
    empty(A::TYPE)(): T(A)
end
module sig : Sig export
    Let T = Fun(A::TYPE) Array(A)
    let empty(A::TYPE)(): T(A) = array of :A end
end
```

| | `sig.empty(:Real)()` in an importer |
|---|---|
| `quest --no-jit`, the IR interpreter | runs: `empty` is `All(A::TYPE) All() T(A)` |
| JIT, arm64, C, ssac, WebAssembly | ``Cannot invoke non-function type 'sig.T(Real)'`` |
| `questboot`, `--whole-program` | the module is refused: its `empty` "is not a subtype of interface signature `All(A :: TYPE) ...`" |

A signature with value parameters, or with none of either kind
(`zero(): Int`), is read alike everywhere, and so is the rest of what
`tests/differential/interfaceSignatures` exports: kinds of every form,
bounds naming earlier parameters, curried polymorphic values.

**Cause.** One, for all three. The parser makes the signature the type
`All(A::TYPE) All() T(A)` in both compilers, and elaborating that keeps the
empty list. `modules/artifacts/interfacecompiler` (line 198) writes a
polymorphic function's type to the `.qi` file with its quantifiers and
parameters in one list, `All(A::TYPE t: T(A)) Int`. With no parameters
that is `All(A::TYPE ) T(A)`, which reads back as a polymorphic value that
is no function. Whoever reads the interface from its `.qi` sees that: an
importer in a compiled build, and the bootstrap and the whole-program
build when they check the module against its interface. The interpreter
reads the source.

**Fix.** Write `All(A::TYPE) All() T(A)` when the function has no
parameters, in both compilers' writers.

### 2.16. A bounded abstract option can't be used at its bound

**Severity: medium.** A compile failure, in every compiled mode. A value of
a module's abstract type bounded by an option type, used where the bound
itself is expected, stops the compiler with an internal error at the start
of the file:

```
interface Oview export
    O::POWER(Option a b with x: Int end end)
    make(i: Int): O
end
module oview : Oview export
    Let O = Option b with x: Int y: Int end end
    let make(i: Int): O = option b of O with let x = i let y = i * 10 end
end
```

```
import oview : Oview
Def Bound = Option a b with x: Int end end
let up: Bound = oview.make(3)
```

```
a.quest:1:1: error: converting a value of type oview.O (QOption_a_b_QTuple_Int_end *) to Bound (QOption_a_b_QTuple_Int_end *)
```

The interpreter runs it. The same use of an abstract type bounded by a
record, a variant or a tuple compiles and runs right in every mode.

**Cause.** `ir/represent`, `viewPlan`. The two option types are equal once
the bound is resolved, so the branch for unequal options doesn't apply, and
the branch for equal ones excludes a value held at its bound
(`not(boundedView(ss) orif boundedView(ts))`). Nothing else takes options,
and the plan falls through to `unsupported`.

**Fix.** Let the second option branch take equal types when either side is
held at its bound, which gives the view (a proxy) the comment there
describes.

### 2.17. A function converted inside a generic function by a type naming its parameter is refused

**Severity: medium.** A compile failure of a legal module, in every
compiled backend:

```
module gen : Gen export
    let f(T::TYPE)(g: All(r: Record a: T b: Int end) Int v: T): Int =
        begin
            let h: All(r: Record a: T b: Int c: Int end) Int = g
            call(h v 2)
        end
end
```

```
gen.mod.quest:1:1: error: C code generation: a thunk converts by the descriptor of 'Record a: T b: Int end', which mentions the type parameter T of the function it is made in, whose descriptor it is not passed
```

A result does the same (`All(v: T) Record a: T b: Int end` seen as
`All(v: T) Record a: T end`). The interpreter runs both. Written in a
program file rather than a module, `quest compile` builds it, since the
generic function is specialized or inlined and the conversion goes away,
but the JIT refuses it (`the JIT cannot compile this input`). It is not
among docs/tasklist.md's known gaps.

**Cause.** `ir/describe`, `thunk` and `checkAvailable`. An adapter is given
descriptors for its target type's own type parameters and no others; the
enclosing function's are marked unavailable inside it, and a plan that
needs one raises. A type application's thunk already captures the
enclosing descriptors it needs (`ir/thunks`, `typeAppThunk`'s captured
parameters); an adapter has no captures but the closure it adapts.

**Fix.** Give an adapter the enclosing descriptors its plans name, as
captures. Until then the refusal should be an ordinary diagnostic at the
conversion, not at line 1, and shouldn't say "C code generation" under
every backend.

### 2.18. Two tuple types can spell one tag

**Severity: low.** A compiler exception, on a program contrived to show it:

```
Def Rec L1 = Option A with x: Int t: L1 end B end
Def Rec L2 = Option A with x: Int t: L2 end B Int end
Def P = Tuple l: L1 n: Int end
Def Q = Tuple l: L2 end
```

A program that makes a `P` and a `Q` stops the JIT, the C backend and a
whole-program build with

```
Exception: mismatch with "two layouts named QTuple_Rec0_QOption_A_QTuple_Int_Self0_end_B_Int"
  in questlang/repr/objectlayout.register
```

The interpreter and WebAssembly run it.

**Cause.** `repr/layout`, `elementTag`. A tag nested in another's is closed
with `_end` when it begins `QTuple_`, `QRecord_`, `QVariant_`, `QOption_` or
`Auto_`, so that what follows can't be read as part of it. A recursive
type's tag begins `Rec0_` or `RecGroup`, and isn't closed: `L1` followed by
`Int` spells what `L2`, whose last case is named `Int`, spells alone.
`objectLayout.register` caught it because both types are in one unit. In
two units nothing compares them, and each would define the tag's symbols
its own way; that wasn't tried.

**Fix.** Close a recursive type's tag too. `Ref_` and `QArray_` take one
component and need no closing, which a comment should say.

### 2.19. Values and locations of type `Ok`

**Severity: low.** Two refusals of legal programs, in
`tests/differential/ok_locations.quest`:

- **`is` on two `Ok` values** (`id(ok 2) is ok`) stops the JIT, arm64, ssac
  and a whole-program build with `ssa: unsupported: is of a value of void`.
  The C backend writes `QVal == QVal`, which is not C. The interpreters and
  WebAssembly answer true. In code generic in the type, where `Ok` is a
  word, every mode answers true.
- **The address of an `Ok` variable** (`let var a = ok  set(@a 2)`) fails
  in the C backend alone: `declareLocals` declares no variable of type
  `Ok`, and `opAddrVar` writes `&l_a` all the same.

### 2.21. Differences that may be intended

- **Recursion depth (implementation limitation).** The interpreter raises
  `runtime.stackOverflow` at a depth under 5,000 where compiled code runs
  200,000 deep. Documented in `docs/exceptions.md` §6 as an implementation
  limitation of each execution engine's call stack, not a language difference.
- **The REPL's echo** writes a value of an operator's application
  (`let k1: K(String Int) = ...`) as its tuple under the JIT and as
  `<hidden>` interpreted, and an auto value's function type as
  `Fun(: Int) Int` under the JIT and `Fun(n: Int) Int` interpreted.
- **The IR interpreter at the described stage** stops with
  `descriptor variable 'descriptor_A' describes no type here`
  (`interpreter/irinterp`, `described`) where a module's generic function
  is called with the program's operator
  (`tests/differential/abstractOperators`). Every backend runs it, and so
  does the same interpreter on the IR as lowered: the gap is the
  interpreter's. `runUnit` runs the program's unit from its IR and every
  imported module in the tree-walking interpreter
  (`treewalk.loadModuleForInterpreter`), whose type application
  (`exprTypeApp`) knows its own closures alone: one of the IR interpreter's,
  a builtin to it, is returned as it was, and runs without its type
  arguments. So a `run_ir_*` phase tests the IR of the program's unit only,
  whatever modules it imports.
- **An operator written where a type of values is wanted** is accepted in a
  parameter's annotation (`x: List`, `x: Array(List)`, `x: Pair(Int)`) and a
  `let`'s (`Array(Pair(Int))`). `typechecker/elaboratetypes` checks a tuple
  signature's fields and `Exception`'s argument to have kind TYPE, and
  nothing else it elaborates; a `Def` is checked as a whole by its
  declaration, which reports the error at line 1, column 1. No value has
  such a type, and nothing wrong was made to follow.
- **Kind errors at line 1, column 1.** `types/kinds`' `kindError` fails at
  offset 0, so an error its caller doesn't locate again (a `Def`'s, above)
  points at the start of the file.
- **The runtime's subtyping keeps the checker's holes.**
  `runtime/quest_types.c`'s `quest_subtype_in`, which `inspect` and dynamic
  values use, compares as `types/subtyping` does, and so also lets a
  variant with an immutable case pass for one whose case is `var` (§2.14),
  and tells a curried All type from its uncurried equal (§2.9).
- **`x.y.A`, a type component of a component.** `elaborateProjection` asks
  that `x` be immutable and not that `y` be. No value can be given such a
  type today, since a type-dependent member is selected from an
  identifier alone.
- **In the REPL, `and` on the line after a complete `let rec`** is an error,
  where a file continues the group.
- **A function checked against a polymorphic type takes that type's
  parameters' names** when it writes none of its own
  (`typechecker/bindings`, `checkPolymorphicFun`; documented there). So
  with `Def T = Int`, `let f: All(T::TYPE) All(x: T) Int = fun(x: T): Int 7`
  is accepted, its `T` being the quantifier's, and the same function at
  `All(U::TYPE) All(x: U) Int`, an equal type, is refused, its `T` being
  Int. What a function's annotation means depends on how a type written
  elsewhere names its bound variables. Nothing unsound follows, since the
  body is checked under the binding chosen.
- **Two path types that print alike.** A value of an earlier `k`'s
  component given to a later `k` is refused, rightly, as
  "`k.C(Int)` is not a subtype of expected type `k.C(Int)`". The message
  should say that the two `k`s are different bindings.

### 2.22. The substring primitives take a start near 2^63 (wild read or write, every mode)

**Severity: medium.** Seven of the runtime's primitives check a range as
`start + len > s->length`, which overflows:

```
let big = 9223372036854775807
string.getSub("abcdef" big 1)                   (* a string of one byte from elsewhere *)
string.equalSub("abcdef" big 1 "abcdef" 0 1)    (* false *)
writer.putSubString(writer.output "abcdef" big 1)   (* writes that byte *)
```

Each should raise (`string.error`, `writer.error`), and each reads one byte
at `s->data + 2^63 - 1`, which happens to be mapped; another start is a
fault. `string.setSub` and `reader.getSubString` write there. The
interpreters call the same C, so every mode does it.

**Cause.** `runtime/quest_runtime.c`: `quest_string_get_sub`,
`quest_string_set_sub`, `quest_string_cat_sub`, `quest_string_equal_sub`,
`quest_string_precedes_sub`; `runtime/quest_stdlib.c`:
`quest_writer_put_substring`, `quest_reader_get_substring`.
`quest_sb_append_sub` has it right: `start > s->length - size`.

**Fix.** Write the other six as `quest_sb_append_sub` does.

### 2.23. `reader.getSubString` writes into a string literal; `arrayOp.new` of 2^61 elements is eight bytes (every mode)

**Severity: medium.** Two more of the library's C, wrong in every mode.

```
let lit(): String = "hello"
reader.getSubString(r lit() 0 3)    (* r reads a file holding XYZ *)
lit()                               (* "XYZlo", from now on *)
```

`string.setChar` and `string.setSub` refuse a literal
(`quest_is_readonly`); `quest_reader_get_substring` does not ask. It also
takes the reader's peeked character before a short read raises.

```
let a = arrayOp.new(:Int 2305843009213693952 0)
a[5000000] := 7
```

The JIT prints the size and stores 40 MB past an allocation of eight
bytes; the interpreter dies of a segmentation fault with no message.
`quest_array_new` computes `sizeof(QArray) + (size_t)len * sizeof(QVal)`,
which wraps for a length of 2^61 or more. A length that does not wrap but
cannot be had ends with `out of memory: the heap's reserve is used up`,
which is right.

**Fix.** The read-only test in `quest_reader_get_substring`; in
`quest_array_new`, `arrayOp.error` (or the out-of-memory exit) for a
length over the reserve's words.

### 2.24. `dynamic.intern` reads documents the interpreter refuses, and one ends the program (compiled)

**Severity: medium.** A serialized value is read from a file anyone may
have written. With the document `{"quest":1,"types":[],"type":"Int","value":V}`:

| `V` | interpreter | compiled |
|---|---|---|
| `1-2` | `dynamic.error` | 1 |
| `012` | `dynamic.error` | 12 |
| `1+2` | `dynamic.error` | 1 |
| `99999999999999999999` | 9223372036854775807 | 9223372036854775807 |

and with `"types":[{"abstract":"m.T","rep":0}],"type":0` the interpreter
raises `dynamic.error` and compiled code ends with an uncaught
`runtime.stackOverflow`.

**Cause.** `runtime/quest_serialization.c`. `quest_parse_json_number`
gathers every character of `0-9+-.eE` and asks only that `strtoll` or
`strtod` took one of them: the rest is dropped, and an overflow's `ERANGE`
is not read (the interpreter has the last fault too). `quest_read_value`
follows an abstract type to its representation, and a type parameter to
its witness, with nothing to stop a table whose abstract type is its own
representation, or an auto value whose `@type` is a `param` node. Two
more, by reading: `quest_label_name` strips `var ` after the test for a
repeated key, so `{"var a":…,"a":…}` makes a record type with two fields
`a`; and the parser recurses once for each `[`, so a deep enough document
is the same stack overflow.

**Fix.** The number must be consumed whole and in range; an abstract
node's `rep`, and an auto value's witness, must lead to a node that is
neither; names are compared after the label is split.

### 2.25. `dynamic.extern` writes some reals with a digit more than `conv.real` (compiled)

**Severity: low.** docs/dynamic.md has every writer give the same text for
the same value, a real as Python's `repr` gives it. For 2^-1017:

```
conv.real(x)                 7.120236347223045e-307
dynamic.extern, compiled     7.1202363472230444e-307
```

Both read back as `x`. **Cause.** The runtime formats reals twice.
`quest_print.c`'s `quest_format_real` takes the shortest digits that read
back, trying the decimals on either side of the correctly rounded one,
which beside a power of two is the only one of its length that does;
`quest_serialization.c`'s `quest_write_real` tries the correctly rounded
one alone and goes on to 17 digits. **Fix.** `quest_write_real` calls
`quest_format_real` for the digits.

## 3. Fragile code

Right today, by a condition somewhere else that nothing checks.

- **`codegen/arm64/select`, `addConst`.** Its third case, `{0 - n} < 4096`,
  is true of every positive `n` that reaches it, and would emit a `sub` of a
  negative immediate. Both callers test `immediate` first, which keeps such
  an `n` out. The case should say `{n < 0} andif {{0 - n} < 4096}`.
- **`codegen/arm64/encode`, `opCmpImm`, `opCcmpImm`, `opShiftImm`, `opMovImm`.**
  No range check on `opCmpImm` (an immediate of 4,096 or more that isn't a
  multiple of 4,096 overflows into the next field), `opCcmpImm` (`0..31`),
  `opShiftImm` (`0..63`), or the pair forms' offset (`field(n / 8 7)`). `add`
  and `sub` go through `addSubImmediate`, which raises `unencodable`; these
  should validate too. Also `opMovImm` (line 272) computes `{0 - x.imm} - 1`
  (signed negation overflow on `minInt`) instead of `words.notBits`.
- **`ssa/passes/valuenumbers`, `removable`.** `opDiv` and `opRem` have
  `effect = effectPure` and `traps = true`, but `removable(i)` checks only
  `numbered(i)` (`effectPure`), not `not(ssa.info(i.op).traps)`. Masked today
  because divide-by-zero branches precede `opDiv`/`opRem`.
- **`codegen/c/ssac` arithmetic UB.** `opShl` and `opLshr` cast through
  `uint64_t`, but `opAdd`, `opSub`, and `opMul` (lines 181–183) emit plain
  signed `int64_t` arithmetic (C UB when `word.add`/`word.sub`/`word.mul`
  wraps), and `opDiv`/`opRem` emit raw C `/` and `%` (UB on `INT_MIN / -1`).
  The driver compiles with `-fwrapv`, which defines the first three; the
  division is the one that stands, and the flag is what the others rest on.
- **`ssa/passes/escape`, `firstLoadOnly`.** Allows `opLoad` on parameter 0 at
  any offset without requiring `i.imm >= 0`; a stack-allocated closure has no
  GC header word at offset `-8`.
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
- **`codegen/machine/regalloc`, `ordinary`.** A result in memory is written
  to its class's first scratch register, whatever the instruction. One with
  two virtual results of a class, both in memory, would write both there.
  None exists today.
- **`codegen/machine/regalloc`, `homesOf` and `rewrite`.** A move is recorded
  for a piece that starts in a register inside a block. `rewrite` looks moves
  up only at instructions' positions, which are even, so one recorded at an
  odd position (a piece that starts where a coalesced value is defined
  again) is never made. That is right, since the definition writes the
  register, but only by the two functions' agreeing without saying so.
- **`codegen/machine/regalloc`, scratch registers.** `ordinary` takes
  `lowering.scratch[c][used[c]]` with no check that the class has that many.
  arm64 gives three integer ones and no instruction reads more than three
  (`msub`, a store at an index).
- **`codegen/arm64`, `x9`.** It is the first integer scratch register and
  also holds an indirect tail call's target (`select.tailCall`). Nothing
  spills between the move to it and the `br`, which is all that keeps the
  two uses apart.
- **`ssa/build/aggregates`, `fieldIndex`.** A field name that isn't found
  gives index 0, the first field, where an internal error would say so.
- **`ssa/passes/loops/hoisting` and proxies.** An option's tag is an
  invariant load behind a test that the pointer is no proxy
  (`objects.optionTag`). Moved before a loop, it runs for a proxy too, and
  reads eight bytes at the tagged, odd address. The value is unused, and the
  bytes are inside the proxy's allocation unless it ends its mapping.
- **`types/subtyping`, the cache and fuel.** `quantified` answers false when
  the proof has too little fuel left, and a proof that fails caches its
  false results for good (`commitProof`). A pair refused only for depth
  inside one deep proof is then refused when asked alone. Results that fuel
  decided shouldn't be recorded.
- **`repr/shapes`, the caches and abstract types' representations.** In a
  whole-program build a type's shape sees through abstract types whose
  representations are registered. `transparent` reads the registrations
  again when their count changes, but `asked` (shapes by type id) and
  `repr/layout`'s per-shape caches keep what they computed under the
  earlier set. That is right only if every representation is registered
  before the first transparent shape is asked for, which nothing checks.
- **`ir/describe`, a stored field's descriptor.** `operation`'s
  `opRecordField` case starts from `fields[0]` and keeps it when no field
  has the name, as `fieldIndex` above does.
- **`codegen/c/printer`, `emit` and `callsFunction`.** Whether a line of C
  may collect, and so whether objects being initialized need a barrier
  before it, is decided by scanning the line's text for an identifier
  before a parenthesis (`sizeof` aside) or `->fn))(`. It errs toward a
  barrier today. A new spelling of a call, through a macro that hides its
  parenthesis or a cast the scan takes for a separator, would drop barriers
  with nothing to notice. The operations that call should say so.
- **`codegen/c/printer`, `volatileVars`.** What `setjmp` requires of a
  function's locals is met by three rules (variables a try's body assigns;
  bases it stores through; every `@x` in a function with a try), each added
  for a miscompilation clang made. A join's parameters assigned in a try's
  body are not among them, and are safe only because nothing can raise
  between the assignment and the jump that leaves.
- **`wasm/codegen`, `f.after`.** A tail call is made when the statement
  after a call returns its result, and for a body's last statement that is
  `f.after`, which each construct must set to none where control doesn't
  fall through (a loop's body, a try's, a let rec's do; a new construct
  must remember to).
- **`runtime/quest_views.c`, `Q_EQUIV_TRAIL_MAX`.** `quest_layout_equiv_rec`
  keeps the pairs it is comparing in a table of 64, and answers "not
  equivalent" when the table is full. For an array or an exception that
  answer is a fatal error (`converting it would copy mutable data`). It
  needs two descriptors of one type, as two units make, nested 65 deep.
  `quest_subtype_in`'s trail grows instead.
- **`runtime/quest_views.c`, `quest_variant_adapt`.** A case the supertype
  lacks is given tag 0, as `fieldIndex` gives field 0.
- **The runtime's trails and a raise.** `quest_reraise` releases every hold
  on collections, and nothing else: the subtyping and equivalence trails'
  lengths are thread-local state it leaves. Nothing raises while one is in
  use today; a comparison that came to raise (or to call Quest code) would
  leave pairs assumed true for every later comparison.
- **Serialization and printing, values that hold themselves.** A cycle is
  cut where it passes a record, a tuple or an array, which
  `quest_serialization.c`'s table of addresses and `quest_print.c`'s
  `quest_print_nesting` hold. An auto value, a variant and an option's
  payload are not entered in either, so a cycle through those alone (an
  auto value whose `var` component holds it, a variant whose `var` case
  does) would recurse until the stack ends. No such value was built here.
  The serializer's table has 1,024 buckets whatever the value's size, and
  the printer's holds 256 aggregates.
- **`runtime/quest_gc.c`, array layouts.** An object's size is read from
  its count (`quest_gc_object_bytes`) each time it is marked or scanned. A
  count stored after a collection could have run, or one that grows,
  leaves lines unmarked under live elements. Every allocator read stores
  the count before it allocates again.
- **`runtime/quest_gc.c`, `quest_gc_mark_word`.** The branch for "the
  object that ends where this one begins" cannot be taken: an object ends
  at the next one's header, never at its first word. The case it names is
  handled above it, by `quest_gc_reaches`.
- **The runtime's handles.** Nothing is finalized: a reader or writer not
  closed keeps its `FILE`, and a process never waited for keeps two
  descriptors and its place on `quest_process_live`. `quest_writer_close`
  drops `fclose`'s result, so a write that fails at the close is lost. A
  path or an argument with a NUL in it is cut there.
- **`runtime/quest_print.c`.** `quest_print_val` builds `" : " <> type` in
  256 bytes, and a longer type is cut. Echo capture and
  `quest_write_exception` assign to `stdout`, which C does not promise
  can be assigned.
- **`runtime/quest_runtime.c`.** `quest_string_cat_sub` and
  `quest_string_conc` fill a buffer and hand it to `quest_string_new`,
  which copies it into another.
- **`ssa/barriers`, values of type `val`.** The check covers a stored `ptr`,
  and a `val` made from one by `toVal`. Any other `val` (a parameter, a
  load, a call's result) may be a pointer too, and is "left to the builder
  to judge": generic code's stores are checked by nothing.
- **`ssa/build/unit`, a module's initialized flag.** It is set before the
  initializer runs. An exception that leaves the initializer leaves the
  module marked initialized with a zeroed record. Initializers run from
  `main` before any handler exists, which is all that makes this safe.
- **`types/subtyping`, assumptions.** `assume` never retracts a pair whose
  proof fails. That is sound only because the prover has no alternatives: a
  failed goal fails the whole proof, and its trail is dropped. A rule that
  tried one way and then another would make it wrong, and a comment should
  say so.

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

### 5.13. Curried vs uncurried polymorphism and minor dead code

- `lib/` uses 320 curried `All(A::TYPE) All(...)` signatures and 0 uncurried
  ones, while `questlang/` uses uncurried `All(A::TYPE x: ...)`. Inside `lib/`
  (`deque`, `sort`, `hashMap`), this forces explicit `:A` type arguments on
  nearly every internal call. Standardizing on uncurried type parameters where
  type arguments are inferred from value arguments (keeping curried for
  constructors like `new(A::TYPE)`) would remove the noise.
- `types/subtyping.mod.quest` (`isNamed`, line 155) is dead code after
  `powerBoundOf` was extended to `typeApp`.

### 5.14. From the third reading

- **`ir/lower` makes a module's record three times:** `addModuleRecord`,
  and the same loop written out in `lowerPhrases`; `lowerModuleFile` adds a
  third walk for exports. One function taking the members would do.
- **`ir/thunks`' `Thunker` has thirteen fields for four separate jobs** (the
  thunk cache; known functions; closures made only to be converted; hoisted
  conversions of globals). Four records, each with the functions that use
  it, would let a reader take one at a time. `adapter`, `lambdaAdapter`,
  `typeAppThunk` and `externalThunk` each build their descriptor parameters
  with the same loop, and each sets a call's descriptors by
  `case called when opCall with c then c.descriptors := ...`, since
  `nodes.call` doesn't take them.
- **`repr/shapes` exports twenty-four constants** (`shapeInt` ...
  `shapePending`) so that callers can write `shapes.kindIs(s shapes.shapeX)`,
  which appears several hundred times. `s.kind?shapeX` says the same without
  the constants.
- **The writer's and reader's types are known by name** in `repr/layout`
  (`"Writer.T" "writer.T"`, three places) and `Word.T` in `repr/shapes`. An
  external type declared in the library would carry its C type itself.
- **`ir/describe` ends with 200 lines that collect the C backend's
  aggregate types** (`unitTypes`), in an order kept "matching the bootstrap
  compiler". It belongs with `codegen/c/declarations`.
- **`ir/describe`'s `arm.converted` is an array of optional strings**
  (`"component"`, `"mentions"`) compared with `eq`: an option of two cases.
- **`ir/clone`'s `copyOp` and `copyStmt` are 380 lines of field-by-field
  copying,** beside `ir/walk`'s `visitOp`, `mapInOp` and the printer, which
  each list every field of every node again. The type checker makes sure
  none is forgotten, which is the good of it; a single description of each
  node's children would still replace four listings.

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

### 6.1. Four refusals in higher-order code

Met while writing §1's programs. None is a bug of the type checker: each
is refused with a message that says why, each has a workaround, and each
follows from docs/type-system.md. They are here because someone who has
used such types elsewhere will try them. The first two are decisions the
specification states; the last two are ones it could say more about.

- **A fixed point needs a constructor** (stated, §3.3: "an abstract type
  operator guards nothing"). `Def Rec Fix(F) = F(Fix(F))` is not
  contractive, since `F` may be the identity. `Tuple layer: F(Fix(F)) end`
  is accepted.
- **A recursive operator is applied to its own parameters only** (stated,
  §3.4). `Def Rec Nested(A) = ... Nested(Two(A)) ...` would be a
  non-regular type, which equi-recursive equality and the canonical forms
  don't handle, so nested datatypes and the polymorphic recursion that
  reads them can't be written. It comes with equi-recursive types and is
  no oversight.
- **A bound can't name the parameter it bounds.** `T::POWER(Ord(T))` is
  `Undefined type 'T'`, so a type whose method takes another of its own
  type (a comparison) can't be asked for by a bound; the ordering is
  passed as a value, `ord: All(x: T) Ord(T)`. This is Cardelli's bounded
  quantification, where a bound is formed before its variable, and
  signatures are telescopes. type-system.md §3.1 now says so; the message
  still reads as an accident of scope where it could name the rule.
- **`Array` is not an operator by itself.** `Functor(Array)` is a syntax
  error (`Expected '(', found ')'`), where `Functor(List)` is fine, since
  the grammar has `Array(Type)` as a form of type and no name `Array` of
  kind `ALL(A::TYPE) TYPE`. One writes `Def Arr(X::TYPE) = Array(X)`
  first. Letting the bare word elaborate as that operator would be a
  small extension, and the only one of the four worth considering.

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
  it; `iter` doesn't check, and would skip or repeat. Also `newWithCapacity`
  is inconsistent across `collections/`: `deque` raises `error` on negative
  capacity while `vector` and `hashMap` clamp silently.
- **`util/sort`:** each of `bisectRight`, `bisectLeft` and `binarySearch` is
  written twice, for an array and for a vector (six loops in all); one over a
  length and a `get` would serve both, inlined, and `sortVector` currently
  copies the entire vector to an array and back. Two edge-case issues:
  `realCompare` (lines 27–34) returns `0` for `NaN` vs any number (violating
  strict weak ordering), and `quickSort` (lines 183–217) recurses on both
  partitions rather than recursing on the smaller half and looping on the
  larger ($O(n)$ worst-case stack depth).
- **`int.abs` and `util/format`:** `lib/int.mod.quest` (line 12) and
  `lib/util/format.mod.quest` (line 300) compute `0 - x` without guarding
  `intOp.minInt`.
- **`arrayOp`** needs the higher-order functions (§5.2).
- **`util/maybe`** needs to be manifest and to have combinators (§5.1).
- **Collections that return a flag** need forms that return `Ok` (§5.4).
- Not read: `realmath`, `bignum`, `json`, `regexp`, `realconv`, `strutil`,
  `format`, `text`, `datetime`, `btree`, `files`, and the rest. `btree`'s
  delete and `realconv`'s rounding are where a reading would start.

## 9. Tests to add

- **§2.1's table** as a run test, in a function and at top level: each row
  is a line of output that every mode must print as the interpreter does.
- **§2.3:** tests/source/modules/exported_vars.quest with a `var` of
  function type and a polymorphic one, each called before and after an
  assignment, from top level and from a function.
- **§2.4:** its program as a run test; it fails in the interpreters today,
  and passes compiled.
- **§2.5:** its two lines as error tests.
- **§2.17 and §2.18:** each section's program as a run test.
- **§2.16 regression:** §2.16's program, with a record, a variant and a tuple
  bound beside the option.
- **Top-level code and module initialization.** The benchmarks and the
  compiler's own build run inside functions, so the loop passes see little
  of the code that runs at top level, where a `var` is a global. §2.2 lived
  there. A group of tests whose loops, tries and calls are at top level and
  in a module's initializers would cover it.
- **The differential harness is built** (`tools/differential`,
  docs/testing.md §2.11), with this review's fifty-two programs and a list
  of the twenty-three that disagree today, each with its section here. Every
  bug of §2 that a program can show has one. What remains is to run it:
  it is not among `tools/check`'s suites, and could be once the list is
  short. §2.1 was found this way within minutes of being suspected, and no
  golden could have shown it: every compiled mode agreed with every
  other. §2.4 is the other side of that: there the compilers were right
  and the interpreters wrong, which is why the harness takes no mode as
  the reference.
- **§2.10, §2.11, §2.19:** `operator_identity`, `emptyParameterSignature` and
  `ok_locations` in `tests/differential`; each also wants a run test once
  fixed.
- **§2.22 to §2.25:** a library test of each primitive at a start of
  2^63 - 1; `reader.getSubString` into a literal; `arrayOp.new` at 2^61;
  a `tests/dynamic` case for each malformed document; an extern of
  2^-1017 beside `conv.real`'s text.
- **§2.8:** an error test for each of the four, beside the escape tests
  there are; **§2.9:** `inspect_equal_types` as a run test.
- **§2.6:** an error test for each construct, once each is refused;
  `duplicate_names` goes then, since nothing of it will compile.
- **§2.7:** REPL transcripts beside `tests/repl`'s redefinition tests,
  with `redefined_package`'s lines and the module's.
- **The error suite has no kinds.** The phrases §1's probes refused
  are in no test. The twenty-three of kinds and operators would be the
  first error tests of their sort.
- **The runtime functions' effects** (§3): a test that runs each function
  under a harness that detects a write or a raise the table denies.
- **The encoder's immediates** (§3): each instruction form at its limits
  against the assembler's bytes.
