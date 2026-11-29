# Dual-entry closures plan

Not started. This is the follow-up the array-views work (2026-11-28,
c-representation.md §5.1) left for functions. In the native backends, a
closure in shared, mutable data
(an array's element, a `var` component, a cell) can't be used at a type whose
signature differs. Such programs get a compile error instead:

- "Compiled code cannot use an array of type '...' as one of type '...': an
  array is shared ...", from tests/errors/run/function_arrays and
  real_function_arrays;
- the rejection in `generic_layout_copies_mutable_data`, from
  errors/run/rejected_layout.

WebAssembly's closures don't need the restriction (wasm.md §3.1), although the
represent pass applies it there too. This plan would remove it everywhere, by
giving C, ssac, arm64 and the JIT what WebAssembly has.

## 1. Why functions can't be shared today

An indirect call casts the closure's function pointer to the call site's own
signature (c-representation.md §6.2). A closure made where a parameter is a
`Real`, called where it is a `QVal`, gets that argument in the wrong
register: a float register on one side, a general one on the other. A record
is a register pair, two words, against a `QVal`'s one. The represent pass
converts such a closure by wrapping it in an adapter. A closure that sits in
shared data can't be wrapped, because the other side would see the
wrapper, or a copy.

## 2. The design to port

In WebAssembly:

- **Each closure has a native entry, at its own signature, and a uniform
  entry,** whose parameters and result are all `eqref`.
- **A call through a closure** tests the closure's type for the call site's
  static signature (`br_on_cast`). If the test passes, it calls the native
  entry. Otherwise it boxes the arguments, calls the uniform entry, and
  unboxes the result.

Native functions already keep a uniform entry: the environment, then the
descriptors, then the parameters at their generic layouts (inlining.md §2).
What's missing is the call site's choice. A native version:

1. **The closure records its native signature's class:** a small integer, or
   a pointer to an interned signature descriptor, in `QClosure` beside the
   entry. This is an ABI change.
2. **An indirect call compares** the recorded class with its static
   signature's. If they're equal, it calls the native entry as now. If not, it
   calls the uniform entry, boxing and unboxing around it.
3. **The represent pass** then needs no adapter for a closure that changes
   signature, and shared data of functions passes as it is. `sameSlots`
   (c-representation.md §5.1) would treat functions as agreeing.

## 3. Costs and questions

- **Every indirect call gains a compare and a branch,** usually predicted.
  Measure the MLton suite and the compiler's own build, which make many calls
  through closures (hash maps' functions, iterators).
- **Closures grow by a word,** unless the class can share the entry's word.
- **The JIT's and arm64's call sequences, the C printer's indirect calls, and
  the ssac printer** all change, in both compilers.
- **Adapters made today for function conversions** could mostly go, which
  might pay for the compare. Count them before and after.
- **Whether to keep the rejection as a diagnostic** for anything still
  unsupported.

## 4. Done when

The function error tests above run in every mode, and the benchmarks show the
cost. The represent pass refuses them for WebAssembly too today, even though
its representation could run them, so that every backend accepts the same
programs.
