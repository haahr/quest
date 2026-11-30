# Functions in shared data: the plan

**Status (2026-11-30).** Stage A is built: steps 1 to 3 and the `Ok` result
as a word are pushed, and `Bool` and `Char` cells as words are built (not
pushed); step 3 stays as it is for now, to be made cheaper later (§9), and
stage B isn't wanted for now:

- **Step 1** (1769c086): functions whose classes agree share data.
- **Step 2** (03eefb60, with 99e47f57): a closure's code takes and returns a
  `Bool` or a `Char` as a word.
- **`Bool` and `Char` cells as words** (ABI 99; not pushed): a location of a
  `Bool` or a `Char` (a `var` or `out` parameter's, a `var(e)` cell's, a
  mutable variable's) is a word, as a slot is, in both compilers, so the cell
  class is gone (the runtime's `quest_cell_class`, the represent passes'
  check) and a generic layout's cell agrees with a native one.
  modules/cell_arrays, an array of functions taking a `var` `Bool` or `Char`
  shared with generic code, runs in every mode and across mixed backends.
- **The `Ok` result as `Q_OK_VAL`** (9c4d47dc, ABI 98): built after step 3,
  though the census (§8) found no adapter that converts only an `Ok`, with
  modules/ok_function_arrays as the case that needs it. Code a closure points
  to returns `Q_OK_VAL`'s word for an `Ok` (the SSA's `passOk`, `result ok`),
  and an `Ok`'s passing class is the word's. Tail calls are kept: the
  tail-call pass takes a call of such code before a return of `Q_OK_VAL` as
  one, and the C printers return the last such call's word (`qv_ok_word`),
  which clang makes a tail call. A call of a C function returning nothing,
  in tail position of a function returning an `Ok`, is no longer one.
- **Added from the census** (158a4267): arm64 drops an adapter whose parts
  are only words boxed or unboxed.
- **Step 3** (c664391f): a closure's code takes and returns a
  `Real` as its bits in a word, built as entries (`<code>_entry`) around
  native code, not §4.3's fall-through entry. Counted against 158a4267 on
  all 46 MLton programs: instructions 1.0009, cycles 1.0046 by geometric
  mean, but zern 1.025 of the instructions and 1.035 to 1.039 of the cycles,
  simple 1.0075 and 1.045 to 1.047, raytrace 1.008 and 1.00 to 1.02 (two or
  three runs each). Over the one percent bar on zern and simple. zern's is
  the entry's call and return on each of its 16.8 M calls of `unop`'s `f`;
  simple's is too large for its 1 M `Real` calls, and its profile shows
  different functions hot, so it may be placement or what is inlined.
  The user's decision (2026-11-30): step 3 stays, and is made cheaper later
  (§9).
- **Step 4:** nothing in the tests, the library, the compiler or the MLton
  programs is refused now but the two error tests that show it, both over
  records (errors/run/record_function_arrays, rejected_layout). Stage B
  isn't built; §9's bootstrap question doesn't arise.
- **Not done:** the error message naming records and variants, and step 8.

This is the follow-up the array-views work (2026-11-28,
c-representation.md §5.1) left for functions. In the native backends, a
closure in shared, mutable data (an array's element, a `var` component, a
cell) can't be used at a type whose signature differs. Such programs get a
compile error instead:

- "Compiled code cannot use an array of type '...' as one of type '...': an
  array is shared ...", from tests/errors/run/function_arrays and
  real_function_arrays;
- the rejection in `generic_layout_copies_mutable_data`, from
  errors/run/rejected_layout.

WebAssembly's closures don't need the restriction (wasm.md §3.1), although the
represent pass applies it there too, so that every backend accepts the same
programs.

The plan has two stages. **Stage A** makes most signatures agree, so that
nothing needs checking: `Bool`, `Char`, `Ok` and `Real` are passed as words
where a closure is called. It lifts all three error tests and §1's example.
**Stage B** adds a class check where a function is read from shared data, for
what stage A leaves: functions over records and variants. Stage B is built
only if stage A's measurements say it is wanted.

§1 is the example and §2 the cause. §3 gives the plan in brief, §4 and §5 its
two stages, §6 the steps in order, and §7 what to measure. §8 records the
checks already made, §9 the choices still open, and §10 the designs
considered and abandoned.

## 1. An example

A module keeps a pipeline of steps over its abstract type, represented by a
`Real`, and a client replaces one of them:

```
interface Steps
export
    T::TYPE
    inject(r: Real): T
    value(x: T): Real
    steps: Array(All(x: T) T)
    run(x: T): T
end

module steps : Steps
export
    Let T = Real
    let inject(r: Real): T = r
    let value(x: T): Real = x
    let square(x: T): T = x ** x
    let addOne(x: T): T = x ++ 1.0
    let steps: Array(All(x: T) T) = array of square addOne end
    let run(x: T): T =
        begin
            let var y = x
            for i = 0 upto {extent steps - 1} do y := steps[i](y) end
            y
        end
end
```

```
import conv : Conv
import steps : Steps
import writer : Writer

let print(s: String): Ok = writer.putString(writer.output s <> "\n")
print(conv.real(steps.value(steps.run(steps.inject(3.0)))))
steps.steps[1] := fun(x: steps.T): steps.T steps.inject(steps.value(x) ++ 0.5)
print(conv.real(steps.value(steps.run(steps.inject(3.0)))))
print(conv.real(steps.value(steps.steps[0](steps.inject(4.0)))))
```

The interpreter (`quest --no-jit`) prints `10.0`, `9.5` and `16.0`. The JIT
and `quest compile` refuse the module:

```
steps.mod.quest:8:37: error: Compiled code cannot use an array of type 'Array(Fun(x: T): T)' as one of type 'Array(Fun(x: steps.T): steps.T)': an array is shared, so its elements can't change form, and these are laid out differently (functions whose signatures differ, or values held at another view)
```

Both directions cross the module boundary through the same array:

- **The module's closures, called by the client.** `square` and `addOne` take
  and return a `Real` in a float register. The client calls `steps.steps[0]`
  at `steps.T`, which it can't see is a `Real`, so it passes and expects a
  `QVal` word.
- **The client's closure, called by the module.** The function stored in
  `steps.steps[1]` is made at `steps.T`, so it takes and returns a `QVal`.
  `run` calls it as a `Real` function.

The plan makes the program print the interpreter's three lines in every
mode, and it becomes a run test beside function_arrays and
real_function_arrays.

## 2. Why functions can't be shared today

An indirect call casts the closure's function pointer to the call site's own
signature (c-representation.md §6.2). A closure made where a parameter is a
`Real`, called where it is a `QVal`, gets that argument in the wrong
register: a float register on one side, a general one on the other.

**Passing classes.** The runtime sorts each parameter and result into a
class (`quest_passing_class` in runtime/quest_views.c), and two signatures
agree when their classes do, place by place
(`quest_fun_signature_equivalent`):

| Class | Types | How it is passed |
|---|---|---|
| word | `Int`, `Word`, pointers, a `QVal`, an `Ok` parameter | a general register |
| real | `Real` | a float register |
| bool, char | `Bool`, `Char` | a general register whose high bits aren't defined |
| record, variant | records, variants | a register pair |
| none | an `Ok` result | not returned at all |

The cell a `var` or `out` parameter points to adds one case: a `Bool` or
`Char` is a byte there, and a `QVal` a word (`quest_cell_class`).

**What is refused is wider than what differs.** `sameSlots` refuses every
pair of unequal function types, without comparing classes: function_arrays
is refused with `T = Int`, though an `Int` and a `QVal` are both words.

**Why adapters don't serve.** The represent pass converts a closure that
changes signature by wrapping it in an adapter (`qa_adapt`). A closure in
shared data can't be wrapped: the other side would see a copy, and a store
into the copy would never reach the original. In the example, wrapping each
element would make a second array, and the client's store would never reach
`run`.

Terms used below:

- **A varying signature** has a parameter or result that isn't of the word
  class.
- **A risky signature** is one a closure of another class may arrive at: it
  varies, or it has a parameter or result of an abstract type or a type
  variable without a bound, which another view may see otherwise. The
  client's `Fun(x: steps.T): steps.T` doesn't vary and is risky. A bounded
  abstract type or type variable has its bound's class in every view (§8), so
  it adds no risk of its own.
- **An invoker** is the uniform entry that exists today, one for each
  monomorphic function type (`quest_invoke_fun_<digest>`, the descriptor's
  `invoke`; c-representation.md §6.4.4). It takes a closure and its arguments
  in their `QVal` forms, in an array, calls the closure at that type's own
  signature, and returns the result's `QVal` form. The runtime's adapters use
  it where two signatures differ.
- **A trampoline** is a closure that converts its arguments, calls another
  closure, and converts the result back, as an adapter does.

## 3. The plan in brief

| | Stage A: signatures that agree | Stage B: class checks |
|---|---|---|
| **What it does** | passes `Bool`, `Char`, `Ok` and `Real` as words where a closure is called, and lets functions whose classes agree share data | records each closure's class in its layout, and checks it where a function is read from shared data at a risky signature |
| **What it lifts** | functions over scalars: function_arrays, real_function_arrays, rejected_layout, §1's example; aggregates of such functions too | functions over records and variants seen abstractly from another view |
| **Every indirect call** | a register move for each `Real` argument and result; nothing otherwise | nothing |
| **Every closure, every array store** | no time; code: a closure entry for each function with a `Real` parameter whose closure is made, and in the C printers a wrapper for each | nothing |
| **A read from shared data** | nothing | two loads and a compare, at risky signatures only |
| **Identity of elements** | kept | kept, but not across a mismatched read that is kept |
| **Adapters** | those that only box or unbox a scalar go | stay |
| **Changes** | the calling convention of closures: both compilers, every backend, the runtime; an ABI version | `QLayout` and static closures; a new plan in the represent pass; an ABI version |

Stage A comes first for three reasons. It needs no checks, since the refusal
that stays is decided at compile time, where both views are known. It
removes most of what stage B would check, predicates and procedures among
them. And its cost falls only on closures that take or return a `Real`.

## 4. Stage A: signatures that agree

### 4.1. Functions whose classes agree share data

`sameSlots` lets two function types agree where their passing classes do,
place by place, and where their function-typed parameters and results agree
in turn. `generic_layout_agrees` and the runtime's `quest_layout_equivalent`
make the same judgement, as `quest_fun_signature_equivalent` does already.
A `var` or `out` parameter agrees where its cell classes do.

This alone admits function_arrays (`T = Int`). It is sound with no check:
every conversion that brings shared data to another view is still judged at
compile time, with both types known, and is refused if any class differs. So
no closure of another class can reach a read, however risky its signature
looks from one side.

It also lets aggregates through: a tuple or option whose function components
agree is cast, where today it is proxied, and an `Array(maybe.T(F))` is
shared.

### 4.2. `Bool`, `Char` and `Ok` as words

A lifted function (`qf_<name>`, what a closure's code pointer points to) takes
a `Bool` or `Char` parameter as a whole word, zero extended, and returns one
so. An `Ok` result is returned as `Q_OK_VAL`. These become the word class:

- **arm64 and the JIT** drop the `narrow` mark on such parameters and
  results (arm64.md §3.3); a function no longer extends them on entry.
- **The C printers** declare them `QBoolSlot` and `QCharSlot`, as slots are,
  and an `Ok` result as a `QVal`.
- **The runtime's operator closures** that return a `Bool` (the comparisons)
  change with them, and `quest_passing_class` gives the word class for all
  three.
- **Exported wrappers** (`qv_<mod>_<fn>`) and the runtime's own functions
  keep their C types. They are called directly, never through a closure.

**Cells.** A `var` or `out` parameter of `Bool` or `Char` points to a word, as
generic code's cells do, so that the cell classes are one as well. A local
whose address is taken is then held as a word, and a slot's address is passed
as it is, as now. No external stands in the way: none of the library's 190
externals takes a `var` or `out` parameter (checked 2026-11-29).

This costs nothing at run time. It admits rejected_layout, whose functions
return a `Bool`, and it retires the adapters that only convert a `Bool`,
`Char` or `Ok`.

### 4.3. `Real` as a word where a closure is called

A `Real` in a `QVal` is its bits (`QVal.r`), so a `Real` passed in a general
register is already in its `QVal` form. At a closure's entry every `Real`
parameter arrives in a general register, numbered with the other words, and
a `Real` result is returned in `x0`. Known calls keep the float registers.

A function has one entry today, so this needs a second where a `Real` is
involved:

- **arm64 and the JIT.** A function with a `Real` parameter whose closure is
  made gets a closure entry before its own: a move from each general register
  to its float register, and of each later word to its own register, falling
  into the direct entry with no branch. Every lifted function that returns a
  `Real` sets `x0` as well as `d0` at each return, whether or not its closure
  is made, which a direct caller ignores: a function whose closure is made may
  tail-call it, and it then returns straight to the closure's caller, which
  reads `x0`. A caller through a closure moves each `Real` argument to a
  general register and the result back.
- **The C printers.** C has no second entry, so a function with a `Real`
  parameter or result gets a wrapper with the word signature, which its
  closure points to. clang inlines the function into it or calls it.
- **The runtime.** The operator closures over reals take words. Invokers and
  adapters, which the compilers generate, follow the same rule. The runtime's
  C code itself calls no closure (checked 2026-11-29): it defines the 22
  operator closures and converts closures through descriptors' `adapt`
  functions, which the compilers generate. A call added to it later must
  follow the rule, or pass a `bool` byte or a `double` in the wrong register
  with no error.
- **Tail calls.** Two calls in tail position of a function returning a
  `Real` are no longer jumps, since what they return leaves `x0` unset or
  `d0` stale: a call through a closure, whose result must be moved to `d0`
  for a direct caller, and a call of a C function returning a `double` (an
  external, or the runtime's), which sets only `d0`. No tail call is
  guaranteed by the language.

**Costs:** a register move for each `Real` argument and result of an indirect
call, a few cycles each; one instruction at each return of a function
returning a `Real`; a few instructions of code for each closure entry. No
allocation and no branch. The adapters that only box or unbox a `Real` go.

This admits real_function_arrays and §1's example with no check at all.
Whether it stays is decided by measuring it (§6, step 3). If it doesn't,
`Real` remains a varying class and falls to stage B.

### 4.4. What stage A leaves refused

Shared data of functions whose signatures differ by a register pair: a record
or a variant in one view where the other has an abstract type or a type
variable without a bound. Records and variants can't join the word class,
since their `QVal` form is a box, which a call would have to allocate.

## 5. Stage B: class checks

Each closure's class can be found from the closure, and ordinary calls don't
look for it. Only the places where a function value can arrive at another
view check it.

### 5.1. The class in the layout

A heap object's header word, before the object, holds its layout's address
in its low 48 bits (collector.md §3.2), with `--nogc` too. Two fields added
to `QLayout` hold a closure's class and its type's invoker, so that no
closure grows:

| Closure | Where its class goes |
|---|---|
| capturing, made by `makeClosure` | its layout, which is already the function's own (`closure_<code>`, in both the SSA builder and the C printer) |
| a unit's static closure (`<code>_closure`) | a header word of static data before it, naming a static layout; string literals have such headers already |
| the runtime's 22 operator closures (`qv_sym_plus_closure` and the rest, quest_runtime.c) | the same, by a macro |
| stack-allocated | nothing: no check can reach one. The escape pass keeps a closure on the stack only if its pointer is loaded from, stored into, or passed to its own code (ssa/passes/escape) |
| an adapt plan's (`QAdaptClosure`) | a layout for each class, of the one shape, in place of the shared `quest_layout_adapt_closure`; the bootstrap's static ones as static closures |
| the runtime's adapters (`QFunAdapterClosure`) | made at run time from descriptors, so their class is in a word added to the adapter, computed from the `to` descriptor. Their shared layout's class is `CLASS_DYNAMIC`, which matches no site, so the check stays one compare and only the slow path reads the adapter's word |

**The class is a number, not an address.** The object writers have no
coalesced symbols, and the JIT's units arrive at run time, so two units can't
share one class object without interning it when they load. A 64-bit number
needs none. After stage A the classes are word, record and variant, so two
bits for each parameter and the result, and the count, are exact for any
signature the registers hold.

**Signatures the number can't hold** get the one class that matches nothing,
`CLASS_INEXACT`, so that every such call goes through the invoker: a
signature too long, or one with a function-typed parameter or result whose
own signature is risky. A hash can't stand in for it: two signatures whose
hashes collide would compare equal, and the call would enter at the wrong
signature.

**The check** is a load of the header, a mask, a load of the class and a
compare with a constant: two loads that depend on the element's.

### 5.2. Where the checks go

In the represent pass, a new plan, a class check, where a cast or a plain
slot read is today:

- **reads of function-typed array elements, `var` components and cells**
  whose static signature is risky;
- **conversions from a type variable or an abstract type to a function type**
  with a risky signature: a polymorphic call's result (`vector.get` of
  closures), and a parameter of a closure that generic code calls.

Whether to check is decided by risk, not by whether the reader's own
signature varies. A client's read at `Fun(x: m.T): m.T` is all words, and
what it reads may take a record.

Stores never convert. `sameSlots` then treats functions directly in arrays,
`var` components and cells as agreeing whatever their classes.

`lazy` is not a check site: its `var` component holds an option whose thunk
is an immutable payload, adapted when it was passed to `make`.

### 5.3. A mismatch

- **A value called at once** (`steps[i](y)`, the usual case) allocates no
  trampoline. The caller puts its arguments' `QVal` forms in an array on its
  stack and calls the invoker from the closure's layout, as the runtime's
  adapters do. A record argument is boxed, which allocates unless it came
  from a box.
- **A value kept** is wrapped in a trampoline of the reader's signature, which
  calls the same invoker. It is another closure under `is`.
- **Function-typed parts.** The closure itself is never converted, so a
  function passed as an argument on this path is one more value arriving at
  another view. The invoker checks each argument whose parameter type is a
  risky function type against that parameter's class, and wraps it on a
  mismatch; the caller checks a function-typed result the same way.
- **`var` and `out` arguments** go as the invokers pass them today: a
  temporary word converted in and back after the call (c-representation.md
  §6.4.4, §6.5). A write is lost if the callee raises, and isn't seen through
  an alias until the call returns. That is the documented behavior of shadow
  cells, and with §4.2's cells no `Bool` or `Char` case is left to need it.

### 5.4. Costs, and what stays refused

- **Each checked read** costs the two loads and the compare. Generic code
  pays it where it reads a function over its own type parameters from an
  array, a function-typed `var` component, or a cell.
- **A mismatched call** goes through the invoker, several times a native
  call's cost.
- **Identity.** A closure read at a mismatched view and kept is a
  trampoline, not the closure stored. Everything else keeps its identity.
- **Still refused:** an array of tuples or options whose function components
  differ in class (`Array(maybe.T(F))`, a `hashMap` whose entries hold such
  functions), unless reads of risky function components and payloads check
  too. Tuples and options elsewhere keep today's proxies, which adapt an
  immutable closure component once.

## 6. The steps, in order

Each step leaves every suite passing. Each changes both compilers, as the
two-compilers policy has it, and WebAssembly in the same step where the
represent pass's judgement changes, so that every backend accepts the same
programs. Steps 2, 3 and 6 change the ABI: a new version, the bootstrap
reseeded, and the stage caches emptied.

1. **Classes agree (§4.1).** `sameSlots` and `_same_slots`,
   `generic_layout_agrees`, `quest_layout_equivalent`. function_arrays moves
   from the error tests to the run tests. New run tests: an
   `Array(maybe.T(F))` across views, a `var` component, and a function-typed
   parameter (`Fun(f: Fun(x: T): T): T`) with `T = Int`. No ABI change.
2. **`Bool`, `Char` and `Ok` as words (§4.2),** with the cells. Before it,
   count the adapters made today and how many convert only these (§7). Both
   compilers' lifted functions, the C printers' declarations, the SSA's
   `narrow` marks, the runtime's classes and operator closures.
   rejected_layout moves to the run tests. New tests: a predicate array across
   views in mixed-backend builds (`--unit-backend`), `var` and `out` `Bool`
   parameters through a closure, `modules/wide_calls` with `Bool`s past the
   registers. Measured on the suite and the compiler's build: expected
   neutral or a gain.
3. **`Real` as a word (§4.3), measured first.** A prototype in the
   self-hosted arm64 backend and the runtime only, on the MLton programs at
   the usual scale and the compiler's build. It stays if it costs under the
   one percent bar, as §8's simulation says it should on the programs that
   pay for it. Then the C printers, the JIT, the bootstrap, and the
   runtime's operator closures over reals.
   real_function_arrays and §1's example become run tests, with a tail call
   through a closure returning a `Real` and `Real`s past the registers. If
   it doesn't stay, record it in optimization-experiments.md and go on.
4. **Decide on stage B.** Count what is still refused (§7): in the tests, the
   library and the compiler. With nothing wanting it, the plan ends here:
   the error message names records and variants, the remaining restriction is
   written into c-representation.md §5.1 and tasklist.md, and step 8 follows.
5. **The check, measured before it is built.** With a word of class written
   by hand into a test's closures, time the check's two loads and compare on
   a loop that reads and calls closures from an array (§9, the class's place).
6. **The class in the layout (§5.1),** kind by kind down its table: `QLayout`'s
   two fields, static headers, the runtime's closures, adapt layouts, the
   adapters' word. Nothing reads the class yet; a test checks every kind's
   class through a runtime helper.
7. **The check plan and the lifted refusal (§5.2, §5.3).** The represent
   pass's plan, the printers', the SSA builder's and WebAssembly's
   handling of it (WebAssembly's call already tests the closure, so its plan
   is nothing), the invokers' argument checks. Tests: a record-signature
   function array written from both views, a mismatched read that is kept
   (`is` shows a trampoline), a closure crossing through a type variable, a
   function-typed argument on the invoker's path, `var` arguments, and an
   error test for what stays refused.
8. **Finish.** The C fixed point, once. Results in benchmarks.md.
   c-representation.md §5.1, §5.8 and §6, ir.md §8.3's plan table and
   wasm.md §3.1 brought up to date. This plan is deleted, §10 going to
   optimization-experiments.md. A release is cut.

## 7. What to measure

On the compiler's own build and the MLton programs, by counters in the
represent pass:

| When | What | Decides |
|---|---|---|
| before step 2 | adapters made for function conversions, and how many only convert a `Bool`, `Char` or `Ok`; how many only a `Real` | what steps 2 and 3 retire |
| step 3 | time and instructions with `Real` as a word, against before | whether step 3 stays |
| step 4 | conversions still refused, and the function types they are at | whether stage B is built |
| step 4 | reads that stage B would check: function-typed array elements, `var` components and cells at risky signatures, and conversions of a polymorphic result to a risky function type; how many are in generic library code | stage B's cost |
| step 5 | the check's time on a loop of reads and calls | the class's place (§9) |

## 8. Checks already made (2026-11-29)

- **`QLayout` can hold the class** for every closure a check can reach;
  §5.1 has the table. It costs more than one field: static closures gain a
  header, adapt closures a layout for each class, and the runtime's adapters
  a word.
- **Bounded abstract types need nothing.** Two programs were run through the
  interpreter, the JIT, C and WebAssembly: one with `R::POWER(Record y: Int
  end)` represented by `Record x: Int y: Int end`, and one with
  `O::POWER(Option a b with x: Int end end)` represented by `Option b with x:
  Int y: Int end end`, whose case the bound numbers otherwise. Each passes a
  closure over the type out of the module and one into it. All four print the
  same, and the represented IR has no conversion on either side: a value of
  such a type is the same words inside and out, read outside through a view
  map, so a closure over it has one signature in every view. With an array of
  such functions added, the JIT and WebAssembly both refuse the module, by
  `sameSlots`'s rule for every function and nothing more, so step 1 admits
  these arrays.
- **A uniform entry exists already:** the invoker of each monomorphic
  function type (§2). Stage B needs no new stub.
- **Shadow cells already buffer writes** (c-representation.md §6.5), so the
  invoker's handling of `var` arguments adds no new behavior.

- **Step 3's cost, simulated on the programs that use reals.** Of the
  MLton programs that compute with reals (nucleic, raytrace, simple,
  barnes-hut, ray, tensor, tsp, fft, zern, mandelbrot, matrix-multiply), every
  indirect call from compiled code was counted, at counts.py's counts, by a
  counter inserted before each `blr` and `br x9` in the units' assembly.
  Calls from the runtime's C code aren't counted. Only three make indirect
  calls that pass a `Real`:

  | Program | Indirect calls | With a `Real` | Per million instructions |
  |---|--:|--:|--:|
  | zern | 16.8 M | 16.8 M, argument and result (`unop`'s `f`) | 2,484 |
  | raytrace | 12.8 M | 12.6 M, results (`band`'s two calls) | 1,000 |
  | simple | 39.2 M | 1.0 M, results | 65 |

  The others make none: nucleic's 21 M indirect calls pass no `Real`, and
  fft, mandelbrot and matrix-multiply make none at all. Then the moves step 3
  adds were inserted at exactly those sites, a `Real` argument's `d` to `x`
  and back before the call and the result's `d0` to `x16` and back after it,
  and the builds counted against plain ones, twice each:

  | Program | Instructions | Cycles |
  |---|--:|--:|
  | zern | 1.0094 | 1.003, 1.001 |
  | raytrace | 1.0012 | 0.992, 0.999 |
  | simple | 1.0007 | 1.006, 0.997 |

  The moves cost instructions but almost no cycles: the calls in these loops
  are independent, so the moves overlap other work. Not simulated: the
  `x0` set at every return of a `Real` function, and a stub's call and
  return if a closure entry is one. Step 3 is well under the one percent bar
  on the programs that would pay for it.

- **The adapters made today, counted before step 2.** The represent pass,
  instrumented to log each adapt plan it makes and what each converted part
  is, compiled the compiler's driver and the 46 MLton programs (their units
  in one build directory, so the library's are counted once), with arm64,
  which already drops an adapter whose parts are only references boxed or
  unboxed (`referencesAlike`):

  | Converted parts | Compiler | MLton |
  |---|--:|--:|
  | `Int`s only | 58 | 59 |
  | references and `Int`s | 20 | 77 |
  | a `Bool` or a `Char`, with words | 1 | 2 |
  | a `Real`, with words | 0 | 15 |
  | others: proxies, casts, views | 131 | 30 |
  | all | 210 | 183 |

  So step 2 retires 3 adapters and step 3 15, but 78 of the compiler's and
  136 of the MLton programs' (74%) convert nothing but `Int`s and references
  between their native forms and a `QVal`, which change no bits. On arm64 an
  adapter whose parts are only words boxed or unboxed needs no thunk at all,
  as for references today; WebAssembly, whose `Int` is an `i64` and not an
  `eqref`, keeps them.

Not checked: a function-typed parameter whose own signature differs between
views, which adapters convert today by a nested thunk. Step 1 has a test for
the agreeing case and step 7 for the other.

## 9. Still open

- **Making step 3 cheaper (later).** Replace the entries (`<code>_entry`, a
  call and a return around the code) with §4.3's fall-through entry in arm64
  and the JIT: the closure entry moves each `Real` from its general register
  and falls into the code, with no call, and a function returning a `Real`
  sets `x0` as well as `d0`. That should retire most of zern's 3.5% of cycles
  (16.8 M calls of `unop`'s `f`). simple's 4.5% is too large for its 1 M
  `Real` calls through closures; find its cause first (its profile shows
  different functions hot: placement or what is inlined), since the
  fall-through entry may not touch it. Measure against 158a4267 with
  tools/perf/counts.py as step 3 was. The C printers keep their wrappers,
  which clang may inline.

- **Where the class lives (stage B).** The layout costs two dependent loads
  at a check. A word in each closure costs one, and eight bytes for every
  closure made. Step 5 measures the difference; the layout stands unless the
  check is slow enough to matter where it runs.
- **Checks on aggregates' components (stage B).** Checking reads of risky
  function components of tuples and options, wherever they are read, would
  lift §5.4's remaining refusal and could retire the closure case of
  proxies. It would charge every such read, an iterator's `more` among them
  if its signature were risky. Left out unless a program needs it.
- **The bootstrap compiler in stage B.** It needs the static headers, since
  the runtime is shared. Whether it also makes the checks, or keeps the
  refusal as the release compiler's seed only, is the user's to say.

## 10. Abandoned ideas

Each was considered and should not be pursued, for the reason given. Costs
are per the review of 2026-11-29.

- **Dual entries, checked at every call** (WebAssembly's design, ported).
  Each indirect call compares the closure's class with its own and takes a
  native or a uniform entry. Nothing is lost, and generic code needs
  nothing. Abandoned because every indirect call pays the loads, the compare
  and the branch, in every backend, and most closure calls must cost nothing
  more.
- **Uniform storage.** A function in shared data is held at its uniform
  signature, wrapped in a trampoline when stored, and peeled when read at its
  own view. Abandoned because the rule can't stop at shared data. A wholly
  abstract `T = Fun(x: Real): Real` hands clients uniform closures that the
  module then takes as native ones, so module boundaries must convert. A
  bare type variable at a function type must be uniform too, so
  `Tuple a: A end` and `list.T(A)` stop agreeing with their native layouts,
  where they are casts today, and `vector`, `maybe` and `hashMap` of such
  closures allocate on the way in. The form with no gap holds every slot's
  function uniform, as records are boxed, and charges every tuple and record
  of functions a wrap when made and a check when called.
- **Uniform storage with each view's trampoline kept.** The store allocates
  one object holding the uniform closure and the storer's native one, so
  that reads at the storer's view allocate nothing. It was the fallback had
  the layout not held the class; it has uniform storage's reach, and the
  layout holds the class (§8).
- **Descriptor boxes.** Each stored function is boxed with its type's
  descriptor and converted at run time when read. Abandoned because every
  call of a converted closure interprets descriptors, and every store
  allocates. Its one gain, less generated code, the invokers already give.
- **Proxies of shared data.** An array seen at another view is a tagged
  proxy of the original, adapting elements as they are read and written.
  Abandoned because both sides' accesses of such arrays test the tag, and
  generic code over `Array(A)` must either test on every access, in the
  library's hottest code, or be refused such arrays.
- **A class tag on the array.** One class for all an array's elements,
  checked once outside a loop. Abandoned because generic `Array(A)` code
  stores into the array without knowing `A` is a function, so every array
  store would have to clear the tag.
- **A hashed class.** Abandoned as unsound alone: equal hashes of different
  signatures would call at the wrong signature. With a full comparison after
  an equal hash it is sound, and no faster than `CLASS_INEXACT`'s path
  through the invoker for the few signatures that need it.
- **The class as an address.** One static object for each class, compared by
  pointer. Abandoned because units can't share a symbol's one definition (no
  coalesced symbols, and the JIT's units arrive at run time) without
  interning classes when each unit loads.
- **Records and variants as words where a closure is called.** It would
  finish stage A's work and need no stage B. Abandoned because their `QVal`
  form is a box, so each such call would allocate.

## 11. Done when

Stage A: function_arrays, real_function_arrays, rejected_layout and §1's
example run in every mode with no check and no trampoline, and benchmarks.md
shows the cost of each of steps 2 and 3. If step 3 isn't kept, the two tests
over `Real` wait for stage B.

Stage B, if built: a function array over a record type runs in every mode
written from both views, the tests of step 7 pass, the represent pass's
refusal is lifted for WebAssembly at the same time, and what stays refused
has an error test and a line in tasklist.md.

Either way the plan ends with step 8.
