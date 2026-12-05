# Review of questlang/ and lib/ (2026-12-01)

A list of future improvements, from two independent reviews of the self-hosted
compiler (`questlang/`, 113,000 lines) and the library (`lib/`, 21,000 lines)
at `0b3dd6f74`, combined into one report. What has been done since is said
where it was listed, and a section left with nothing in it is gone: the
missed optimizations, whose three were made in `fa4edb7b`. §1 says how the
reviews were made and what they covered, §2 has the bugs found, and §3 code
that is right today but fragile. §4 to §7 are about how the code reads:
repeated patterns and what would replace them, what we would change in the
language, the largest functions and files, and the library. §8 lists tests
to add.

**What a recommendation may change.** This implementation stays as true as
it can to Quest as Cardelli described it (*Typeful Programming* and *The
Quest Language and System*, in docs/TypefulProgramming.md and
docs/TheQuestLanguageAndSystem.md), and changes it only where not changing
it would be impractical, as docs/extensions.md records for each change made.
That holds for the language and for the standard library those describe,
the flat modules of `lib/*.quest` (`arrayOp`, `stringOp`, `intOp`, `list`,
`conv`, `reader`, `writer`, ...). So where a recommendation here would change
either, it says what does the same work without: a function in one of this
project's own libraries (`lib/<category>/`, such as `util/maybe`,
`util/iter` and `collections/vector`, which may change), a new module beside
them, a convention in the compiler's code, or a tool. The language changes
themselves are gathered in §5, as what we would change if the language were
ours, not as a plan.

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
  (§2.22 to §2.24).
- **Static sweeps across all 546 `.quest` files** for Quest-specific traps
  (right-associative operator precedence, infix `mod`, string identity `is`,
  `minInt` negation) and idiom/complexity metrics (§4, §6).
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
  annotations of §2.21; §2.14 is the other hole known.
  Four things it refused that a reader coming from such languages might
  expect are in §5.1.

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
| all 546 `.quest` files (`questlang/` and `lib/`) | 134,300 | static sweeps & metrics (§2, §4, §6) |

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

### 2.21. Differences that may be intended

- **Recursion depth (implementation limitation).** The interpreter raises
  `runtime.stackOverflow` at a depth under 5,000 where compiled code runs
  200,000 deep. Documented in `docs/exceptions.md` §6 as an implementation
  limitation of each execution engine's call stack, not a language difference.
- **The REPL's echo** writes a value of an operator's application
  (`let k1: K(String Int) = ...`) as its tuple under the JIT and as
  `<hidden>` interpreted, and an auto value's function type as
  `Fun(: Int) Int` under the JIT and `Fun(n: Int) Int` interpreted. An
  auto value whose type component is an auto type is written with that
  type's descriptor name under the JIT, its variable renamed for identity
  (`auto :Auto $0 with a: #0 ... end`), and as written interpreted
  (`auto :Auto A with a: A ... end`; `tests/repl/auto_cycles`, pending in
  `tests/self-hosted/pending-jit.txt`).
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
  parameter's annotation (`x: List`, `x: Array(List)`, `x: Pair(Int)`), a
  `let`'s (`Array(Pair(Int))`), and an `exception` expression's payload
  (`exception e: List end`). `typechecker/elaboratetypes` checks a tuple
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
  should say that the two `k`s are different bindings. So with a module
  declared again at the REPL: a value of the old `box.T` given to the new
  `box.show` is refused as "`box.T` is not a subtype of expected type
  `box.T`" (`tests/repl/redeclared_module_types`).

### 2.24. What every reader of a dynamic document does alike, and may not be wanted

**Severity: low.** The compiled reader's faults that were here (a prefix of
`1-2`, `012` and `1.5.2` read as a number, a table whose abstract type is
its own representation, a parameter as its own witness) are fixed, with
its reals' digits (once §2.25), and
`tests/source/stdlib/dynamic_malformed.quest` and
`tests/differential/dynamic_malformed.quest` hold every mode to one answer.
Three things all the readers agreed on were found while writing those tests,
and decided (user, 2026-12-02):

- **An integer past an `Int`'s range** was the nearest `Int`, and is now
  refused by every reader (docs/dynamic.md section 2.6).
- **A tuple type that names a component twice** was read, and is now
  refused by every reader, as an auto type that does so is.
- **Depth** stays as it is: the compiled reader recurses once for each `[`,
  so a document nested deep enough ends with `runtime.stackOverflow`, and not
  `dynamic.error`. This said that a program can catch it, which is wrong:
  in compiled code the stack guard ends the process
  (docs/exceptions.md section 6), so a document nested deep enough, which
  may come from anywhere, ends the program that reads it. The decision to
  leave depth as it is was made with the wrong statement before it, and is
  to be asked again (section 3, "Serialization, values that hold
  themselves", has a limit on depth as one answer).

### 2.26. Four entries of the runtime's effects table are wrong

**Severity: low.** A wrong entry in the effects table is wrong code in value
numbering, cells and constants, and was checked by nothing.
`tests/python/test_runtime_effects.py` now calls each function of the table
whose entry denies a write, a raise or an allocation, with arguments at its
edges, and compares what the function could reach before and after; what it
cannot see is a call with other arguments, and an entry that allows more
than the function does, which costs only optimizations. Four functions do
what their entries deny. The test lists them in
`KNOWN`, with what each does, and fails when one is fixed, so that its line
goes too:

- **`quest_array_new`** is `memoryNone`, raises false, and raises
  `arrayOp.error` for a count whose size would wrap (2^61 and more, since
  `f51c9c6b`). Compiled code's `quest_check_array_count_at` refuses only a
  negative count, so a program can reach it.
- **`quest_register_abstract_type`** is allocates false, and stores a name
  not registered before with `quest_alloc`.
- **`quest_register_record_dict`** is allocates false, and grows its map of
  offset tables with `quest_alloc_sized` when it fills.
- **`quest_builtins_init`** is allocates false, and makes a string for each
  of the program's arguments and their array (`quest_system_init`).

The last three matter to `ssa/barriers`, which leaves out the barrier of a
store into an object allocated since the last call that may collect, and
takes a call to collect only if its entry allocates. Each is called as a
unit or the program starts, before any such store, which is why nothing has
gone wrong.

**Fix.** The four entries.

## 3. Fragile code

Right today, by a condition somewhere else that nothing checks. The items in
`codegen/`, `ssa/` and `ir/` were done in `c3546f01`, and those in `types/`,
`repr/` and the runtime in `c57459a0`, checked or said where they are
relied on. Of those left, five were made robust on 2026-12-04: the arm64
encoder refuses every field out of range; `wasm/codegen` passes the
statement after a body as a parameter, which each construct must choose; the
compiled echo cuts a cycle through an auto value, and its table grows; the
collector's checking modes check that an array's count is stored before the
next allocation; and `ssa/build/unit`'s initialized flag is safe at the REPL
too, which rolls back an input whose initializer raises
(`tests/repl/module_init_raises`). `ssa/runtimeFunctions`' effects are
checked by a test, and the entries it found wrong are §2.26.

The four below stay, each with what a fix would cost against what living
with it risks: they want a change of representation or format, or a design
the compiler has no place for yet.

- **`codegen/c/printer`, `emit` and `callsFunction`.** Whether a line of C
  may collect, and so whether objects being initialized need a barrier
  before it, is decided by scanning the line's text for an identifier
  before a parenthesis (`sizeof` aside) or `->fn))(`. It errs toward a
  barrier today. A new spelling of a call, through a macro that hides its
  parenthesis or a cast the scan takes for a separator, would drop barriers
  with nothing to notice. The operations that call should say so.

  *Fixing it* means each of the printer's 145 `emit`s saying whether its
  line calls (or the barrier decided per IR statement, from whether its
  operation may allocate), with the text scan kept only as a cross-check.
  That is a large, mechanical change to the backend that is no longer the
  default, whose barriers would come out where they do now. *Living with
  it* costs nothing today: the scan errs toward a barrier, the C goldens
  would show a barrier that moved, and `QUEST_GC_CHECK=barriers`, which
  tools/check's stress tier runs, finds an old object's unlogged pointer
  at a young one in whatever the tests run. What it would miss is a new
  call spelling in code the tests do not run under that check.
- **Serialization, values that hold themselves.** The writers give an
  `"@id"` only to a record, a tuple or an array, and refer back to one
  already written with `"@ref"`, so a cycle through any of those is written
  once. An option's payload, a variant's and an auto value's are written
  inline, with no `"@id"`, and are never entered in the table of objects
  met. A cycle through those has nothing to stop it: for

      Let Rec L = Option nil cons with var next: L end end

  an `l` made a `cons` and then given `next := l` holds itself through its
  payload, and `dynamic.extern` of it runs out of stack, in
  `lib/dynamic/valuewriter` (compiled code), in
  `questlang/values/dynamicwriter` (the self-hosted interpreter) and in the
  bootstrap's. A variant's `var` case and an auto value's `var` component
  make the same, by the same code (not tried). (Echo cuts such a cycle in
  every mode.)

  Two things make this more than fragile (tried 2026-12-04, in the JIT, a
  compiled program and both interpreters):

  - *Sharing is lost with no cycle, and no failure.* One `cons` cell with a
    `var head`, held twice by a tuple, is written in full twice and read as
    two cells: before, a store through one is seen through the other; after
    `extern` and `intern`, it is not. The same with a tuple for the cell is
    read shared. So docs/dynamic.md section 2.5's "preserve sharing" does
    not hold for a payload with a `var`, and this is a wrong value, read
    without complaint.
  - *The overflow cannot be caught but in the bootstrap.* Compiled code's
    stack guard prints `runtime.stackOverflow` and ends the process
    (docs/exceptions.md section 6); a `try` around the `extern` does not see
    it. The self-hosted interpreter's writer is compiled code, so an
    interpreted program's `try` does not either, though it catches its own
    deep recursion. In a session it would end the session (not tried). A
    list long enough and not cyclic ends the process the same way.

  *Fixing it* means a format change: an option's payload, a variant's and
  an auto value given an `"@id"` and entered in the table of objects met,
  in docs/dynamic.md section 2 and in every reader and writer
  (`lib/dynamic`, `questlang/values`, the bootstrap's, and
  `runtime/wasm/dynamic`). Its consequences: every option written costs a
  table lookup, and a list is a chain of options, so writing lists slows;
  a value that shares an option's payload without a cycle, written in full
  twice today, would be written once and referred to, so documents that
  existing programs write change; and a document with the new references
  cannot be read by an old reader.

  *Entering only payloads that hold a `var`* answers most of that. A cycle
  must pass through a slot that can be stored to (whether `let rec` can
  close one without is not checked), so the rule is enough for cycles, and
  it is the payloads whose sharing a program can see. An immutable list's
  cells are not entered, so lists do not slow; in compiled code a type's
  plan says which payloads have a `var`, once. That the rule depends on the
  type is not new: the type already says whether `{"@id", "@items"}` is a
  tuple or an array. Only an object reached more than once gets an `"@id"`,
  so the documents that change are the ones that lose sharing today, and
  the ones that cannot be written. A new reader reads every old document;
  an old reader refuses a new one only where such an `"@id"` is. What it
  still costs: a form for each (`{"@id": n, "cons": [...]}` would do for an
  option, since no label begins with `@`; a variant and an auto value want
  their own); and proxies, since an option held at a supertype is a view
  with its tags renumbered, so the writer must enter the original and a
  reader must make a view for an `"@ref"` read at another type, as each
  does for tuples, in four implementations.

  *Without a format change*, a limit on depth that raises `dynamic.error`
  would make the cycle and the long list failures a program can catch. It
  does not give back the sharing.

  *Decided* (user, 2026-12-04): both, the limit first. docs/depth-guard-plan.md
  has the limit, set from the stack that is left, and
  docs/shared-payloads-plan.md the format change, entering only what holds a
  `var`. A variant is left out there: nothing was found that stores to a
  variant's `var` case.

  *Living with it*, until then: a cyclic structure written through records or arrays,
  as the libraries' collections are, is written once, and an immutable
  payload shared without a cycle is written correctly, only larger. What
  fails is a circular list or tree made of options or variants alone, which
  ends the process, and a mutable payload reached twice, which is read as
  two.
- **The runtime's handles.** Nothing is finalized: a reader or writer not
  closed keeps its `FILE`, and a process never waited for keeps two
  descriptors and its place on `quest_process_live`. (A path or an argument
  with a NUL in it raises, and `writer.close` raises when `fclose` fails,
  since `c57459a0`.)

  *Fixing it* means finalization: the collector learning to run code for
  an object it finds dead (a registration, a queue run after a
  collection, an order for objects that reach each other), which
  docs/collector.md has no place for, and on wasm a JavaScript
  `FinalizationRegistry` whose timing the engine chooses. Its consequences
  are a collector that runs user-visible effects at times no program
  chooses, and closes that may never come before exit. *Living with it*:
  a program that forgets `close` keeps a descriptor until it exits, and
  `exit` flushes the C library's streams then, so output is not lost; a
  long-running program that opens files in a loop without closing them
  runs out of descriptors, as it would in C.
- **`ssa/barriers`, values of type `val`.** The check covers a stored `ptr`,
  and a `val` made from one by `toVal`. Any other `val` (a parameter, a
  load, a call's result) may be a pointer too, and is "left to the builder
  to judge": generic code's stores are checked by nothing.

  *Fixing it* statically means knowing whether a `val` is a pointer where
  generic code stores it, which only its type argument says, at run time;
  the only static rule is that every such store is a pointer's, which
  puts a barrier on every store generic code makes (vectors', hash maps'
  and arrays' of a type parameter), on the hottest paths of the library.
  *Living with it*: `QUEST_GC_CHECK=barriers` checks the result rather
  than the rule, at every minor collection, in whatever tools/check's
  stress tier runs; a store it would miss is one in code no test runs.

## 4. Repeated patterns, and what would replace them

Counted over both trees. Each is small where it stands; together they are
most of what makes the code long.

### 4.1. `maybe.isSome` then `maybe.unwrap` (2,309 and 2,396 uses)

`maybe.T` is abstract in its interface, so no client can `case` on it. Every
use tests and then unwraps, often several times in one expression:

```
if maybe.isSome(defs[v]) andif ssa.isOp(maybe.unwrap(defs[v]) ssa.opNull) then ...
```

The test and the unwrap are apart, so nothing ties the unwrap to the test,
and the value is named again each time. Three changes, in order of reach:

- **Make `maybe.T` manifest** (`Def T = Fun(A::TYPE) Option none some with
  val: A end end`), so that `case m when some with x then ... when none ...`
  works. The option's layout is unchanged, and `util/maybe` is this
  project's, so this needs no change to the language.
- **Add combinators** for what a `case` is heavy for: `maybe.map`,
  `maybe.bind`, `maybe.exists(m p)`, `maybe.each(m f)`, `maybe.orElse`. The
  line above becomes `maybe.exists(defs[v] fun(i) ssa.isOp(i ssa.opNull))`.
  The inliner already makes such calls free.
- **A binding form in the language** would serve best, but it is a change
  to the language (§5); the two above do the work without one.

Done in part: `util/maybe` has `map`, `bind`, `exists`, `each` and
`orElse`, `T` still abstract. The compiler uses `orElse` where the fallback
is a plain value; one whose fallback is a call stays an `if`, since
`orElse` would make it every time. `exists` and `map` are not used for the
one-line tests (157 and 5): in Quest each needs a lambda with its
parameter's type (`maybe.exists(pt fun(s: Shape): Bool s.kind?shapeTuple)`),
which says no less than the test and unwrap, and makes a closure in the
selector's and the type checker's hot code. Making `T` manifest waits for
a decision.

### 4.2. Loops that compute a flag or search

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

- A new module of functions over arrays, beside `util/iter` (`util/arrays`,
  say): `any`, `all`, `find`, `findIndex`, `count`, `map`, `forEach` and
  `fold` over an `Array(A)`, and the same for `vector` where missing, used
  in place of the loops. `arrayOp` is Cardelli's, and keeps its four.
- `iter.ofArray` already gives `util/iter`'s `any`, `all`, `find`, `count`
  and `fold` over an array, at the cost of an iterator the inliner may not
  remove; the module above would be the direct form.
- A `for x in xs do ... end` over anything with an iterator would be a change
  to the language (§5).

For vectors this is done: `a0ff9d55` added `vector.any`, `all`, `find`,
`findIndex` and `count`, and `f1891cae` uses them for 63 loops. The loops
left transform the match, keep the last one, search part of a vector or from
its end, need the index, or do other work as they go. Arrays are as above.

Arrays are done too: `util/arrays` has `any`, `all`, `find`, `findIndex`,
`count`, `map`, `forEach` and `fold`, and the compiler uses them for 115
loops: 95 flag loops (`any` and `all`, many as the one-line body of a
module's own `contains` or `mentions`), 10 searches for an element, 6 for
an index and 4 counts. The loops left keep the last match, compare
parallel arrays by index, have other effects, may raise before they would
stop, or set a flag assigned elsewhere.

### 4.3. Filtering a vector in place

50 uses of `vector.clear` and 22 of `let kept = vector.new`. Every pass that drops instructions builds `kept`, clears the block's
vector, and appends `kept` back (valueNumbers twice, constants, escape,
promote, hoisting's `removeMoved`). `vector.retain(v keep)`, and over it
`ssa.keepInstructions(blk keep)`, would be one line at each.

Done: `a0ff9d55` added `vector.retain`, and `358c2b76` uses it for six
filters; `ssa.keepInstructions` would only have renamed it. The loops left
replace instructions as they filter (escape, promote, scalars), number what
they keep (cfg, promote's slots), need each index (constants, wasm), or set
variables a closure can't capture (valueNumbers).

### 4.4. Results that must be thrown away

61 uses of `let ignored =` and 53 of `begin hashMap.insert(...) ok end`.
`hashMap.insert` and `hashSet.insert` return whether the key was new, and a
statement must be `Ok`. Nine modules define their own `put` to get round it.
A `hashMap.put` and `hashSet.add` returning `Ok` belong in
`collections/hashMap` and `hashSet`, which are this project's. Letting a block
discard a value would be a change to the language, and isn't needed.

Done: `a0ff9d55` added `hashMap.put`, `hashSet.add` and `vector.removeLast`,
and `583af961` uses them for 111 inserts and 12 pops and deletes nine local
wrappers. `bitset.insert`'s discards remain.

`bitset.add` now takes the discarded `bitset.insert`s.

### 4.5. Helpers defined again in each module

- `let eq(a: String b: String): Bool = stringOp.equal(a b)` in 31 modules.
  One `eq` in `questlang/common/strings`, imported where it is used, would
  do; `stringOp` is Cardelli's, and gains no operator for it.
- `alignUp` in three modules, `put` in nine, `copied` (an array's copy) in
  several.

Not done, on reflection: each `eq` is a one-line local name for
`stringOp.equal`, like the `Let Type = model.Type` lines beside it; a shared
one would save no lines and put a module boundary in front of the
compiler's commonest comparison. The three `alignUp`s are the same. The
nine `put`s went with 4.4; the `put`s and `copied`s left are unrelated local
names.

### 4.6. Sentinels where a `maybe` or an option would say more

`~1` for "none" in arrays of ints throughout the passes and the selector
(`indexOf`, `carryOf`, `slotAt`, `ptr`, `exact`), and two sentinels with two
meanings in places: promote's `kind` is `~2` before any access and `~1` once
two types meet; escape's `bound` is `~1` for none and `~2` for many. The
arrays are plain ints for speed, which is a fair reason; named constants
(`none`, `unaccessed`, `conflicting`) and one `isNone` would keep the speed
and say what is meant.

Done where a sentinel had two meanings: promote's `kind` names
`unaccessed` and `conflicting`, and escape's `bound` `unbound` and `many`,
as local constants, so the arrays stay ints. A lone `~1` for "no index" in
an int array is the idiom they are read by, and stays.

### 4.7. Parallel arrays for what is one record

`escape.State` holds `allocValue`, `allocBytes`, `alive` and `reasons`,
four arrays indexed alike; `scalars.State` has six such vectors for an
origin. An `Array(Candidate)` of tuples with `var` components would name
the thing and let a function take one.

Done in `ef2f1227`: escape holds an `Array(Candidate)` and scalars a
`vector.T(Origin)`.

### 4.8. Text as a hash key

Value numbering's key for an instruction, the conditions pass's key for a
comparison, bounds' `Form`, the constants pass's `siteKey`, and simplify's
load key are each built by concatenating `conv.int` and names. It works and
it can be printed, but it allocates a string for each instruction, and what
makes two keys equal is spread through the code that builds them. A key
type with its own `equal` and `hash`, or a pair-of-ints map in
`common/maps`, would be faster and would put the rule in one place.

Tried and not kept: interning the five keys through `common/keys` made the
compiler build itself no faster (30.7 s against 31.0 s, 134.6 s of user
time against 135.2 s, three runs each on a quiet machine), so the strings
were not a measurable cost. And it read worse: each one-expression key
became a sequence of `keys.int` and `keys.str` statements with numeric tags
where the text had said what it was, about 115 lines more, and the rule of
equality stayed spread through each key's building, as with the strings.
The text keys stay.

### 4.9. A case listing every opcode to say `false` (22 places)

`ssa/nodes` has `OpInfo` "so that the passes and the backends read rather
than list opcodes". Several predicates aren't in it and list all fifty
opcodes: hoisting's `reinterprets`, tailCalls' derived-address case, the
selector's `condition`, `fuses` and `bitOf`'s `source`, peephole's
`conditional`. Each is a fact about an opcode. Either add them to `OpInfo`
(`reinterprets`, `derivesAddress`, the backend's own in a table of its own),
or let these use `else`: the exhaustive list protects nothing when the
answer for a new opcode would be `false` anyway.

Done in `7242a0eb`: `OpInfo` gains `reinterprets` and `addressFrom`, which
hoisting, tailCalls and `bitOf` read, and the backend's own cases
(`condition`, `fuses`, `conditional`, minst's `withLabel`) use `else`.

### 4.10. A tuple copied to change one field

`runtimeFunctions.fresh` and `registration` each rebuild a six-field tuple
to set one field, and `ssa.copyInst` exists so that a field added to `Inst`
is copied everywhere. A functional update (`t with fresh = true`) is what
these want, and it would be a change to the language (§5). Without one, a
function beside each such type that copies it with one field changed
(`withFresh(t b)`), as `copyInst` does for `Inst`, keeps the listing of its
fields in one place.

Done for `runtimeFunctions`: `fresh` and `registration` go through
`withFlags`, which lists the six fields once.

### 4.11. State in module-level variables and the environment

- `selects.converted` is a module-level vector that `selectUnit` fills and
  `straightenUnit` reads later; `represent` has `planning`, `adapting` and
  `alikeness` the same way. Each is a hidden argument between two calls, and
  one reason the units can't be compiled in one process at once.
- `passNames.skipped` splits `QUEST_SKIP_PASSES` each time it is called;
  `simplify.setting` reads `QUEST_INLINE` when the module starts. One record
  of settings, read once by the driver and passed down, would make both
  explicit and testable.

Done: `straightenUnit` finds the functions `selectUnit` converted
from their code (a block ending in selects and a jump, which only that pass
makes), and `represent`'s three are a `Planner` made for each unit and held
in its `Representer`. `QUEST_SKIP_PASSES` is read once, when `passNames`
starts; with `QUEST_INLINE` already read once, neither needed a settings
record.

### 4.12. Linear searches where a map is at hand

`runtimeFunctions.callWrites`, `function` and cells' `calm` scan the table by
name for each call instruction, beside `byName`, a map of the same table.

Done in `70a118ad`: `runtimeFunctions.lookup` reads `byName`, and these use
it.

### 4.13. Curried vs uncurried polymorphism and minor dead code

- `lib/` uses 320 curried `All(A::TYPE) All(...)` signatures and 0 uncurried
  ones, while `questlang/` uses uncurried `All(A::TYPE x: ...)`. Inside `lib/`
  (`deque`, `sort`, `hashMap`), this forces explicit `:A` type arguments on
  nearly every internal call. Standardizing on uncurried type parameters where
  type arguments are inferred from value arguments (keeping curried for
  constructors like `new(A::TYPE)`) would remove the noise.
- `types/subtyping.mod.quest` (`isNamed`, line 155) is dead code after
  `powerBoundOf` was extended to `typeApp`.

`isNamed` is not dead: the reflexivity rule uses it
(`subtyping.mod.quest`). Uncurrying `lib/`'s signatures would change every
caller's type arguments, the compiler's after a release; it waits for a
decision.

### 4.14. From the third reading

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
  external type (docs/extensions.md) declared in their modules would carry
  its C type itself; their interfaces, Cardelli's, would not change.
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

Done from this list: `shapes.kindIs` went for `s.kind?shapeX`, at
192 places (the constants stay, since they are what builds a shape);
`arm.converted` is an `Array(nodes.Conversion)` of `copied`, `component`
and `mentions`; `ir/lower` makes a module's record with one `memberRecord`
(the third walk computes the exports, another job); and `Thunker` is
`unit` and four records, `ThunkCache`, `KnownVariables`, `Lambdas` and
`Hoisted`, with the descriptor-parameter loops two helpers and `passing`
setting a call's descriptors. `unitTypes` stays in `ir/describe`, whose
pass calls it to fill `staticData.types`. The external types and the
clone and walk listings are as above.

## 5. Things that we would change in the language

The patterns of §4 come from a few things Quest lacks. These are what we
would change if the language were ours to change. It is Cardelli's, so none
is planned: each says what does the same work in the language as it is, and
that is what the code should use.

- **Binding when testing.** `if let x = m then ...` would remove §4.1 at the
  root. Instead: make `maybe.T` manifest, so that a `case` binds its
  payload (`case m when some with x then ...`), and give `util/maybe` the
  combinators §4.1 lists. Neither changes the language.
- **Functional update of a tuple or record:** `t with a = 1 end` (§4.10).
  Instead: a function beside each type that copies it with one field
  changed, as `ssa.copyInst` copies an `Inst`; where there are many, a tool
  could write them from the type.
- **Iteration over a collection:** `for x in xs` (§4.2). Instead: functions
  that take the loop's body as a function, in a new module of functions over
  arrays and in `vector` and `util/iter`; the inliner makes the calls and
  the closures free where it matters.
- **An early exit from a function.** Without one, a function that can finish
  early keeps a `let var early = maybe.none(...)` and tests it at the end
  (`typechecker/bindings.elaborateFun`), or nests each step inside the last
  one's `else`, which is where the deepest nesting in the tree comes from
  (§6). Instead: each step a function of its own that returns a `maybe.T`,
  chained by `maybe.bind`, so that the function reads as its steps in order;
  or, where it is rare, an exception of the function's own caught at its
  end.
- **A type for what doesn't return.** `diagnostics.fail(:Ok "...")` takes a
  type argument so that it can stand where any type is wanted, and the IR
  needs `sUnreachable` after it. A bottom type would make it
  `diagnostics.fail("...")` anywhere. Instead: the type argument, which is
  how Cardelli's polymorphism says "any type", and costs a few characters
  at each call.
- **Named arguments.**
  `symbols.newValueSymbol(binder binderT false false false c.functionDepth 0)`
  can't be read without the definition. Instead: flags as options of their
  own (`option immutable of Mutability end`), or the arguments as a tuple
  whose components are named where it is made (`tuple let mutable = false
  ... end`). Both are Quest as it is.
- **Operator precedence.** Binary operators have none and group to the
  right: `x * 100 + y` is `x * (100 + y)`. The code is braced where it
  matters, but `sort`'s `low + {high - low} / 2` is right only because of the
  grouping, and three of this review's own tests were wrong the first time.
  Instead of a change to the grouping: a warning for an unbraced mix of
  operators, from the compiler or `quest fmt`, which changes no program's
  meaning and costs nothing at run time.
- **Dispatch that keeps the case.** Many functions take a whole node, `case`
  on its form again, and end with `else checks.unexpected("a function" ...)`
  for the cases their caller already excluded (`elaborateFun`,
  `checkPolymorphicFun`). A `case` that narrowed the node's type in its arm
  would let them take the node. Instead, with no change: each case's
  payload a named type (`Def`), and the dispatcher passing the payload
  (`x`), so those functions take only what their case holds, and the
  branches and their error paths go.

### 5.1. Four refusals in higher-order code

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
  small extension, and the only one of the four worth considering; it is a
  change to the language, though, and the `Def` does the same without one.

## 6. Size and shape

The longest definitions were divided where their parts are separable
(`runtimeModule`, `unflushedBuildModules`, `options`, `newGraph`,
`funTypeAdapters` and `emitFunTypeAdapters` as mirror images,
`numberFunction`, `promoteFunction`, `checkFunction`, `structural` per
constructor, `externalCall`'s long cases), with the compiler's output byte for
byte the same. Two stay long on purpose: `wasm/codegen.intrinsic` (340 lines)
is a flat case mirroring `wasm/externals`' table row for row, and
`interpreter/treewalk.evalIn` keeps its dispatch and its tail-position cases
inline, as the interpreter's hot loop, with its cold cases moved out. The
longest now:

| Lines | Definition |
|--:|---|
| 340 | `wasm/codegen.intrinsic` |
| 257 | `repr/staticdata.describeDescriptor` |
| 236 | `ssa/barriers.functionProblems` |
| 234 | `codegen/c/headers.compileInterfaceToHeader` |
| 229 | `ir/slots.operation` |
| 219 | `wasm/codegen.prim` |
| 214 | `interpreter/builtins.filled` |
| 211 | `ssa/passes/scalars.replaceFunction` |

Those after `intrinsic` were not in the earlier table and have not been
looked at for division.

- **The largest files.** `wasm/codegen` is one module of 6,305 lines,
  `codegen/c/printer` 3,599, `ir/lower` 2,475. The SSA builder was split
  into `build/calls`, `control`, `aggregates`, `objects` and `values`; the
  WebAssembly backend and the C printer would divide along the same lines.
- **Nesting.** Lines indented 40 columns or more: `typechecker/bindings`
  146, `types/subtyping` 85, `typechecker/aggregates` 73,
  `codegen/c/declarations` 66. In `bindings` it is the lack of an early exit
  (§5): each check that passes opens another level.
- **Three consumers of the IR.** The C printer, the SSA builder and the
  WebAssembly backend each implement every IR operation. arm64.md §7 lists
  where the SSA takes each of the C printer's decisions; a like table for
  WebAssembly, and shared helpers in `repr` for what all three compute (a
  slot's offset, a tag's number), would make a new operation one place's
  work less often three.

The comments are a strength throughout: nearly every definition says what it
is for and why, and the passes' interfaces state their conditions precisely
enough that this review could check the code against them.

## 7. The library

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
- **Functions over arrays** belong in a new module of this project's
  (§4.2): `arrayOp` is Cardelli's, and stays as he gave it.
- **`util/maybe`** needs to be manifest and to have combinators (§4.1).
- **Collections that return a flag** need forms that return `Ok` (§4.4).
- Not read: `realmath`, `bignum`, `json`, `regexp`, `realconv`, `strutil`,
  `format`, `text`, `datetime`, `btree`, `files`, and the rest. `btree`'s
  delete and `realconv`'s rounding are where a reading would start.

## 8. Tests to add

The tests this section listed were written in one change, and every mode
passes them:

- **Run tests** of §2.1's table, in a function and at top level
  (`language/operand_order`); exported function `var`s, a polymorphic one
  too, called before and after an assignment, from top level and from a
  function (`modules/exported_vars`); and the programs of §2.4, §2.9,
  §2.10, §2.11, §2.16 (with a record, a variant and a tuple beside the
  option), §2.17, §2.18 and §2.19 (`language/closure_shadowing`,
  `inspect_equal_types`, `operator_identity`, `generic_adapter_conversion`,
  `tag_collision`, `ok_locations`; `modules/emptysig_import`,
  `oview_import`, `genadapt_import`).
- **Top-level code and module initialization:** `language/toplevel_globals`
  and `modules/initglob_import`, whose loops, tries and calls are at top
  level and in a module's initializers.
- **A library test of the range limits** of §2.22 and §2.23
  (`stdlib/substring_range_limits`).
- **Error tests:** `recursive_values/` (§2.5), `duplicate_names/` for each
  construct of §2.6 (and `tests/differential/duplicate_names.quest` gone),
  four escapes in `existentials/` beside those there were (§2.8), and
  `kinds/`, twenty-two phrases of kinds and operators that the error suite
  had none of. Five of those are reported at line 1, column 1 (§2.21).
- **A REPL transcript** of a package bound again
  (`tests/repl/redefined_package`).
- **The runtime functions' effects** (`tests/python/test_runtime_effects.py`,
  §2.26) and **the encoder's immediates** at their limits against clang's
  bytes (`tests/self-hosted/encoder_limits.py`, §3).

Writing them found the bootstrap behind the self-hosted compiler in two
places, now fixed in it too: §2.17's adapters, and the address of a
top-level `Ok` var in its C backend (§2.19). WebAssembly ended out of
memory for an array whose size in bytes would wrap natively, where native
code raises `arrayOp.error`; now it raises too. It also found §2.7's module
half open, since fixed: a module declared again at the REPL has abstract
types of its own (`tests/repl/redeclared_module_types`); and the effects
and encoder findings above.

Left to do:

- **The differential harness** (`tools/differential`, docs/testing.md
  §2.11) is not among `tools/check`'s suites. Its list of programs that
  disagree is down to seven, each with its reason, and six of those are
  differences that may be intended (§2.21) or error recovery that reports
  more errors in some modes than others; it could be a suite now. §2.1 was
  found this way within minutes of being suspected, and no golden could
  have shown it: every compiled mode agreed with every other. §2.4 is the
  other side of that: there the compilers were right and the interpreters
  wrong, which is why the harness takes no mode as the reference.
