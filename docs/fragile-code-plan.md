# Fragile code: the easy items

A plan for the items of [questlang-review.md](questlang-review.md) §3 that can be made robust without changing a
runtime representation or adding much to the compiler. The other four (the C printer's calls, serialization's cycles,
the runtime's handles, and `ssa/barriers`' values of type `val`) stay as they are; §3 gives, for each, what a fix
would cost against what living with it risks. This plan is deleted when it is done.

## 1. Where each item stands (2026-12-04)

| Item | Live? | Here |
| --- | --- | --- |
| `codegen/arm64/encode`, fields it does not refuse | yes: 42 forms in `encoder_limits.py`'s `UNCHECKED` | step 1 |
| `codegen/c/printer`, `emit` and `callsFunction` | yes | §3 |
| `wasm/codegen`, `f.after` | yes | step 2 |
| Serialization of values that hold themselves | yes, in every writer | §3 |
| Echo of values that hold themselves | yes for an auto value under the JIT (stack overflow; the interpreters cut it) | step 3 |
| `runtime/quest_gc.c`, array layouts | yes; the `layouts` heap walk would likely notice, but not by name | step 4 |
| The runtime's handles | yes | §3 |
| `ssa/barriers`, values of type `val` | yes; `QUEST_GC_CHECK=barriers` under tools/check covers what the tests run | §3 |
| `ssa/build/unit`, a module's initialized flag | no: the REPL rolls back an input whose initializer raises, and imports a module file again by running its initializer again | step 5 |

## 2. Steps

1. **The arm64 encoder refuses every field out of range.** `movz`/`movk`'s immediate (0 to 65535) and shift (0, 16,
   32, 48); `add`/`sub`'s shift (0 or 12); a logical immediate of 0 or all ones; `ccmp`'s `nzcv` (0 to 15); an index
   register's shift (0 or the width's log); `brk`'s immediate (16 bits); `tbz`/`tbnz`'s bit (0 to 63). Each raises
   `unencodable`, as the fields `c3546f01` checked do. `encoder_limits.py`'s `UNCHECKED` empties, and goes. The
   printer writes a negative `movz` immediate with `asm.decimal`. *Done when* `encoder_limits.py` passes with no
   `UNCHECKED`.
2. **`wasm/codegen`'s next statement is a parameter.** `body` and `statement` take the statement after them
   explicitly, and `f.after` goes, so that each construct that runs a body says what follows it: the next statement
   where control falls through (an `if`'s arms, a switch's cases, a join's body and continuation, an inspect's), none
   where it does not (a loop's body, a try's body and handler, a let rec's do, a function's body). A new construct
   cannot compile without choosing. *Done when* the wasm goldens are unchanged.
3. **The compiled echo cuts a cycle through an auto value, as the interpreters do.** `quest_print.c` and
   `runtime/wasm/print` enter an auto value's payload in the nesting table, and the table grows rather than stopping
   at 256, in both. A REPL transcript echoes an auto value that holds itself through another. *Done when* it agrees
   in every REPL mode, wasm's included.
4. **The collector checks that an array's count is stored before the next allocation.** In the checking modes every
   allocation comes to `quest_gc_alloc_slow`, which notes an object of an array layout and its size, and at the next
   allocation compares the size its count gives (`quest_gc_object_bytes`) with it, failing with the layout's name.
   *Done when* the stress tier passes with it.
5. **The initialized flag's safety is a test.** A REPL transcript declares a module whose initializer raises and then
   uses its name, in every REPL mode; `ssa/build/unit`'s comment and §3 say why the REPL is safe (an input that raises
   is rolled back). *Done when* the transcript agrees in every mode.

Each step is checked with the suites tools/check picks and committed alone; step 1 touches the compiler only, steps
3 and 4 the runtime (an ABI bump if a header changes). The steps are independent, and the order is the order of the
review's list.
