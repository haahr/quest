# Task List

Known problems and planned work that nobody has started yet. Each task describes what is wrong or missing, how to see
it, where to start, and when it is done. Remove a task when the work lands.

---

## A few library modules inlined into their importers, as in a whole program

**Problem.** Separate compilation inlines nothing across modules ([ir.md](ir.md) §8.6), so outside `util/maybe`
every `isSome`, `isNone`, `unwrap`, and `some` is a call, at the generic layout of an abstract type. Measured in
[iter.md](iter.md) §2: a `filter` reaching its held element through `util/maybe` took 305 instructions per element,
and the same stage with an option type of its own, 143; util/iter's stages hold their elements in slots of their own
for that reason (rule 5). Two other fixes were weighed and set aside (2026-11-22): making `maybe.T` manifest gives up
the abstraction, and importers would have to write `?some` and `!some.val` for any gain; carrying every module's
small bodies in `.qi` files changes the separate compilation model, under which an importer depends on interfaces
alone.

The idea: a short list, fixed in the compiler, of library modules that every importing unit sees as a whole program
would, with their abstract types transparent to shapes and their members open to inlining and specialization. The
candidates are `util/maybe`, `util/iter`, and `collections/vector`: small or hot, polymorphic, and stable. A user's
own modules keep the interface-only model. The prelinked modules (`conv`, `int`, `string`, ...) are already a tier
of their own, always compiled apart (ir.md §4.1); this adds a tier always merged.

**Measured** ([benchmarks.md](benchmarks.md) §36, 2026-11-22), with a whole program that compiles the three apart:
they account for all of a whole program's gain in `benchmarks/iter/` (`filter` 153 instructions per element
separately, 45 whole), and for 56% of it in the compiler, 2.5% of the separate compiler's instructions retired
(whole: 4.5%). Inlining the three into separately compiled units, without the rest of a whole program, may gain
somewhat less there.

**Built (2026-11-24)** ([ir.md](ir.md) §8.6, [benchmarks.md](benchmarks.md) §43): importers copy the three
modules' small functions (all of `util/iter`'s), with every shape still opaque. A build of the compiler costs 1.33
times one without copies, the compiler built retires about 3.5% fewer instructions, and `benchmarks/iter`'s
pipelines run as a whole program's. Ten other rules for what to copy were measured and not kept (§43). Left:

- **util/iter's own slots** may give way to `util/maybe` (iter.md rule 5), measured.
- **The sources' 12%.** Every unit that imports an inlined module elaborates and lowers its source. The module's
  own compile could write its lowered IR beside its object for importers to read, which needs an IR serialization
  and builds ordered so that importers wait.
- **Whole programs.** `shapes.transparent` substitutes through each type before its cache, and whole programs cost
  3.6 times. A shape built structurally, taking a representation where it meets an abstract application and sharing
  the shapes of the parts, would not pay it. Not profiled.
- **Instances whose layouts disagree** (`iter.T(Real)`) stay calls. If iterators over `Real` or records matter, the
  conversion could be a view rather than a copy.
- **A program's own modules.** `--inline-module` is tested on one module of a test's. Nothing records the choice
  between builds but the `.qi` mark's freshness, and no error names a module it cannot serve (one with variants, or
  without a source).
- **`collections/hashMap`** as a fourth, measured the same way.
- **`util/maybe` alone** peaks at 9.6 GB building the compiler, against 5.5 GB for all three: one run, not explained.

**Done when.** The listed modules' calls are inlined in separately compiled importers, util/iter's own slots may give
way to `util/maybe` (iter.md rule 5 then says so), and the driver build's instructions retired and `benchmarks/iter/`
are in benchmarks.md; or the idea is dropped with its measurement.

---

## string.getSub, catSub, and conc in Quest, over an unfilled string

**Problem.** These three are externals (runtime/quest_runtime.c) only because Quest has no way to allocate a string
without filling it. Written in Quest over `string.new` and `string.setSub`, they keep `setSub`'s `memcpy`, but
`new(n c)` first fills all n bytes, so each byte is written twice: a cost on long strings that the C versions don't
pay. A review of the library's externals (2026-11-23) found every other cheap external either moved to Quest without
loss or worth keeping in C (string comparison, the string builder, `real.format`, and `strtod` lose 1.2 to 100 times
in Quest, measured on arm64).

**Where to start.** An allocation the runtime and every backend provide, such as `string.uninitialized(n)` (zeroed
where a backend must, as WebAssembly's `array.new_default` is), and the three functions written over it in
lib/string.mod.quest, as runtime/wasm/core.mod.quest already writes `catSub` and `conc`.

**Done when.** The three are Quest, a micro-benchmark of each on long strings shows no loss against the C versions,
and their runtime functions and interpreter builtins are gone; or the primitive is judged not worth adding.

## An array copy in arrayOp

**Problem.** lib/arrayop.int.quest offers only `new`, `extent`, `get`, and `set`, so a program that needs a copy of an
array writes the loop itself. The first element supplies the fill value, so an empty array needs its own case.

**Where to start.** A `copy` in lib/arrayop.mod.quest, along these lines:

```quest
let copy(A::TYPE a: Array(A)) =
  begin
    let n = extent(a)
    if n is 0 then array of :A end
    else
      let b = array of(n a[0])
      for i = 1 upto {n - 1} do
        b[i] := a[i]
      end
      b
    end
  end
```

A runtime primitive (a `memcpy` on the C and arm64 backends, `array.copy` on WebAssembly) would avoid filling `b`
before overwriting it, as with the string task above.

**Done when.** `copy` is in the interface, with a test, and the hand-written copies in lib/ and questlang/ use it; or
it is judged not worth adding.

## What the error-message help left out

**Problem.** The help for names, mismatches, and syntax errors (diagnostics.md §4.1–4.2) left four things out:

- a missing import of a library module (`nothing named 'vector' is imported; collections/vector :
  collections/Vector imports the collection`), which needs the list of `lib/` interfaces where a lookup fails;
- the location of the declaration in the help for `Iter.T` and an unapplied `vector.T` (`where it is declared, at
  3:13`), which needs the declared type's span where the subtype failure is found;
- a note on the usual syntax error naming a construct still open where the parse stopped, left out since nearly
  every error inside a block would carry it;
- several syntax errors in one report, which needs recovery points in the grammar and the engine.

**Where to start.** `typechecker/near_miss.py` and `questlang/typechecker/nearMiss` for the first two;
`syntax/unclosed.py` and `questlang/syntax/parser/unclosed` for the third.

**Done when.** Each is in both compilers with an error test, or judged not worth it.

---

The entries below are the performance work benchmarks.md names as left and nothing has taken up: not done since, not
in [optimization-experiments.md](optimization-experiments.md), and not declined (collected 2026-11-25). Each is
measured by instructions retired (`tools/perf/counts.py`) on whole programs at a thirty-second of the suite's counts,
unit by unit through arm64 and ssac; a change under 1% on every program it aims at goes into
optimization-experiments.md instead.

## The arm64-built compiler's larger heap

**Problem.** The arm64-built compiler's heap is 1.25 times the ssac-built one's at its largest compiling the driver
(6.9 against 5.5 GB at `-j 1`), and its collector takes 1,640 more samples (benchmarks.md §47). The two compile the
same source, so the difference is in what their code keeps reachable.

**Where to start.** `tools/perf/gcstats.py` or `retention.py` on both compilers compiling one large unit: whether
the live bytes after a collection differ, and if so which stack maps keep more. A value in a spill slot or a
callee-saved register past its last use, which a stack map counts as live, is the likeliest cause.

**Done when.** The cause is named and fixed, or shown to be the stack maps' precision and recorded as such.

## Fewer exception handlers entered

**Problem.** A `try` whose body cannot raise still pushes a handler, and a raise whose handler is in the same function
goes through the runtime rather than jumping (benchmarks.md §3.5; arm64.md §6.2). Inlining makes the second commoner.
knuth-bendix, boyer, and model-elimination raise and catch constantly; arm64's `try` no longer calls `_setjmp`
(arm64.md §3.6), but the push and the raise through the runtime remain.

**Where to start.** The IR, for every backend: a body with no call and no raise needs no handler; a raise to a
handler in the same function is a jump to it with the payload.

**Done when.** Both are in, with tests, on every backend, WebAssembly included, and measured on those three programs.

## The collector's growth target counts a recyclable block as in use

**Problem.** After the compiler's collections the blocks in use are 3.2 times the live lines and 6.6 times the live
bytes, so a `-j 8` worker's heap reaches 2.2 GB for 223 MB of data (benchmarks.md §16.3), and barnes-hut's 451 MB for
3 MB live (§17.2). Memory, not time.

**Where to start.** The target computed after the sweep in `quest_gc_sweep`, `runtime/quest_gc.c`; collector.md §9.6.

**Done when.** The target counts live lines, and the compiler's maximum resident size and the suite's times are
measured.

## WebAssembly's slowest programs, profiled

**Problem.** Through node, imp-for takes 35.0 times MLton's time, wc-scanStream 91.2, knuth-bendix 27.1, fft 15.3,
and matrix-multiply 8.16 (benchmarks.md §35.3); §25.1 says they wait for a profile of their own. Typed arrays were
measured slower (wasm.md §9.2).

**Where to start.** node's `--cpu-prof` on each, as wasm.md describes for the compiler.

**Done when.** Each one's time is accounted for, and what would fix it is a task or a note in
optimization-experiments.md.

## Small hot loops kept from crossing a 4 KB page (arm64)

**Problem.** A small loop that crosses a 4 KB page runs at about 1.8 times the cycles: string-concat's loop, 32
bytes after hoisting, takes 1.11 G cycles instead of 0.62 G when `nop`s before `main` move it across `0x24000`
(benchmarks.md §50.2, §51). Hoisting moved this build's loop clear of the boundary, but any change to preceding code
can put a loop back across one, as the `Ok` word did (§52.2: 1.11 G cycles again). A loop of S bytes that starts on a multiple of a power of two at least S never
crosses that power of two, nor a page.

**Where to start.**
- **Which loops:** innermost loops (`machine.loopDepths`) whose blocks are contiguous in the layout and whose hot part
  is at most 64 bytes (perhaps 128), cold blocks left out. In `chains`, `questlang/codegen/arm64/codegen.mod.quest`,
  mark each one's first laid-out block with the next power of two at least its size, at most 64.
- **Assembly:** before a marked block, `asm.mod.quest` emits `.p2align 5, , MAX` (or 6), MAX limiting the `nop`s
  (say 12 bytes), so the assembler pads only when the loop would cross. A function with a marked loop starts on that
  alignment; the others keep 16 (`functionStart`, §20).
- **The JIT:** `encode.mod.quest` does the same, placing such functions on the same alignment and inserting the
  same `nop`s; it knows exact offsets, so it can pad only when the loop would cross.
- **The `nop`s' cost:** they run once per entry when a rotated loop's guard falls into the loop. The cap bounds that;
  better, where the block before the loop ends in an unconditional branch or a return, the padding goes there.

**Done when.**
- The padding sweep on string-concat (0 to 128 bytes, and the pads near 4 KB, §51), also built without the hoisting,
  shows flat cycles.
- All 46 programs are counted (instructions, cycles, code size), fib and tak watched for §20's layout swings.
- The arm64 goldens are updated and the JIT tests pass.
- It is kept if it removes the penalty with no losses elsewhere, or recorded in optimization-experiments.md if not.

## A cheaper closure entry for code taking or returning a `Real` (arm64, the JIT)

**Problem.** A call through a closure passes a `Real` as its bits in a general register; code that takes or returns
one natively is reached through an entry, `<code>_entry`, which calls it and converts around the call
([c-representation.md](c-representation.md) §6.2, [ssa.md](ssa.md) §2.2). The extra call and return cost zern 3.5%
of its cycles (16.8 M calls of `unop`'s `f`), and simple 4.5%, which is too much for its 1 M such calls
([benchmarks.md](benchmarks.md) §52.1).

**Where to start.** In arm64 and the JIT, a closure entry placed before the code: a move from each general register
to its float register (and of each later word to its own), falling into the code with no branch; and a function
returning a `Real` sets `x0` as well as `d0` at each return, since a closure entry's caller reads `x0`, and a tail
call may return straight to it. The entry's symbol stays `<code>_entry`, so closures and static closures don't
change; `adapters.realEntry` builds the entry today. Before it, find simple's cause: its profile shows different
functions hot, so the cost may be placement or what is inlined, which the fall-through entry wouldn't touch. The C
printers keep their wrappers, which clang may inline.

**Done when.** zern's and simple's cycles are within 1% of `158a4267`'s, counted as §52.1 counted them, with no
other program worse; the arm64 goldens are updated, and the fixed point and the JIT tests pass.

## A store's barrier in tail position of a function returning an `Ok`

**Problem.** Code a closure points to returns `Q_OK_VAL`'s word for an `Ok` (ssa.md §2.2), so an `Ok` function
ending with a call of a C function that returns nothing calls it and then returns `Q_OK_VAL`, where it used to tail
call it. The commonest such call is a store's barrier: `quest_barrier` is 17% of peek's samples, and peek runs 2.3%
more instructions (benchmarks.md §52.2).

**Where to start.** A barrier that returns `Q_OK_VAL`'s word: `quest_barrier` and `quest_barrier_slot` (and their
SSA table entries, `ssa/runtimeFunctions`) marked as returning an `Ok`'s word, so that the tail-call pass takes them
as it takes Quest code's (`okTailPops`); the C printers' `callsOkCode` would take them too. Measure it on the 46
programs; peek is the one to watch.

**Done when.** peek's instructions are back within 1% of `b1a03273`'s, no program is worse, and both compilers'
suites pass.

## Functions over records and variants in shared data

**Problem.** A closure made where a parameter or result is a record or a variant (a register pair) can't serve where
it is a `QVal` word, so compiled code refuses an array of such functions (or a `var` component, or a cell) used at
both types: "functions whose signatures differ by a record or a variant" (`errors/run/record_function_arrays`,
`errors/run/rejected_layout`; [c-representation.md](c-representation.md) §5.1). Every other scalar is passed as a
word where a closure is called. Nothing in the tests, the library, the compiler or the MLton programs needs more
(2026-11-30), so this waits for a program that does.

**Where to start.** A class check where such a function is read from shared data: the class in the closure's
layout, a check of it at the read, and a trampoline converting the arguments where it differs. The design and its
costs are in optimization-experiments.md §6, and the designs not taken in §4.2.

**Done when.** record_function_arrays runs as a run test in every mode and across mixed backends, with the check's
cost measured on the 46 programs.

## Function-type adapters as IR functions

**Problem.** A function-type descriptor's thunk, adapter, and invoker are still built twice, by the C backend
(`codegen/c/declarations`) and by the SSA builder (`ssa/build/adapters`); `ir/thunks` made the other wrappers IR
functions for this reason. They read the adapter closure's descriptors (their parameters' and result's types,
`invoke`), call `quest_convert` with run-time descriptors, pack and unpack an array of QVal arguments, call
`quest_fun_signature_equivalent`, allocate with `quest_layout_adapter_closure`, and keep the `quest_adapt_<tag>` and
`quest_invoke_<tag>` symbols the descriptors name: operations the IR does not have.

**Where to start.** The operations each needs, as IR operations: the verifier, the IR printer and interpreter, the C
printer, the SSA builder, and wasm would each learn them.

**Done when.** Both copies are gone, the adapters are functions of the unit, and the programs that convert functions
(`tests/source/conversions/`) pass on every backend. The C changes shape, so `tools/c-diff` is a review, not a check.

## The module system's binding elaborator passed, not hooked

**Problem.** `typecheck.elaborateProgram` installs `elaboration.hooks.elaborateBinding` and leaves it, so a library
compiled later in the same process (one a program imports, compiled to C) reaches the finished program's checker;
`checker.forBinding` makes that harmless (a checker of the library's own environment, recording into the old one's
errors). The bootstrap's checker instead passes its own elaborator to `elaborate_module`, and only units loaded from
files use the hook.

**Where to start.** `modules/elaboration`'s elaborateModule taking the elaborator as an argument, from the type
checker's module phrases; the hook kept for the loader's units.

**Done when.** No hook outlives a check, both compilers agree on which elaborator an imported module's members get,
and the error tests (`--errors`, both compilers) show any change of reported errors, each reviewed.

## Strings that still name things across modules

- `repr/externals`' generated table is rows of strings, read through `repr/externalFunctions`' typed rows; a typed
  format for `tools/externals`' output would change the ABI corpus's text, so it waits for an ABI bump for another
  reason.
- wasm's `externalValue` matches the library's constants (`QUEST_REAL_*`, `QUEST_INT_*`, the writer streams) by name.
- `genericLayout.signatureRepresentation` is a C-spelled string key, which `ir/simplify` compares.

**Done when.** Each is a typed row or an option, or recorded here as not worth it.

## Two observations to check

- **simple reports `gc minors: 0` for 465 collections** (benchmarks.md §34). Likely §17.2's rule that a heap whose
  blocks in use stay under half of the 64 MB minimum has only full collections; confirm, and say so in collector.md.
- **mlyacc's heap held 1.31 MB live against C's 0.73** (§24.2 item 9), measured under the conservative scan. Stack
  maps (§18) scan only what is live across each call; measure it again, and drop it if the difference is gone.

---

## Go-to-definition of an interface's manifest name in its module

**Problem.** In a module that uses its interface's `Def Foo` without repeating it (docs/modules.md), the language
server's go-to-definition on `Foo` finds nothing: the module's view of the interface holds copies of its symbols,
which no declaration site records.

**Where to start.** questlang/lsp/navigation: an occurrence with no binder whose name is a manifest name of the
module's own interface resolves to the interface's declaration (`declaredIn`), which needs the module's interface
unit in the index.

**Done when.** Go-to-definition and hover on such a name reach the interface's `Def`, in a test/lsp case.

## A function exported as another module's (WebAssembly)

A module that binds an exported function's name to another module's function, `let isBuiltinName = dt.isBuiltinName`
where its interface has `isBuiltinName(name: String): Bool`, compiles and links natively. On WebAssembly its
importers fail to instantiate: `Import "questlang/values/dynamicjson" "isBuiltinName": function import requires a
callable`. The backend exports a function for each function definition, and this binding is a global holding a
closure. Found by `wasm_selfcompile` when `values/dynamicJson` forwarded six names to `util/dynamicTypes`
(2026-12-02); the six are functions that call the library's for now. Either the backend exports a function that
calls the closure, or the typechecker's view of the export tells importers it is a value.

## Where the interpreters and compiled code still read documents differently

`tests/source/stdlib/dynamic_value_writer_random.quest` made 787 documents on 2026-12-03, once compiled code held an
unlinked abstract type's name to one representation ([dynamic.md](dynamic.md) §3.5); compiled code refused 62 of them
and the interpreters 54, of which 53 were the same. So the test runs compiled alone. (It makes 797 since it shares
option and auto values, 2026-12-05, of which compiled code refuses 66; the interpreters' were not counted again.) What
is left:

- **An auto type whose one component is its parameter** (`{"auto":{"bound":null,"components":[["a",1]]}},{"param":0}`),
  with a value `{"@type":"Int","@value":[26]}`. The interpreters read it, and write it as a `Dynamic` holding 26: they
  take the type for `Dynamic`'s own, whatever the component is called. Compiled code refuses it, as the serializer in
  C did. Nine of the documents. Which is right is to be decided first: `Dynamic` is such a type, but its component is
  not named `a`.
- **An unlinked abstract type in a cycle of types** (a variant with a case of the abstract type, whose representation
  is an auto type with a component of the variant). The interpreters refuse an unlinked abstract type whose
  representation or arguments mention a type still being made (`abstractType` in `values/dynamicReader`, `closed`),
  which depends on where in the cycle the document's type is; compiled code reads it. One document.
- **A document refused part way** has given its abstract types' names their representations, or not, by how far each
  reader had come. No document of the test shows it but the one above.
- **WebAssembly's runtime** has no check for an abstract type that is its own representation (read from its code, not
  tried), which `dynamic_value_reader`, pending there, would show.

## Shared objects: what is left

A shared object is written at the least of the types it is reached at, with `"@as"` where its first place has
another ([dynamic.md](dynamic.md) §2.5). Left from that, and from before it:

- **An `"@as"` type under other witnesses.** Where the type to name mentions an enclosing auto type's parameter and
  the object was reached at it inside other auto values than the place it is first written, `extern` raises
  `dynamic.error`. The type means there what its own witnesses made it mean, which the table could say with the
  parameter replaced by the witness; no program in the tree does this.
- **Two auto values with different witnesses.** Whether an `"@ref"` to an auto value read under one enclosing witness
  can be read under another, at a component whose type is the parameter, and so be seen at two types. Noticed and
  not tried.
- **An escaped `"@id"` key** (`"\u0040id"`) in compiled code's reader, which compares bytes on its first reading and
  finds members on its second. Noticed and not tried.
- **Copies can be told by identity.** An object whose types have no least and share no `var` component is written
  once for each of the least among them, so `is` on the two views is true before and false after.

## A canonical type table in less than quadratic time

`util/dynamicTypes`'s `canonicalTable` merges equivalent nodes by rounds of refinement, each over every node, until
a round splits no class. A chain of $n$ types (each an array of the next) splits one class a round, so $n$ rounds:
writing a value whose type is a chain of 10,000 takes 17 s, of 20,000 110 s, and of 40,000 six minutes (arm64,
2026-12-04), nearly all in the rounds' keys (a string built and looked up for each node each round). No declared type
is such a chain, but a document's may be, and reading one is fast, so a program that writes back what it read can be
made to spend minutes. The same code is the interpreters' and WebAssembly's.

**Where to start.** Hopcroft's refinement, which splits by the smaller half and is $O(n \log n)$; or, cheaper, a
round that revisits only the nodes with a child whose class split in the round before.

**Done when.** A chain of 100,000 types is written in seconds, with every table of `dynamic_value_writer`'s tests
unchanged.

---

## A bare polymorphic function where a function type is expected (held)

**Problem.** `vector.map(depthTable vector.toArray)`, with `depthTable` a `vector.T(vector.T(Int))`, is rejected:
"synthesized type 'All(A :: TYPE) Fun(v: vector.T(A)): Array(A)' is not a subtype of expected type 'Fun(elem:
vector.T(Int)): ?B'". Type arguments are inferred only at a call (type-system.md, Implicit Type Arguments), and a
bare `vector.toArray` is not one; nor is `vector.toArray()`, since its type and value parameters are applied together.
The program must write `vector.toArray(:Int)`.

**Possible fix.** Where a type of only type quantifiers is checked against a function type, insert the type
application with metavariables and solve them against the expected type (here `A = Int` and `?B = Array(Int)`). It
accepts only programs rejected today, and a bare name still denotes the polymorphic value wherever a polymorphic
type is expected, as Cardelli's `nil` does. The lowering of a partial type application exists; both checkers would
change.

**Held.** Cardelli says type applications can "often" be omitted "when the context is sufficiently informative"
(*The Quest Language and System* §4), with call-site examples only, and his section on inferring type parameters is
the unwritten "(Expand.)". Instantiating a value that is not applied goes beyond what he wrote, so it waits for a
decision to extend the language's inference.
