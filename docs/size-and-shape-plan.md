# Plan: dividing the long definitions of questlang-review.md §6

[questlang-review.md](questlang-review.md) §6 lists the longest definitions in
the self-hosted compiler. This plan divides each one where its parts are
separable, and leaves alone one whose length is a flat table. Every step only
moves code: the compiler's output must not change, so the fixed point and every
golden, the WebAssembly text goldens included, hold unchanged.

## 1. Rules for every step

- **Order is kept.** Every call that allocates or numbers things keeps its
  place: `ssa.newValue`, `newBlock`, `newSlot` and `addParam`, hash inserts,
  `add(lines ...)`, the WebAssembly runtime's `add` and `funcType`, and
  `scratch` locals.
- **State.** Shared state goes in a module-level `Let` tuple with `var` fields
  where it is assigned, as `kinds.MemoState` does, and otherwise in the
  arguments. A phase that owns a `var` declares it itself.
- **Same module.** The new functions go in the module that has the old one, and
  aren't exported.
- **Braces.** Quest operators group to the right, so moved expressions keep
  their braces.
- **No new pass names.** A phase shows up in a profiler as its own frame;
  `passNames` stays per pass.

## 2. Steps

| # | Definition | Lines | Division |
|--:|---|--:|---|
| 1 | `ssa/passes/valueNumbers.numberFunction` | 275 | `collapseParams`, a `Keys` tuple with `address` and `key`, `numberBlocks` (shedding `tryHandlers` and `wordsLoaded`), `removeDead`; `find` becomes `findIn` |
| 2 | `ssa/passes/promote.promoteFunction` | 249 | `storeBlocks`, `parameterBlocks`, `addParameters`, `rename` over a `Renaming` tuple, `renumberSlots` |
| 3 | `ssa/passes/nanChecks.checkFunction` | 247 | a `Graph` tuple with `checkOf` and `next`, `useCensus`, and for the region loop `regionFrom`, `regionStart`, `madeInRegion`, `droppable`, `coverChecks`, `buildReplay`, `retarget`; the unread `var checkIndex` goes |
| 4 | `ssa/build/adapters.funTypeAdapters` and `codegen/c/declarations.emitFunTypeAdapters` | 278, 256 | the same four parts in each, as mirror images: thunk, entry, adapt, invoke. A `Thunk` tuple and module-level `reference` and `writeBack` in one, a `ThunkLines` tuple with `addThunkParam` and `addThunkReturn` in the other; the unused parameter `e` goes |
| 5 | `wasm/runtime.runtimeModule` | 904 | module-level `cat`, `pieceString`, `readOnlyCheck`, `funcType`, `add`, the type and field indices; `addExceptionGlobals`, `addImports`, `addOutput`, `addRaising`, `addFormatting`, `addStrings`, `addExceptionAccess`, `addConcatN`, `addMemory`, `addWasi`, `addHelpers`, `addShow`, `addExportsAndGlobals`, called in today's order. The encoded module is byte-identical |
| 6 | `wasm/codegen.externalCall`, `intrinsic` | 261, 364 | `externalCall`'s long cases become `writerPut`, `exitCall`, `wordShift`, `wordMulHigh`, `realRound`, `wordToReal`. `intrinsic` stays a flat case mirroring `wasm/externals`' table, gaining only module-level `okValue` (also used by `externalCall`), `indexArg` and `orEmpty` |
| 7 | `driver/options.options` | 340 | a `Parsed` tuple of the options' vars, `newParsed`, `parseArgs` (the argument loop as one block: the first match wins), `resolve` (defaults and validation), `finish` (the result) |
| 8 | `build/engine.unflushedBuildModules` | 434 | a `Build` tuple from `newBuild`, `expectedOf`, `recordExpectedInterface`, `verifyModuleInterface`, `enqueueImports`, `popModule` (with `prebuiltArtifacts`, `artifactsBeside`), `popOrFail`, `predictedImports` (with `sourceImports`), `popWave`, `followQueue` (with `manifestAfter`), `verifyAllInterfaces`, `existingManifest`. Log order and re-raising are kept |
| 9 | `types/canonical.newGraph` | 290 | its documented phases: `walkNodes` to a `Nodes` tuple, `refine` (with `signature`), `quotient` (with `classRef`), `components` (with `completeComponent`) |
| 10 | `types/subtyping.structural` | 256 | per constructor, as `tuples` already is: `records`, `variants`, `options`, `funs`, `autos`, `operators`, `apps`, as `and` clauses of `prove` taking `env trail fuel forbid`; the same fuel, the inner `forbid`, and the order of goals kept. An early-exit `allOf` helper only if it costs nothing measurable |
| 11 | `interpreter/treewalk.evalIn` | 287 | the dispatch stays, with its tail-position cases. The cold cases move to `and` clauses: `evalOption`, `evalRaise`, `evalVariantAssert`, `evalTypeApp`. Their internal errors stop evaluating the operand a second time |

## 3. Checking

- **Per step:** build the driver with the release compiler, and run the step's
  own tests with it: the SSA goldens (`ssa_*`) for 1–3; `self-hosted/backends`
  and the adapter programs for 4; `self-hosted/wasm_programs`, `wasm_*` and
  `tests/python/test_wasm*.py` for 5–6; `tests/python/test_quest_driver.py` for
  7; the build tests (`self-hosted/parallel_build`, `build_errors`) for 8;
  the typecheck error suite for 9–10; and `interpret` for 11.
- **At the end:** the arm64 fixed point and the compiler's build time before
  and after (steps 1–3 and 10 are its own hot code), then `tools/check`.

## 4. Afterwards

Update the review's §6 table with the lengths left, and delete this plan.
