# Exception Tracebacks (`docs/exceptions.md`)

This document specifies how an uncaught Quest exception is reported, with where it was raised and the Quest functions
active at the time, in the tree-walking interpreter (`quest/interpreter/treewalk.py`), the IR interpreter
(`quest/interpreter/ir_interp.py`), and compiled code (`quest/ir/`, `quest/codegen/c/`, and `runtime/`), and in their
self-hosted counterparts in `questlang/` (whose arm64 backend passes raise sites as the C printer does).

---

## 1. Goals

1. **The raise site, exactly, everywhere.** Every backend reports the source location of the `raise`, or of the
   checked operation (division, array index, variant tag), that raised the exception. This is the part users need
   most, and it is cheap and exact in every backend.
2. **The active Quest functions, most recent first.** The interpreters report every frame. Compiled code reports an
   ordered subsequence of them: the compiler's inliner and the C compiler inline functions and turn tail calls into
   jumps, and those frames are lost. A frame compiled code cannot attribute with certainty is left out, never
   guessed. Fewer frames from compiled code is accepted, not a bug to fix (§2.4).
3. **No cost to code that does not raise, nor to raises that are caught.** Compiled function entry and return are
   unchanged: no shadow stack, no frame links. Entering a `try` costs a few stores (§5.2). A raise walks the stack only
   when the exception will not be caught.
4. **One format.** The driver renders an uncaught exception like any other located error, with the source line, and
   the frames after it; a binary run on its own prints the same information as plain lines (§2).

---

## 2. Output

### 2.1. Through the Driver

An uncaught exception is a diagnostic located at its raise site, followed by its frames:

```text
example.quest:4:26: error: Exception: int.error
    let inner(n: Int): Int = n / 0;
                             ^
  in inner
  in outer
  in <main>
```

The `in` lines are a `trace` field on `Diagnostic` (`quest/common/diagnostics.py`), rendered after the source line
and any notes. Run-error goldens
(`tests/golden/errors/run/*.error`) match the substring `error: Exception: <name>`, which is unchanged.

An exception raised inside an external C primitive (`quest_string_get_char`, say) has no raise site: the diagnostic
has no label, and the first frame is the Quest function that called the primitive (when it was not inlined). An
exception raised in a library module's Quest code (`raise error` in `lib/dynamic.mod.quest`) is located in that file.

A non-`Ok` payload is shown on the header line (`Exception: E with 42:Int`): the payload as echo writes a value, and
its type as the raise wrote it. The interpreters know both; in compiled code each raise with such a payload passes them
to the runtime (`quest_raise_typed_at`: the descriptor of the payload's type, static or made from the function's type
parameters' descriptors, and the type's text, fixed when the raise is lowered), and the exception state carries them
(`QExceptionState.payload_type` and `payload_text`), so that a handler's re-raise and `raised.reraise` show them too.
A payload of a module's abstract type is shown as `<hidden>` in compiled code, where the interpreters show its
representation.

### 2.2. From a Binary

A compiled program run directly prints the same information on `stderr`, without the source line:

```text
Exception: int.error
  at tests/source/errors/run/divide_by_zero.quest:4:13
  in inner
  in outer
  in <main>
```

The `at` line is omitted when there is no raise site. File names are `display_file_name` (`quest/common/location.py`)
of the source file, fixed at compile time. The `run_c_compiled` phase parses this output into the diagnostic of
§2.1, reading the named file for the source line (and rendering without it if the file cannot be read).

### 2.3. Frame Names

Interpreters and compiled code name frames the same way:

| Construct | Name | Example |
| :--- | :--- | :--- |
| Function bound at the top level (`let f(x: T): U = ...`, `let rec`, `let f = fun ...`) | its binder | `factorial` |
| Function bound in a module's body | module name `.` binder | `strutil.split`, `M.helper` |
| Function bound inside another function `p` | `p` `.` binder | `outer.step`, `strutil.split.step` |
| Function that is not let-bound | enclosing name `.<anon>`, or `<anon>` at the top level | `map.<anon>` |
| Module initializer | module name `.<init>` | `strutil.<init>` |
| The program's phrases | `<main>` | `<main>` |

A module's name is the last component of its canonical path (`strutil` for `util/strutil`), or the name a program
gives a module it declares. Compiler-generated functions (closure environments' thunks, function-type adapters,
`type_app` thunks, module export wrappers) have no name and are never reported.

`k > 1` consecutive frames with the same name are printed as one `in <name>` line followed by
`  ... <name> repeated <k-1> more times`.

### 2.4. Compiled Code Lists Fewer Frames

The exception and its raise site are the same in every backend (but a payload of an abstract type, §2.1). The frames
are not: compiled code lists an ordered subsequence of the frames the interpreters would list without their tail calls,
often far fewer, and that is accepted. The interpreters drop the frame of a function that calls in tail position
([interpreter.md](interpreter.md) §3.3), where compiled code may list it as the frame of code inlined into it.
The compiler's inliner ([inlining.md](inlining.md)), and the C compiler at `-O2` for generated C, inline functions
into their callers, and the frames of functions inlined, or called by a jump in tail position, do not exist at run
time; recovering them would need either a shadow stack (a cost on
every call, against §1's third goal) or reading the C compiler's debug information for inlined code. For

```quest
let a = 1
let e = exception E end
let f(n: Int): Int = raise E end
f(a)
```

the interpreters list `in f` and `in <main>`, and compiled code only `in <main>`, since `f` is inlined into the
program's initializer. Frames are also lost in a gcc cold section when the driver's flag does not apply (§5.3), and
all of them on a platform without the unwinder's functions. Whatever is listed is in the interpreters' order and
ends with `<main>`, and nothing is listed that was not running.

To see every frame, run the program with the interpreter (`--stop-after interpret`) or the IR interpreter
(`--stop-after run_ir_represented`), which report the same raise site.

### 2.5. The JIT

A program or REPL input that the JIT runs (by default, unless `--no-jit`; [jit.md](jit.md)) is compiled code, so it
reports exceptions as §2.1 and §2.4 describe, perhaps with fewer frames, and runaway recursion ends the driver (§6).
Running in the driver's process, it also differs in a way of its own: the frames it lists stop at the input's `<main>`,
leaving out the driver's. A fatal runtime error (such as an unrecoverable internal failure) is reported as the compiled
program's is, at its site in the input's file, and ends the input, not the driver: `os/code`'s call, which runs the
input, returns it as an exception named `fatal: ` and the message (`quest_fatal`), which no handler in the input
catches; on WebAssembly the runtime holds it while the host runs an input, and traps. jit.md §4 lists the differences
with the rest.

---

## 3. Raise Sites

### 3.1. In the IR

`ir.Unit` has the source map of its file (`source_map`, from the environment's when the unit is lowered), and the IR
nodes that can raise have `offset: Optional[int]`, copied from the typed expression they are lowered from: `ir.Raise`;
`ir.Prim` (integer and real arithmetic); `ir.Payload` (`v!tag`); `ir.MakeOption` (a computed ordinal);
`ir.ArrayRep`, `ir.Index`, `ir.AddrElement`, and `ir.StoreElement` (array counts and bounds); and
`ir.Inspect` (an auto value no case matches). The passes copy offsets with the nodes, as they copy everything else.

The IR lowers calls of the standard library's `arrayOp.new`, `get`, and `set` to the array operations themselves,
so their errors are located at the call. The tree-walking interpreter runs `lib/arrayop.mod.quest`, whose functions
raise the errors themselves, so it locates them in that file: the one place the backends report different sites.

A try's handler raises the caught exception again when no branch matches, with its own terminator,
`ir.Reraise(exception)`, which keeps the original raise site (and, in compiled code, the original frames; §5.4).
`ir.Raise` always makes a new raise. An `else` branch that names the exception holds it as a value of `raised.T`
(`ir.CaughtException(exception)`, a heap copy of the handler's state in compiled code), and `raised.reraise` raises it
again as `ir.Reraise` does, from anywhere ([raised.md](raised.md)).

### 3.2. In the Interpreters

`QuestException` already has `offset`, and `in_unit` (`quest/common/diagnostics.py`) attaches an imported unit's source map
to errors raised while elaborating it. Raise sites use the same two fields rather than a new location type:

- The tree-walking interpreter's scopes have the source map of the file whose code runs in them (`RuntimeEnvironment.
  source_map`: the program's, set by the interpret phase, or a module file's, set when the module is loaded). Every
  closure is applied by `run_closure`, which gives an error raised in the closure's body the source map of the scope
  the closure was made in, unless the error has one already; so does a module's initialization. So an exception
  raised in `lib/dynamic.mod.quest` is rendered in that file, not at its offset in the program's source.
- The IR interpreter sets `offset` from the raising node and the source map from the unit, for errors the operation
  raises that are not located already.
- `ir.Reraise` and a non-matching `TypedTry` raise the original `QuestException` object, so its site is kept, and so
  does `raised.reraise`, whose value holds that object. An `else` branch that names an exception first gives it the
  source map and frames of its own frame, if it has none (it was raised there), as leaving the frame would, since
  raising it again from elsewhere must not give it the frame `raised.reraise` runs in.
- An exception raised by a `@qchecked` builtin backing an `external` has no offset: there is no Quest location to give
  it (§2.1).

### 3.3. In Compiled Code

The C printer turns an offset into a string literal `"file:line:col"`, one per raising site.

- `ir.Raise` prints `quest_raise_at(exc, payload, "file:line:col")`.
- The checked operations and their cold helpers have `_at` versions that take the location
  (`quest_int_div_at`, `quest_check_array_bounds_at`, `quest_check_array_count_at`, `quest_real_divide_at`,
  `quest_check_option_ordinal_at`, `quest_raise_variant_error_at`, `quest_raise_dynamic_error_at`, ...). The literal
  is referenced only on the failing branch, so the path that does not raise is a compare-and-branch alone.
- The versions without `_at`, which the runtime's primitives use, raise with a null location.
- A fatal run-time error with a site prints the same `at` line after its message.
- `QExceptionState` has `const char *loc`, so a caught exception carries its raise site into the handler, and
  `ir.Reraise` prints `quest_reraise(state)`, which raises with the same location.

---

## 4. Frames in the Interpreters

The interpreters may keep per-call state, so they keep an explicit stack of frame names.

- `RuntimeEnvironment.call_stack: list[str]` is shared by every scope and by both interpreters, which call each other
  (the IR interpreter runs imported library modules with `treewalk.py`, and library functions call back into IR
  closures).
- The interpret phase and the IR interpreter's `run` push `<main>` while running the program (the IR interpreter's
  around its imports too, which the source interpreter runs when the program's import phrase runs); both push
  `<module>.<init>` while initializing a module (`run_module_init`, `Interpreter.in_frame`); and both push a function's
  name for the duration of each call (`run_call`, for closures of both kinds, functions defined as externals included),
  popped in a `finally`. A call in tail position renames the frame on top to its callee's instead of pushing one
  ([interpreter.md](interpreter.md) §3.3). The functions the IR passes make push nothing.
- `QuestCompilerError.frames: Optional[tuple[str, ...]]`, rendered as `Diagnostic.trace`, is set the first time an
  error leaves a frame without them (`note_frames`), to the stack reversed. A re-raise keeps them. Fatal run-time
  errors have frames as exceptions do.

Names are given by the rules of §2.3 where functions are made (`frame_name`, `quest/common/diagnostics.py`). A let-bound
function is the value of a `TypedLetValue`, which both consumers see, so the binder needs no field of its own:

- The tree-walking interpreter names a closure when it makes it (`make_closure`), from the binder, if any, and the
  frame making it, which is the function lexically enclosing it (or `<main>`, or `M.<init>`). `QClosure.trace_name`
  is kept by `instantiate`; `QClosure.name`, which printing shows, is unchanged.
- `ir/lower.py` names a function the same way from the frame of the code being lowered (`_Lowerer.frame`), and sets
  `ir.Function.trace_name`. Specialized clones and lifted closures keep it.

The two implementations of the rule are checked against each other by the tests of §6.

---

## 5. Frames in Compiled Code

### 5.1. Whether an Exception Will Be Caught

Compiled code finds the frames by walking the native stack, which is only possible before `longjmp` unwinds it. To
avoid walking the stack for exceptions that are caught, a raise first asks whether a handler will catch the exception.

A `try`'s handler compares the exception with each branch's pattern, in order, with `is`; with an `else` branch it
catches everything. A pattern is an expression, evaluated after the exception is caught. When every pattern is
**pure** (an immutable variable, a constant such as a built-in exception, or a field of a module record) evaluating it
before the try's body gives the same value, so the try can record what it catches when it is entered:

- `ir.Try` has `catching` and `catches`: `CATCH_LISTED` and the atoms of its patterns, evaluated before the try
  (`lower.py` hoists them); or `CATCH_ALL`, when it has an `else` branch; or `CATCH_ALL_TRACED`, when its `else`
  branch names the exception ([raised.md](raised.md) §5); or `CATCH_UNKNOWN`, when some pattern is not pure. The
  handler still tests the patterns, against the hoisted atoms.
- `QExceptionHandler` has `const QException *const *catches` and `int64_t n_catches`, with `-1` for `ALL`, `-2` for
  `UNKNOWN`, and `-3` for `ALL_TRACED`. Entering a `try` stores them, from a local array of the catch atoms that lives
  as long as the try's block. The handler is popped on every way out of the block.

`quest_raise_at` walks the handler chain from the innermost handler:

- a handler that catches the exception, or catches everything (`ALL`): it **will be caught**. Set
  `quest_current_exception` and `longjmp`.
- a handler that does not list it: go on to the next.
- an `UNKNOWN` handler: it **might be caught**. Capture the frames (§5.4), then `longjmp`. An `ALL_TRACED` handler
  will catch it, but may give it to `raised.reraise`, which should report the frames of the raise, not its own; so it
  is treated the same.
- the end of the chain: it **will not be caught**. Print the exception and its frames from the live stack (§5.3) and
  `exit(1)`, without allocating.

`quest_reraise` walks the chain the same way from the next handler out, and prints the captured frames, if any, when
the exception will not be caught. Without captured frames (a raise that was going to be caught, re-raised from a
handler that did not match), it prints the frames from the live stack, which start at the re-raising handler's
function. That is accurate for that point in the program, and happens only when a handler with an `UNKNOWN` pattern
did not match.

### 5.2. Function Tables

Each generated C unit (a program's `.main.c`, a module's `.mod.c`) emits a table of the C functions it defines that
have names, with their names:

```c
static const QFuncEntry qr_funcs[] = {
    { (const void *)&qf_inner_1, "inner" },
    { (const void *)&qf_outer_2, "outer" },
    { (const void *)&main, "<main>" },
};
```

Module initializers are listed as `M.<init>`. Unnamed functions are not listed, and need not be (§5.3).

Each unit registers its table where it registers its record dictionaries, in `qr_register_dicts`, which `main` and
each exported module's initializer call before any code of the unit runs: `quest_register_funcs(qr_funcs, n)`. No
link-time step, generated file, or naming convention for tables is needed. The runtime sorts the registered entries
by address the first time it prints frames.

Taking the address of every named function means the C compiler can no longer drop unused arguments or change the
calling conventions of those static functions. (The printer already makes a static closure of every function, which
takes its address, though one that is not used is dropped.) `tests/perf/measure.py` ([testing.md](testing.md)) shows no
measurable difference in the benchmarks' run times with the tables.

### 5.3. Walking and Attributing Frames

On macOS on arm64, the runtime walks the chain of frame records. Every function there that calls another keeps one:
`x29` points at its caller's `x29` and the return address. The arm64 backend's functions always keep one
([arm64.md](arm64.md) §3.10), and so do clang's non-leaf functions, since clang keeps frame pointers on Darwin. A raise
is a call, so every frame below it has a record. For each frame:

- the walk reads the record at `x29`, which gives the return address, `ip`, and the caller's `x29`, and stops at a null
  or misaligned record, at one that does not lie above the last, or at the stack's base;
- `dladdr(ip - 1)` gives the start of the function containing the call, from the symbol table, which has static
  functions (`ip - 1`, because a call to a `noreturn` helper may be a function's last instruction);
- the frame is attributed to the table entry whose address is **exactly** that start, and skipped if there is none.

The walk needs no unwind information, so it steps through code without any, such as the JIT's
([jit.md](jit.md) §3.9). A stripped binary has no local symbols, and its frames may be attributed to the nearest
exported function before them; the driver does not strip binaries.

Elsewhere (Linux with glibc, macOS on x86-64) the runtime walks the stack with the platform unwinder (`<unwind.h>`),
since clang and gcc emit unwind tables at `-O2` by default: `_Unwind_Backtrace` visits each frame, `_Unwind_GetIP`
gives its `ip`, and `_Unwind_FindEnclosingFunction(ip - 1)` gives the start of the function, from the unwind tables.
Linux's tables (`.eh_frame`) describe each function on its own. (macOS's compact unwind tables describe a run of
adjacent functions whose prologues are alike as one entry, so their start can be an earlier function's, which is why
the walk on macOS uses the symbol table.)

Both searches for a start are slow, and `dladdr` scans the whole symbol table, the debug map's entries for the line tables too
([arm64.md](arm64.md) §3.16), so a program that raises often from the same calls spent most of its time in them
(zebra under arm64 ran at 2.07 times C's time instead of 1.45). The runtime caches each return address's start, in a
direct-mapped table of 1024 entries; code is never unloaded, so an entry stays right.

Exact matching attributes nothing by proximity. Frames in the runtime, in the C library, below `main`, and in
compiler-generated functions match no entry and are skipped. An inlined function's code belongs to the function it
was inlined into, as it should. Code that gcc moves to a separate cold section (`f.cold`, which holds the calls to
raise helpers) has unwind information of its own, so it matches no entry, and the frame is lost rather than
misattributed; the driver passes `-fno-reorder-blocks-and-partition` when the host compiler is gcc so that the
raising function's frame is kept. On platforms without these functions the runtime prints no frames.

Frames are printed as they are walked, with repeats collapsed (§2.3), so there is no depth limit.

### 5.4. Captured Frames

When an exception might be caught (§5.1), the raise captures its frames before `longjmp`: the function starts of
§5.3, already collapsed into runs, as `(start, count)` pairs, up to `Q_MAX_TRACE_RUNS` (64) runs, with a flag when
there were more. The capture is allocated with `quest_alloc_bytes` and referenced from `QExceptionState`
(`const QTrace *trace`), so a handler's copy of the caught exception keeps it, even if the handler raises and catches
other exceptions before re-raising. The runs are attributed to names when they are printed. When truncated, the
output ends with `  ... (traceback truncated)`.

---

## 6. Running Out of Stack

Non-tail recursion depth is bounded by each execution engine's call stack — an implementation limitation, not a
language difference. Because the interpreters have a much smaller call-depth limit than compiled code's OS stack, a
program with deep non-tail recursion (such as `let rec f(n: Int): Int = f(n + 1)`) hits `runtime.stackOverflow` much
earlier in the interpreters, and ends differently in the interpreters and in compiled code.

**The interpreters raise `runtime.stackOverflow`.** A call that would make more than 1,000 calls of Quest functions
active at once (`MAX_CALL_DEPTH` in `quest/interpreter/primitives.py`, `maxCallDepth` in
`questlang/interpreter/primitives`, `<main>` counting as one) raises the exception `runtime.stackOverflow` (exported by
`lib/runtime`) instead of calling. It is an ordinary exception: a handler's `when runtime.stackOverflow` or `else`
catches it, and the program goes on, and the REPL reports it and rolls the input back ([repl.md](repl.md) §5).
Uncaught, it is reported like any other, its frames collapsed:

```
fib.quest:1:49: error: Exception: runtime.stackOverflow
    let rec fib(n: Int): Int = if n < 2 then n else fib(n - 1) + fib(n + 2) end; fib(10)
                                                    ^
  in fib
  ... fib repeated 998 more times
  in <main>
```

The tree-walking interpreters locate it at the call that would have gone too deep; the IR interpreters' calls have no
offsets, so theirs has no site. The limit is the same in both implementations so that their output agrees, and low
enough for both to reach it before their own stacks run out: the bootstrap raises Python's recursion limit to 50
frames per call, and a `RecursionError` that comes first (a body of very deeply nested blocks) is raised as
`stack.overflow` too; the self-hosted interpreter, compiled code itself, uses about 10 KB of C stack per call of
a simple function (with `util/maybe`, `util/iter`, and `collections/vector` inlined into its units), within the main
thread's stack, which both compilers link every program with at 64 MB on macOS (`-Wl,-stack_size`,
`compilerRunner.stackFlags`; the system's 8 MB held barely 1,000 such calls).

**Compiled code ends.** Compiled code does not count its calls. Runaway recursion runs into the guard page below the
main thread's stack, and a handler for the fault, on a signal stack of its own (`quest_install_stack_guard` in
`runtime/quest_exceptions.c`, on macOS and on Linux with glibc), prints `Exception: runtime.stackOverflow` and the frames running,
with no site, and exits with status 1, as for any uncaught exception (§2.2); output written before is flushed. On macOS
on arm64 the frames are walked from the faulting context: its `pc`'s function, then its `x29`'s chain (§5.3). A handler
cannot catch it. Other faults keep their default action. The C compiler and the SSA (`ssa/passes/accumulate`, [ssa.md](ssa.md)
§4.1) may turn some runaway recursion into a loop, such as `1 + f(n + 1)`, which then runs forever rather than
overflowing. Since the self-hosted interpreter is compiled code, the handler also reports the rare overflow of its own
stack that comes before its limit.

**The library's walks of data from outside stop first.** A recursion as deep as a value or a document is, and not as
a program's own calls are, cannot be left to end the process: the document may come from anywhere. `os/value`'s
`stackLow` says whether less than 1 MB of the main thread's stack is left (`quest_value_stack_low`, beside the
handler, from the same limit), and `dynamic.extern`, `dynamic.intern` and the subtype check under `dynamic.be` ask it
as they go down and raise `dynamic.error`, which a handler catches ([dynamic.md](dynamic.md) §3.6, Depth).

---

## 7. Testing

1. **Run-error goldens** (`tests/golden/errors/run/*.error`) remain only for errors with no site (raised inside an
   external, or a layout conversion error), and match the unchanged header.
2. **Raise sites:** the run error tests (`tests/errors/run`) run in every phase that runs programs, the four
   `run_ir_*` phases included, and their `(* ERROR *)` comments check the line of the site: a `raise` in the
   program, each checked operation, a raise in a module's function (`raise_in_module`, in `raiser.mod.quest` beside
   it), a raise in a function the program passes to a module (`raise_in_callback`), and a re-raise through a `try`
   whose branches do not match (`reraise_keeps_site`). A unit test in `tests/python/test_quest_driver.py` runs a
   binary directly and checks the format of §2.2.
3. **Interpreter frames:** `tests/python/test_tracebacks.py` checks the frames of programs with nested and
   recursive calls, an anonymous callback, a module's functions and a callback from one, a re-raise, and a module
   initializer that raises, and that the full output of `interpret` and of the four `run_ir_*` phases is identical.
4. **Compiled frames:** for the same programs, `run_c_compiled` reports the same header and raise site as
   `interpret`, and its frames are a non-empty ordered subsequence of the interpreter's that ends with `<main>`
   (not the same frames, §2.4).
   Separate cases cover each outcome of §5.1: an exception caught by a listed handler, by `else`, not caught, and
   re-raised through an `UNKNOWN` handler.
5. **Running out of stack** (§6): `language/stack_overflow_caught` catches `stack.overflow` in every interpreter
   phase, the run error test `stack_overflow` checks its site in `interpret`, the REPL transcript `stack_overflow`
   goes on after it, and `test_tracebacks.py` checks its frames in every interpreter and the compiled report.
