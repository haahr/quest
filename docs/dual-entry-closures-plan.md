# Functions in shared data: designs and their costs

Not started. This is the follow-up the array-views work (2026-11-28,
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
programs. This document describes six ways to lift it in C, ssac, arm64 and
the JIT, and what each one costs. §3 compares them in one table; §4 to §9
describe them; §10 gives refinements several of them share; §11 recommends
one, and §12 has what was checked and what is still to measure.

Reviewed 2026-11-29 against the represent pass and the runtime. The review
corrected which signatures differ (§2), found that no uniform entry exists
natively (§4), that Design 2's and Design 6's checks were placed by the wrong
rule (§5, §9), and that Design 3 reaches further than type variables (§6);
and it added §10 and the recommendation. §12's two checks were then made
(2026-11-29): the class fits in the layout, as a number, and bounded abstract
types need nothing. A second pass (2026-11-29) clarified per-signature stubs
for sentinel-class closures and `CLASS_DYNAMIC` for runtime adapters (§10.1),
`var`/`out` byte cells and aggregates of functions under Design 2 (§5), why
per-array class tags fail under generic `Array(A)` stores (§5), `Real`-in-GPR
for indirect calls (§10.4), and putting §10.4 ahead of Design 2's check sites
(§11).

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

Every design below makes the program print the interpreter's three lines in
every mode, and it can become a run test beside function_arrays and
real_function_arrays.

## 2. Why functions can't be shared today

An indirect call casts the closure's function pointer to the call site's own
signature (c-representation.md §6.2). A closure made where a parameter is a
`Real`, called where it is a `QVal`, gets that argument in the wrong
register: a float register on one side, a general one on the other.

**Passing classes.** The runtime sorts each parameter and result into a
class (`quest_passing_class` in runtime/quest_views.c), and two signatures
agree when their classes do, place by place:

| Class | Types | How it is passed |
|---|---|---|
| word | `Int`, `Word`, pointers, a `QVal`, an `Ok` parameter | a general register |
| real | `Real` | a float register |
| bool, char | `Bool`, `Char` | a general register whose high bits aren't defined |
| record, variant | records, variants | a register pair |
| none | an `Ok` result | not returned at all |

The cell a `var` or `out` parameter points to adds one case: a `Bool` or
`Char` is a byte there, and a `QVal` a word. So more signatures differ than
those with a `Real` or a record. A predicate differs from the same function
seen with its result abstract: rejected_layout's functions return a `Bool`.

**What is refused is wider than what differs.** `sameSlots` refuses every
pair of unequal function types, without comparing classes: function_arrays
is refused with `T = Int`, though an `Int` and a `QVal` are both words.

The represent pass converts a closure that changes signature by wrapping it in
an adapter (`qa_adapt`). A closure in shared data can't be wrapped: the
other side would see a copy, and a store into the copy would never reach the
original. Adapters can't fix the example: wrapping each element would make a
second array, and the client's store would never reach `run`.

Terms used below:

- **A varying signature** has a parameter or result that isn't of the word
  class.
- **A risky signature** is one a closure of another class may arrive at: it
  varies, or it has a parameter or result of an abstract type or a type
  variable without a bound, which another view may see as a `Real`, a `Bool`
  or a record. The client's `Fun(x: steps.T): steps.T` doesn't vary and is
  risky. A bounded abstract type or type variable has its bound's class in
  every view (§12.1), so it adds no risk of its own. Only a signature all of
  whose parts are of the word class in every view is safe. Code that must
  check what it reads checks at risky signatures, since from one view alone it
  can't tell more.
- **The uniform signature** of a function type takes every parameter and
  returns its result as a `QVal`. Views of one type share it as far as
  registers go. It doesn't settle what a `QVal` holds where a part's own
  form differs between views: a parameter that is itself a function has a
  signature of its own, and a tuple with such a component is a proxy on one
  side. So a uniform signature takes each such part in its own uniform form,
  and what converts to and from it is an `adapt` plan's whole conversion,
  nested thunks included, not only boxing. A value of a bounded abstract type
  is the same on every side (§12.1) and needs nothing.
- **A trampoline** is a closure that converts its arguments, calls another
  closure, and converts the result back. The compiler emits one per pair of
  signatures, as it emits adapters today.

## 3. The designs compared

| | 1. Dual entries | 2. Class-tagged closures | 3. Uniform storage | 4. Uniform storage, trampolines kept | 5. Descriptor boxes | 6. Proxies of shared data |
|---|---|---|---|---|---|---|
| **Every indirect call** | a compare and a branch | nothing | nothing | nothing | nothing | nothing |
| **Every closure** | nothing, if the layout holds the class (§10.1); else one more word | as 1 | nothing | nothing | nothing | nothing |
| **A store into shared data** | nothing | nothing | a trampoline allocated, varying signatures only | a larger object allocated, varying signatures only | a box allocated | a tag check; through a proxy, a trampoline allocated |
| **A read from shared data** | nothing | a check, at risky signatures | a check at a native view | a check at a native view | a runtime conversion | a tag check |
| **A call of what was read** | full speed | full speed, or through the class's uniform stub | full speed, or through the uniform signature | as 3 | interpreted conversion on every call | full speed, or through a trampoline |
| **A mismatched read that isn't called at once** | nothing | a trampoline allocated | a trampoline allocated | a trampoline allocated only at a third view | a runtime conversion | a trampoline allocated |
| **Closures through type variables and abstract types** | nothing | a check where the value becomes a function | a trampoline in and a peel out; tuples and lists of them stop agreeing (§6) | as 3 | a box in and out | refused at the call site (or every `Array(A)` access checks) |
| **Identity of arrays, vars, cells** | kept | kept | kept | kept | kept | kept (`is` sees through) |
| **Identity of elements** | kept | kept, but not across a mismatched read that escapes | lost across views | lost across views | lost | lost through a proxy |
| **Today's adapters** | those that only box and unbox go | stay | stay | stay | stay | stay, and more |
| **Backend work** | every indirect call, in every backend and both compilers; a uniform stub per class | a check plan in the represent pass; a uniform stub per class | the represent pass's plans and thunks, module boundaries, every layout over a function | as 3, and the stored object's layout | runtime conversion code | the represent pass's array proxies |

Read across a row for one cost, down a column for one design. Design 1 puts a
small cost on every call. Designs 2 to 6 put the cost on closures in shared
data, and differ in whether the store or the read pays and in what they do
with generic code.

## 4. Design 1: dual entries, checked at every call

WebAssembly's design (wasm.md §3.1), ported:

- **Each closure has a native entry, at its own signature, and a uniform
  entry.** Native code has no uniform entry today. A function has one entry,
  at its own types (`QReal qf_square(void *, QReal)`, c-representation.md
  §6.2); what inlining.md §2 calls the uniform entry is that one, whose
  generic layouts are those of the function's own type parameters. So the
  uniform entry is new code. One stub per signature class serves, since it can
  unbox, call the closure's own entry and box the result.
- **The closure's class is recorded** where a caller can find it: in a word of
  the closure, or in its layout (§10.1), with the uniform stub beside it. The
  class covers the signatures of function-typed parameters and results as
  well as the passing classes (§2): `Fun(f: Fun(x: Real): Real): Int` and
  `Fun(f: Fun(x: T): T): Int` are of two classes, though both take a word.
- **An indirect call compares** the recorded class with its static
  signature's. If they're equal, it calls the native entry as now. If not, it
  converts the arguments, calls the uniform stub, and converts the result.
- **The represent pass** needs no adapter for a closure whose signature only
  changes class, and shared data of functions passes as it is: `sameSlots`
  treats functions as agreeing.

**Costs:**
- **Every indirect call** gains the loads that find the class, a compare and
  a branch, usually predicted. The compiler's own build and the MLton programs
  make many calls through closures (hash maps' functions, iterators).
- **Every closure** grows by a word, unless the layout holds the class.
- **Every backend's indirect call** changes: the JIT's and arm64's call
  sequences, the C printer's indirect calls and the ssac printer, in both
  compilers.

**What it gains:** nothing is lost. Elements keep their identity, generic code
needs nothing, and the adapters that only box and unbox could go, which might
pay for the compare. Adapters that change a view (function subtyping, record
views) stay.

## 5. Design 2: class-tagged closures, checked at the boundaries

Design 1's closures, without its call sites. Each closure's class can be
found, as in Design 1, and ordinary calls don't look for it. Only the places
where a function value can arrive at another view check it:

- **reads of function-typed elements, `var` components and cells** whose
  static signature is risky (§2);
- **conversions from a type variable or an abstract type to a function type**
  with a risky signature, which are casts today: a polymorphic call's result,
  and a parameter of a closure that generic code calls.

Whether to check is decided by risk, not by whether the reader's own
signature varies. The client's read of `steps.steps[0]` is at
`Fun(x: steps.T): steps.T`, all words, and what it reads takes a `Real`.

If the class matches, the closure is used as it is. If not, a call made at
once goes through the class's uniform stub (§10.2), and a value kept is
wrapped in a trampoline to it. Stores never convert.

Tuples and options keep today's proxies, which adapt an immutable closure
component once. An array of tuples or options whose function components differ
(including `Array(maybe.T(F))`, or a `hashMap` whose entries store options or
tuples over `F`) stays refused, unless reads of risky function fields and
payloads check too; that is a narrower restriction than today's, and can be
lifted later.

Two edge cases for Design 2's uniform stubs and checks:

- **`var` and `out` `Bool`/`Char` parameters.** A `uint8_t *` vs `QVal *`
  mismatch needs copy-in/copy-out in the uniform stub. If the callee raises an
  exception after mutating the parameter, or aliases the cell through a
  callback, naive copy-in/copy-out loses the write or breaks aliasing, so the
  stub needs exception writeback or an explicit restriction on such cells.
- **Why not a per-array class tag.** Because stores into closure arrays are
  rare, tagging `QArray` itself with a homogeneous `elem_class` (updated on
  store, checked once and hoisted out of loops like `for i = ... do
  steps[i](y)`) is tempting. It fails when generic `Array(A)` code stores into
  the array without knowing `A` is a function, unless every generic array store
  invalidates the tag, which would tax every array store.

**Costs:**
- **Each checked read** costs the loads that find the class and a compare.
  Generic code pays it where it reads a function over its own type parameters
  from a function-typed `var` component, cell or array element. `lazy` doesn't:
  its `var` component holds an option, `State(A)`, whose thunk is an immutable
  payload, and the thunk was adapted when passed to `make` at `All() A`.
- **A mismatched call** converts through the uniform stub, several times a
  native call's cost. A mismatched value that is kept allocates a trampoline.
- **Each closure** grows by a word only if the layout can't hold the class.
- **Each signature class** needs a uniform stub.

**What it gives up:** a closure read at a mismatched view and kept is a
trampoline, not the closure stored. Everything else keeps its identity, and
generic code needs no refusal.

## 6. Design 3: uniform storage

A representation rule, with no change to closures: **a function stored in
shared data is held at its uniform signature.** Every view agrees on that
form, so the module, the client and generic code share the array as it is.
Arrays already treat records this way: each element is in its `QVal` form,
boxed (c-representation.md §5.4).

- **A closure whose native signature is the uniform one** is stored and read
  as it is. The client's `steps.T` function in §1 is stored untouched.
- **A store of a closure with a varying signature** wraps it in a
  native-to-uniform trampoline. The trampoline records its inner closure and
  that closure's class. A trampoline is never wrapped again.
- **A read at the uniform view** calls the element directly.
- **A read at a native view** (the module's `run`) checks whether the element
  is a trampoline whose inner closure has this view's class. If so, it peels
  it and calls the original directly. If not, it calls the element at the
  uniform signature, or wraps it in a uniform-to-native trampoline if the
  value is kept.
- **Function values at type variables are uniform too.** Generic code over
  `Array(A)`, at `A = Fun(x: Real): Real`, may return an element as a bare
  `A`. If `A`'s generic layout for a function stayed native (a cast, today),
  the client would call a uniform closure natively. So a closure with a
  varying signature passed bare through a type variable is wrapped at the
  polymorphic call and peeled coming back, as closures passed at `Fun(A)...`
  are already adapted (c-representation.md §5.1).

The rule reaches further than type variables:

- **Abstract types.** With `T = Fun(x: Real): Real` wholly abstract and an
  exported `Array(T)`, a client reads an element as a word, a uniform
  trampoline, and passes it to a function of the module that takes a `T`,
  which expects a native closure. So a value of an abstract type whose
  representation is such a function must be uniform outside its module too,
  converted at the module's boundary.
- **Immutable slots.** Once a bare `A` at a function type is uniform, a
  `Tuple a: A end` or a `list.T(A)` laid out by generic code no longer agrees
  with its native layout, where it is a cast today. Those values gain proxies
  or conversions, and arrays of them a new rejection.

The form that has neither gap is the rule taken whole: **every slot holds a
function in its uniform form**, as every slot holds a record boxed. That would
retire the closure cases of proxies, `quest_convert` and the rejections. It
would also charge every tuple and record of functions with varying
signatures (an iterator's `more`, returning a `Bool`) a wrap when made and a
check when called.

**Costs:**
- **Stores** of closures with varying signatures allocate a trampoline, unless
  the function is known and its trampoline static (§10.3).
- **Reads at a native view** cost a check.
- **Closures with varying signatures passed bare through type variables or
  abstract types** allocate a trampoline on the way in: `vector`, `maybe`,
  `hashMap` values and iterators of such closures.
- **Layouts over such closures** convert where they are casts today, or every
  slot of a function pays, as above.
- **Nothing else:** closures, `QClosure` and indirect calls are unchanged.

**What it gives up:** elements read at another view are trampolines, and a
closure passed bare through generic code comes back as itself only when it was
peeled. Arrays, `var` components and cells keep their identity.

**Open:** how a trampoline is recognized for peeling. A low bit set in the
element's word, as proxies have (`QUEST_PROXY_TAG`), needs no load, but then
every read of a risky function slot tests and clears it, the uniform view's
included.

## 7. Design 4: uniform storage, with each view's trampoline kept

Design 3, with the conversions made once and kept. A store of a closure with
a varying signature allocates one object holding two closures: the uniform
one, which is the element's word, and the storer's native one, at a fixed
offset beside it, with its class.

- **A read at the uniform view** calls the element directly.
- **A read at the storer's view** compares the class and takes the native
  closure from its offset: no allocation, no chain to follow.
- **A read at a third view** calls at the uniform signature, or allocates a
  trampoline if the value is kept.

**Costs, against Design 3:**
- **Each store** allocates a larger object. A known function's pair is static
  (§10.3).
- **Each read at the storer's view** is a compare and a load, with no
  trampoline.
- **Type variables, abstract types and layouts** cost as in Design 3.

**What it gives up:** the same identity as Design 3. Its gain is only in
reads: worth it if elements are read far more often than stored.

## 8. Design 5: descriptor boxes

Each function stored in shared data at a varying type is boxed with the type
descriptor of its native type. A read converts it at run time: the runtime
builds a trampoline that converts each argument and the result by the two
descriptors (`quest_convert`, as it converts other values today).

**Costs:**
- **Every store** allocates a box.
- **Every call of a converted closure** converts its arguments and result by
  interpreting descriptors, many times slower than a compiled trampoline.
- **Type variables:** a box isn't a closure, so function values at type
  variables would have to be boxes as well: every closure with a varying
  signature passed bare through generic code is boxed and unboxed.
- **Less generated code:** one runtime path serves every signature, with no
  thunk per pair. That's its only advantage, and it matters only if the
  thunks' code size does, for instance in the JIT.

**What it gives up:** elements' identity, and speed of every call through
shared data.

## 9. Design 6: proxies of shared data

This design extends the proxies tuples and options already have
(c-representation.md §5.8) to arrays, and to the `var` components and cells
refused today:

- **The upcast makes a proxy.** `steps.steps`, seen at
  `Array(Fun(x: steps.T): steps.T)`, is a tagged `QProxy` holding the module's
  array and the stored and viewed types, not the array itself.
- **A read through it adapts the element:** the module's `Real` closure comes
  back wrapped in its type's adapter, as a tuple proxy's closure component
  does.
- **A write through it adapts the other way** and stores into the original, so
  `run` sees the client's function.
- **Adapters don't stack.** An adapter records its inner closure and its
  direction, and adapting it back returns the inner closure.
- **The arrays keep their identity:** `is` and `quest_identity_hash` compare
  originals, as for tuples.

**Costs:**
- **Reads and writes of arrays that may be proxies check the tag,** as reads
  of tuples that may be proxies do: arrays of functions with risky signatures
  (§2). The proxy in the example is the client's array, whose element type
  doesn't vary. The module's own side (`Array(Fun(Real): Real)`) checks too,
  since a client can hand it a proxy of an array the client made. Arrays of
  other types never are proxies.
- **Each read through a proxy** allocates an adapter, unless the element is
  called at once (§10.2). A tuple proxy caches its immutable components, but
  array elements change, so a cache would need clearing on every store.
- **Generic code:** a client may pass `steps.steps` to a function over
  `Array(A)` (a sort, a map, `collections/vector`) instantiated at
  `A = Fun(x: steps.T): steps.T`, and that code must read converted elements.
  Either every `Array(A)` access checks for a proxy, which puts a test in the
  library's hottest code, or the call site refuses it: the client knows its
  type arguments, so passing an array that may be a proxy where `Array(A)` is
  expected can be a compile error saying so. That keeps a smaller restriction
  than today's.
- **Backends:** the represent pass already decides each read's access (ir.md
  §8.3), so the printers, arm64 and the JIT gain array cases of an existing
  mechanism rather than a new call sequence.

**What it gives up:** elements read through a proxy are adapters, and with
the refusal, arrays of such functions can't go to generic code.

## 10. Refinements several designs share

### 10.1. The class in the layout, not the closure

A heap object's header word, before the object, holds its layout's address
in its low 48 bits (collector.md §3.2), with `--nogc` too. Two fields added
to `QLayout` hold a closure's class and its uniform stub, so that no closure
grows. Checked 2026-11-29 for each kind of closure:

| Closure | Where its class goes |
|---|---|
| capturing, made by `makeClosure` | its layout, which is already the function's own (`closure_<code>`, in both the SSA builder and the C printer) |
| a unit's static closure (`<code>_closure`) | a header word of static data before it, naming a static layout; string literals have such headers already |
| the runtime's 22 operator closures (`qv_sym_plus_closure` and the rest, quest_runtime.c) | the same, by a macro |
| stack-allocated | nothing: no check can reach one. The escape pass keeps a closure on the stack only if its pointer is loaded from, stored into, or passed to its own code (ssa/passes/escape) |
| an adapt plan's (`QAdaptClosure`) | a layout for each class, of the one shape, in place of the shared `quest_layout_adapt_closure`; the bootstrap's static ones as static closures |
| the runtime's adapters (`QFunAdapterClosure`) | made at run time from descriptors, so the runtime computes the class from the `to` descriptor (it has `quest_passing_class`) and stores it in a word added to the adapter; its shared layout holds a `CLASS_DYNAMIC` sentinel so the inline fast path stays one compare with no flag test, and only the slow path reads the adapter's class word |

**The class is a number, not an address.** The object writers have no
coalesced symbols, and the JIT's units arrive at run time, so two units can't
share one class object without interning it when they load. A 64-bit number
needs none: four bits for each parameter's and the result's class (the cell
classes of `var` and `out` parameters among them) and the count, which is
exact for up to fourteen parameters. A signature it can't hold exactly, a
longer one or one with a function-typed part of a varying signature, gets the
one sentinel class that matches nothing, so that every such call takes the
uniform path. Closures with that sentinel class cannot share one uniform stub:
each gets a per-signature uniform stub stored in its `QLayout.uniform_stub`,
and a caller taking that path must convert any function-typed (or
tuple-with-function) arguments to uniform form before calling the stub. A hash
of its full form, with a bit saying so, can't serve alone: two signatures whose
hashes collide would compare equal, and the call would take the native entry at
the wrong signature. A hashed class is usable only if an equal hash is followed
by a comparison of the full forms, which the class would then have to point to.

**The check** is then a load of the header, a mask, a load of the class and
a compare with a constant: two loads that depend on the element's, where a
word in the closure would take one.

Designs 1 and 2 use this. It changes `QLayout` and static closures, so it is
an ABI change, though not to heap closures. The bootstrap compiler needs the
static headers, since the runtime is shared; whether it also lifts the
refusal is the two-compilers question, not settled here.

### 10.2. A read called at once allocates nothing

Most reads of a function from shared data call it: `steps[i](y)`. Such a
read needs no trampoline on a mismatch. The call site checks and either calls
natively or converts its arguments and calls through the uniform signature,
which is Design 1's call sequence at these sites only. A trampoline is
allocated only when a mismatched value is kept. This serves Designs 2, 3, 4
and 6.

### 10.3. Known functions' trampolines are static

`array of square addOne end` stores two known functions that capture nothing.
Their trampolines, or Design 4's pairs, can be static data, as their closures
are, so such a store allocates nothing in Designs 3 and 4.

### 10.4. Fewer classes (and `Real` in GPRs for indirect calls)

A `Bool` or `Char` passed in a closure's signature as a whole word, zero
extended, would be of the word class, and so would an `Ok` result returned as
`Q_OK_VAL`. arm64 and the JIT choose their own convention; the C printers
would declare such parameters as words. That leaves reals, records and
variants as the varying classes, and takes predicates (`Bool`) and procedures
(`Ok`) — a large share of closures stored in maps, vectors and tables — out of
every design's costs. It also removes adapters made today for those cases.

Going one step further: passing `Real` bits in general registers (`fmov` on
arm64, `uint64_t` in C) **for indirect calls only** (direct calls keep float
registers and full native ABI) eliminates `Real` as a varying class as well,
with zero allocation and zero branches. Only `Record`, `Variant`, and
`var`/`out` `Bool`/`Char` cells would remain non-word classes, and §1's
`Steps`, `function_arrays`, `real_function_arrays` and `rejected_layout` would
all work with no checks or trampolines at all. The cost is a ~1-cycle `fmov`
per `Real` argument or result on indirect calls (records and variants are not
boxed on indirect calls, since that would allocate). Both changes are to be
measured on the MLton benchmarks before deciding whether to include
`Real`-in-GPR.

### 10.5. Functions that already agree

Whatever is chosen, `sameSlots` can first let two function types agree where
their classes do, place by place, as `quest_fun_signature_equivalent` judges
at run time. function_arrays (`T = Int`) then passes with no mechanism at
all. The client's later reads are still at a risky signature, so this step
stays sound once a design's checks arrive.

## 11. Recommendation

Assume that stores into arrays of closures are rare, and that most array
stores and most closure calls must cost nothing more. Then:

- **Design 1 is out:** it charges every indirect call.
- **Design 5 is dominated:** it pays on every call of what it converts.
- **Design 6** charges the tag check to both sides and still refuses generic
  code.
- **Designs 3 and 4** charge the store, which the assumption allows, but they
  also wrap closures passed through type variables and abstract types, and
  disturb layouts that are casts today (§6).
- **Design 2, with the class in the layout (§10.1) and reads called at once
  (§10.2),** charges nothing to stores, to making a closure, or to ordinary
  calls. It charges a check to reads of function-typed array elements, `var`
  components and cells at risky signatures, and to a type variable's or
  abstract type's value becoming such a function. Elements keep their
  identity. In the represent pass it is one new plan, a class check, where a
  cast or a plain slot read is today.

**Design 2 is recommended,** paired with §10.4 upfront, in this order:

1. `sameSlots` agrees for functions whose classes agree (§10.5), together with
   fewer classes (§10.4: word-width `Bool`/`Char`/`Ok` on indirect calls, and
   measuring `Real`-in-GPR on the MLton benchmarks to decide whether to include
   it). Doing §10.4 first removes predicates and `Ok` callbacks from risky
   signatures before any check sites are added.
2. §12.2 measurements on the risky reads that remain once `Bool`/`Char`/`Ok`
   (and optionally `Real`) are word-class.
3. The class in the layout (§10.1's table, using `CLASS_DYNAMIC` for
   `QFunAdapterClosure`), with a uniform stub per exact class and a
   per-signature uniform stub for sentinel-class closures.
4. The check plan, at slot reads and at conversions from type variables and
   abstract types, with the call made at once where the value is called
   (§10.2).
5. The refusal lifted, for WebAssembly as well.

The layout can hold the class (§12.1). Design 4 was the fallback had it not:
with static pairs (§10.3), the tag bit of §6, and reads called at once, and
with the module-boundary conversions and the layout changes of §6 to settle
first.

## 12. Before starting

### 12.1. Checked (2026-11-29)

- **`QLayout` can hold the class** for every closure a check can reach;
  §10.1 has the table. It costs more than one field: static closures gain a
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
  `sameSlots`'s rule for every function and nothing more, so §10.5's first
  step admits these arrays as it admits function_arrays. wasm.md §3.1's claim
  stands for them.

Not checked: a function-typed parameter whose own signature varies, which
today's adapters convert by a nested thunk, and which §4's class must cover.

### 12.2. To measure

On the compiler's own build and the MLton programs:

- **Reads that would be checked:** function-typed array elements, `var`
  components and cells at risky signatures, and how many are in generic
  library code; and the conversions that would be checked, a polymorphic
  result becoming a risky function type (`vector.get` or `maybe.unwrap` of
  closures over abstract types), at each call site.
- **How many risky signatures vary only by a `Bool`, `Char` or `Ok` result**
  (what §10.4 removes), and the benchmark cost of passing `Real` bits in GPRs
  on indirect calls (§10.4).
- **Closures with varying signatures passed bare through type variables**
  (what Designs 3 and 4 would wrap): the compiler's grammar actions and pass
  tables may be closures in vectors.
- **Indirect calls** (Design 1's cost), and **adapters made for function
  conversions today** (what Design 1 and §10.4 would remove), for the record.

## 13. Done when

The function error tests above and the example in §1 run in every mode, with
the chosen design, and the benchmarks show its cost. A test covers a
mismatched read that is kept, and one a closure that crosses through a type
variable. The represent pass's refusal is lifted for WebAssembly at the same
time, so that every backend accepts the same programs. What stays refused
(arrays of tuples whose function components differ, under Design 2) has an
error test and a line in tasklist.md.
