# A Guard on Depth

A plan, not yet started (2026-12-04), the first of two: [shared-payloads-plan.md](shared-payloads-plan.md) follows
it. It makes a dynamic document or value nested too deep raise `dynamic.error`, where
today it ends the process, and sets the limit from the stack that is left and not from a count of levels.

## 1. Today

`dynamic.extern` and `dynamic.intern` recurse a level of the value. What happens when the stack runs out depends on
what is running ([exceptions.md](exceptions.md) §6):

| Running | A value or document nested too deep |
|---|---|
| Compiled code, the JIT | The stack guard prints `runtime.stackOverflow` and ends the process. No handler sees it. |
| The self-hosted interpreter | The same: its writer and reader (`questlang/values/`) are compiled code. An interpreted program's own deep recursion is caught, by a count of calls. |
| The bootstrap | Python's `RecursionError`, raised as `runtime.stackOverflow`, which a program can catch. |
| WebAssembly | The engine's trap, which the program cannot catch ([wasm.md](wasm.md) §6). Not tried for `dynamic`. |

Three things reach it:

- **A value that holds itself through an option's payload, a variant's or an auto value's,** which the writers do not
  enter in their table of objects met ([questlang-review.md](questlang-review.md) §3). Tried: a `cons` cell whose
  `var next` is the cell ends the process after about 600,000 levels of the compiled writer's scan.
- **A long list** that is not cyclic, written or read.
- **A document from anywhere,** nested deep enough in its value, or in its type table.

`util/json` has the same fault with no `dynamic` in the program: `scanValue` recurses once for each bracket with no
limit, so `json.parse` of a text nested deep enough ends a compiled program. This plan leaves that as it is (the
user, 2026-12-04), and §2.4 has what follows from it.

## 2. The Design

Two layers: one unsound primitive that says whether the stack is nearly gone, and one module with a sound interface
over it, which is all that the walks see.

### 2.1. The Primitive

    stackLow(): Bool

in `os/value` (`lib/os/value.int.quest`), in a section of its own after "Unchecked". True when less than a fixed
margin of the main thread's stack is left.

- **In the runtime** (`quest_value_stack_low`, `runtime/quest_code.c`) it compares the address of a local with the
  stack's low end, which the stack guard records at its start (`quest_stack_low`, `runtime/quest_exceptions.c`), and
  which is made visible to `quest_code.c` for this.
- **The margin** is a constant in C, in bytes: enough for the levels between two checks (§2.2), a raise, a handler,
  and a collection. 1 MB of the 64 MB to begin with. It is the only constant, and is the same in every backend,
  since it is not a depth.
- **A `Bool` and not a count of bytes.** A count would mean something else in each backend and nothing on
  WebAssembly, and would put the margin in Quest code.
- **Where the stack's end is not known** (no guard: a platform that is neither macOS nor Linux with glibc) it is
  false, and such a platform is as it is today.
- **WebAssembly** has a row of its own in `questlang/wasm/externals` that answers false (`extFalse`, as
  `quest_system_is_terminal` has). Without one the `quest_value_` prefix's rule would make it raise `value.error`.
- **Its effects** (`ssa/runtimeFunctions`): it reads no memory the SSA knows, but two calls are not one, so it may
  not be merged or moved out of a loop.
- It adds an external, so the ABI moves, with both corpora and `tools/externals`.

### 2.2. The Guard

A library module, `dynamic/depth`, one of `lib/dynamic`'s own as `dynamic/plans` is and not a module for programs
(the user, 2026-12-04). It is an unsound module with a sound interface, as `writer` and `conv` are in the library and
`jit/target` in the compiler ([modules.md](modules.md) §4.4):

    T::TYPE
    new(limit: Int): T          (* limit: the levels allowed where the stack cannot be asked *)
    enter(d: T): Bool           (* false if one level deeper is not safe; the level is not entered *)
    leave(d: T): Ok

`enter` answers and does not raise, so that the module imports no one's exception: a caller raises its own
(`dynamic.error`). No figure about the stack is exported.

- **The native implementation** counts levels, and asks `value.stackLow()` at every 16th. The common path is an
  increment and a compare. The margin of §2.1 covers 16 frames of the largest guarded function many times over.
  `limit` is ignored.
- **The WebAssembly variant** (`lib/dynamic/depth.wasm.mod.quest`, as `lib/dynamic` has one) is the count alone against
  `limit`, and does not import `os/value`. The limit a caller passes is chosen for WebAssembly, where nothing else
  uses it; what it should be is measured in step 5.

### 2.3. Who Uses It

Every walk makes one `T` for a call and brackets each recursion with `enter` and `leave`.

- **Compiled code:** `lib/dynamic/valuewriter` (the scan and the emit) and `lib/dynamic/valuereader` (the value's
  read).
- **The self-hosted interpreter:** `questlang/values/dynamicwriter` (`scan`, `encodeValue`) and `dynamicreader`
  (`typeOf`, `value`). They stay sound modules, since `dynamic/depth`'s interface is sound. The interpreter is compiled
  code, so it has the native implementation and its real stack; the compiler built for WebAssembly has the count.
- **WebAssembly's runtime:** `runtime/wasm/dynamic`, through the variant.
- **The bootstrap** keeps Python's limit, and raises `dynamic.error` where `extern` or `intern` meets a
  `RecursionError`, so that every mode raises the same exception.

**Interpreted programs.** Neither interpreter loads a module that imports `os/value`. `lib/dynamic`'s modules are
already supplied built in (`builtinModule`, `builtin_module`), so an interpreted program reaches `dynamic/depth` only
if it imports `questlang/values` itself, as a test of the compiler's modules may. Whether one does is checked in step
2; if so both interpreters supply `dynamic/depth` built in too, the self-hosted one's calling the native functions and
the bootstrap's counting against `limit`.

**The type side.** A type table can be a chain of a million nested array types, and making descriptors, making
plans, the reachability walk, `util/dynamicTypes`' `canonicalTable` and `readTable`, and the interpreter's `typeOf`
recurse over types. These sites are not listed yet; step 0's test is what finds them.

### 2.4. What It Does Not Do

- **`util/json`'s parser is not guarded,** and three readers parse with it before they walk anything:
  - *Compiled code* parses a document's type table with `scanValue`. A table's text is nested no deeper than the
    format's grammar makes it (the list, a node, its components, a pair), so the reader counts the brackets of the
    table's text before it parses, as `json.take` counts a document's, and refuses one nested past that: a rule of
    the format, and not a limit on the stack.
  - *The self-hosted interpreter and WebAssembly's runtime* parse the whole document to a tree, and a value may be
    nested to any depth. The guard on their walks comes after the parse, so a document nested deep enough still ends
    the process in the parse. What they can do without `util/json` changing is count the text's nesting first and
    refuse past a number, which is the count this plan set out not to have, for these two alone; or stay as they
    are. Step 4 decides, with what the parse's frames cost measured.
  - `json.parse` in a program of its own is as it is.
- **Sharing stays lost** for a payload with a `var` ([dynamic.md](dynamic.md) §2.5). A value that holds itself so
  raises `dynamic.error` and is still not written. [shared-payloads-plan.md](shared-payloads-plan.md) is for that,
  and step 0's test of such a value changes there from the error to the document.
- **The interpreters' limit on calls** (1,000, a count) stays. It is one number in both so that their output agrees.
- **Other recursion in compiled code** still ends the process. Making the overflow itself an exception means a check
  at every function's entry, or unwinding out of a signal handler from any point.
- **The depth at which a document is refused differs** by backend, and by how deep the caller was. Tests use depths
  far to either side: a thousand levels are read everywhere, ten million refused everywhere.
- **Only the main thread's stack** is known, which is all there is.

## 3. Steps

Each step is committed with its tests passing.

0. **Tests of today's behaviour,** pending where the process ends: a value that holds itself through an option, a
   list of ten million cells written, a document nested ten million deep in its value, one whose type table is a
   chain as long, and one whose table's text is nested as deep; each expecting `dynamic.error`, in every mode
   `tools/differential` runs. And the same shapes a thousand deep,
   which must go on being read.
1. **The primitive:** `value.stackLow`, its external, the WebAssembly row, its effects, the ABI. A test in
   `os_value`'s: false at the top level, true inside a recursion deep enough, false again after it returns.
2. **`dynamic/depth`** and its WebAssembly variant, with a test of its own in every compiled mode, and the
   interpreters' built-in modules if an interpreted program reaches it.
3. **Compiled code's writer and reader,** and the count of a type table's brackets.
   `benchmarks/dynamic/run.py` before and after: the bar is 1% on every workload, and a guard that costs more is
   checked less often before anything else is tried.
4. **The interpreters:** `questlang/values/`, the bootstrap's `RecursionError`, and what is done about the parse
   (§2.4).
5. **WebAssembly's runtime,** with its limit measured in wasmtime and in node.
6. **The type side:** whatever of step 0 still ends the process.
7. **The documents:** `dynamic.md` §2.5, §2.6 and §3.6, `libraries.md` (`os/value`, `dynamic/depth`),
   `exceptions.md` §6, and the review's two items. This plan is then deleted.

## 4. Open

- **The parse before the walk** in the self-hosted interpreter and on WebAssembly (§2.4): a count for those two, or
  as they are.
- **A check at every 16th level** is a guess, as is 1 MB. Step 3 measures the first; the second wants the largest
  guarded frame known, in each backend.
- **Whether a collection deep in a walk** needs more stack than the margin leaves is not checked.
