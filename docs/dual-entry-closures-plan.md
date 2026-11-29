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
describe them; §10 says what to measure before choosing.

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
register: a float register on one side, a general one on the other. A record
is a register pair, two words, against a `QVal`'s one. Ints, bools and
pointers go in general registers either way, so the signatures that differ
are those with a `Real` or a record as a parameter or result (what `sameSlots`
compares). The rest of this document calls these *varying* signatures.

The represent pass converts a closure that changes signature by wrapping it in
an adapter (`qa_adapt`). A closure in shared data can't be wrapped: the
other side would see a copy, and a store into the copy would never reach the
original. Adapters can't fix the example: wrapping each element would make a
second array, and the client's store would never reach `run`.

Two terms used below:

- **The uniform signature** of a function type takes every parameter and
  returns its result as a `QVal`. Every view of a type has the same uniform
  signature, whether a parameter is seen as `Real`, `steps.T` or `A`.
- **A trampoline** is a closure that converts its arguments, calls another
  closure, and converts the result back. The compiler emits one per pair of
  signatures, as it emits adapters today.

## 3. The designs compared

| | 1. Dual entries | 2. Class-tagged closures | 3. Uniform storage | 4. Uniform storage, trampolines kept | 5. Descriptor boxes | 6. Proxies of shared data |
|---|---|---|---|---|---|---|
| **Every indirect call** | a compare and a branch | nothing | nothing | nothing | nothing | nothing |
| **Every closure** | one more word; ABI change | one more word; ABI change | nothing | nothing | nothing | nothing |
| **A store into shared data** | nothing | nothing | a trampoline allocated, varying signatures only | a larger object allocated, varying signatures only | a box allocated | a tag check; through a proxy, a trampoline allocated |
| **A read from shared data** | nothing | a compare; a trampoline allocated on a mismatch | a check; a trampoline allocated on a mismatch | a compare; a trampoline allocated only at a third view | a runtime conversion | a tag check; through a proxy, a trampoline allocated |
| **A call of what was read** | full speed | full speed, or through a trampoline | full speed, or through one or two trampolines | full speed, or through one trampoline | interpreted conversion on every call | full speed, or through a trampoline |
| **Closures through type variables** | nothing | a compare where `A` becomes a function type | a trampoline in and a peel out, varying signatures only | as 3 | a box in and out | refused at the call site (or every `Array(A)` access checks) |
| **Identity of arrays, vars, cells** | kept | kept | kept | kept | kept | kept (`is` sees through) |
| **Identity of elements** | kept | kept, but not across a mismatched read | lost across views | lost across views | lost | lost through a proxy |
| **Today's adapters** | mostly go | stay | stay | stay | stay | stay, and more |
| **Backend work** | every indirect call, in every backend and both compilers | shared-data reads and type-variable conversions | the represent pass's plans and thunks | as 3, and the stored object's layout | runtime conversion code | the represent pass's array proxies |

Read across a row for one cost, down a column for one design. Designs 1 and 2
spread a small cost over all closures; 3 to 6 put the whole cost on closures
in shared data, and differ in what they do with generic code.

## 4. Design 1: dual entries, checked at every call

WebAssembly's design (wasm.md §3.1), ported:

- **Each closure has a native entry, at its own signature, and a uniform
  entry.** Native functions already keep a uniform entry: the environment,
  then the descriptors, then the parameters at their generic layouts
  (inlining.md §2).
- **The closure records its native signature's class:** a small integer, or a
  pointer to an interned signature descriptor, in `QClosure` beside the entry.
- **An indirect call compares** the recorded class with its static
  signature's. If they're equal, it calls the native entry as now. If not, it
  boxes the arguments, calls the uniform entry, and unboxes the result.
- **The represent pass** needs no adapter for a closure that changes
  signature, and shared data of functions passes as it is: `sameSlots` treats
  functions as agreeing.

**Costs:**
- **Every indirect call** gains a compare and a branch, usually predicted. The
  compiler's own build and the MLton programs make many calls through closures
  (hash maps' functions, iterators).
- **Every closure** grows by a word, unless the class can share the entry's
  word. It's an ABI change.
- **Every backend's indirect call** changes: the JIT's and arm64's call
  sequences, the C printer's indirect calls and the ssac printer, in both
  compilers.

**What it gains:** nothing is lost. Elements keep their identity, generic code
needs nothing, and today's adapters for function conversions could mostly go,
which might pay for the compare.

## 5. Design 2: class-tagged closures, checked at the boundaries

Design 1's closures, without its call sites. Each closure gains one word,
pointing to static information: its uniform entry and its signature class.
Ordinary calls don't use it. Only the places where a function value can
arrive at another view check it:

- **reads of function-typed elements, `var` components and cells** whose
  static signature varies;
- **conversions from a type variable to a function type** with a varying
  signature, which are casts today.

If the class matches, the closure is used as it is. If not, it's wrapped in a
trampoline to its uniform entry. Stores never convert.

**Costs:**
- **Every allocated closure** grows by 8 bytes, so allocation and collection
  are slightly slower everywhere. The static closures need the word too. It's
  an ABI change.
- **Each checked read** costs a compare, and a mismatched one allocates a
  trampoline.
- **Each function with a varying signature** needs a uniform entry, if the
  generic-layout entry of §4 doesn't already serve.

**What it gives up:** a closure read at a mismatched view is a trampoline, not
the closure stored. Everything else keeps its identity, and generic code needs
no refusal.

## 6. Design 3: uniform storage

A representation rule, with no change to closures: **a function stored in
shared data is held at its uniform signature.** Every view agrees on that
form, so the module, the client and generic code share the array as it is.
Arrays already treat records this way: each element is in its `QVal` form,
boxed (c-representation.md §5.4).

- **A closure whose native signature doesn't vary** is stored and read as it
  is. The client's `steps.T` function in §1 is stored untouched.
- **A store of a closure with a varying signature** wraps it in a
  native-to-uniform trampoline. The trampoline records its inner closure and
  that closure's class. A trampoline is never wrapped again.
- **A read at the uniform view** calls the element directly.
- **A read at a native view** (the module's `run`) checks whether the element
  is a trampoline whose inner closure has this view's class. If so, it peels
  it and calls the original directly. If not, it wraps the element in a
  uniform-to-native trampoline.
- **Function values at type variables are uniform too.** Generic code over
  `Array(A)`, at `A = Fun(x: Real): Real`, may return an element as a bare
  `A`. If `A`'s generic layout for a function stayed native (a cast, today),
  the client would call a uniform closure natively. So a closure with a
  varying signature passed bare through a type variable is wrapped at the
  polymorphic call and peeled coming back, as closures passed at `Fun(A)...`
  are already adapted (c-representation.md §5.1).

**Costs:**
- **Stores** of closures with varying signatures allocate a trampoline.
- **Reads at a native view** cost a check, and allocate a trampoline when the
  element isn't one to peel. A closure that keeps crossing views gains a
  trampoline per mismatch: in the example, `run` calls the client's function
  through a uniform-to-native trampoline that calls it.
- **Closures with varying signatures passed bare through type variables**
  allocate a trampoline on the way in: `vector`, `maybe`, `hashMap` values and
  iterators of such closures. This is the one cost outside shared data itself.
- **Nothing else:** closures, `QClosure` and indirect calls are unchanged, and
  there's no ABI word.

**What it gives up:** elements read at another view are trampolines, and a
closure passed bare through generic code comes back as itself only when it was
peeled. Arrays, `var` components and cells keep their identity.

**Open:** how a trampoline is recognized for peeling (a layout tag on its
allocation, or a marker beside its entry).

## 7. Design 4: uniform storage, with each view's trampoline kept

Design 3, with the conversions made once and kept. A store of a closure with
a varying signature allocates one object holding two closures: the uniform
one, which is the element's word, and the storer's native one, at a fixed
offset beside it, with its class.

- **A read at the uniform view** calls the element directly.
- **A read at the storer's view** compares the class and takes the native
  closure from its offset: no allocation, no chain to follow.
- **A read at a third view** allocates a trampoline, as in Design 3.

**Costs, against Design 3:**
- **Each store** allocates a larger object.
- **Each read at the storer's view** is a compare and a load, with no
  trampoline.
- **Type variables** cost as in Design 3.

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
  of tuples that may be proxies do: arrays of functions with varying
  signatures. That includes the module's own side (`Array(Fun(Real): Real)`),
  since a client can hand it a proxy of an array the client made. Arrays of
  other types never are proxies.
- **Each read through a proxy** allocates an adapter. A tuple proxy caches its
  immutable components, but array elements change, so a cache would need
  clearing on every store.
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

## 10. Choosing

What decides it is how often each cost would be paid, which these counts
show, on the compiler's own build and the MLton programs:

- **Indirect calls** (Design 1's cost): their number, and the time a compare
  and a branch on each adds.
- **Closures allocated** (Design 2's): their number and bytes.
- **Closures with varying signatures passed bare through type variables**
  (Designs 3 to 5's cost outside shared data): the compiler's grammar actions
  and pass tables may be closures in vectors.
- **Stores and reads of function-typed elements, `var` components and cells
  with varying signatures** (Designs 3 to 6's): few, if any, outside the error
  tests.
- **Adapters made for function conversions today** (what Design 1 would
  remove).

If closures with varying signatures rarely pass through type variables,
Design 3 costs nothing anywhere else, and needs no ABI change and no refusal.
Design 4 is its refinement if reads dominate. Design 6 is the choice if
generic code makes Design 3 too costly and the refusal is acceptable. Design 1
is the choice if the compare on every call measures as noise. Designs 2 and 5
are dominated: 2 pays on every allocation for what 3 pays only in shared data,
and 5 pays on every call of what it converts.

## 11. Done when

The function error tests above and the example in §1 run in every mode, with
the chosen design (Design 6's with its generic-code refusal tested), and the
benchmarks show its cost. The represent pass's refusal is lifted for
WebAssembly at the same time, so that every backend accepts the same
programs.
