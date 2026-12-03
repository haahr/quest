# Quest Tree-Walking Interpreter & REPL

This document details the architecture, runtime value representation, evaluation engine, and semantic decisions
implemented for the bootstrap tree-walking interpreter in `bootstrap/python/quest/values/model.py` (the values,
which compilation shares, for the dynamic format and `.qi` files) and `bootstrap/python/quest/interpreter/treewalk.py`.
The `quest/interpreter/` package also holds what the two interpreters share, primitive operations and the standard
library's runtime errors (`primitives.py`) and printing values by their types (`formatting.py`), the standard
library's Python implementations (`builtins.py`), and the IR interpreter (`ir_interp.py`); compilation does not depend
on it (`tests/python/test_dependencies.py`).

---

## 1. Subsystem Overview

The tree-walking interpreter executes typed Quest abstract syntax trees (`TypedProgram`) directly without bytecode
compilation or machine code generation. It serves three primary purposes:

1. **Bootstrap Ground Truth:** Provides immediate operational semantics validating the typechecker and grammar.
2. **Interactive Development:** Powers the bootstrap's REPL and `quest -e "..."`, and the self-hosted driver's with
   `--no-jit` (the self-hosted driver compiles them with the JIT by default, [jit.md](jit.md)).
3. **Reference Verification:** Acts as an executable specification that compiled code is checked against (the shared
   run goldens, [testing.md](testing.md)).

The interpreter consumes the typed AST produced by `typecheck` and produces runtime Quest values (`QValue`).

The self-hosted compiler has the same interpreter, in Quest (`questlang/values/`, `questlang/interpreter/`): a value
is a case of `model.Value`, a frame is `model.Frame`, and the standard library's externals call the native library
rather than reimplementing it. Its output, errors, and dynamic documents are the bootstrap's; where its insides differ
is in [compiler-organization.md](compiler-organization.md) §6.

- **Values.** A scalar holds its Quest value; a string, reader, writer, string builder, or process holds the native
  object, so `is` on interpreted values is `is` on what they hold. Records, tuples, arrays, closures, auto values,
  exception values, and type values are tuples whose identity is the interpreted value's. A reference is a mutable
  cell, a tuple with a `var` field, or, as the bootstrap's `QArrayElementRef` and `QTupleElementRef` are, a reference
  to an array's element or a tuple's component (`model.RefForm`).
- **Builtins.** `interpreter/builtins` maps each external symbol `lib/` binds to an implementation: a function of the
  argument values, or a value (such as `quest_writer_output` and `QUEST_INT_MAX`). A function unwraps its arguments,
  calls the native library function the symbol names (`quest_string_get_char` is `stringOp.getChar`), and wraps the
  result, so its semantics are compiled code's. A library function raises its module's native exception
  (`stringOp.error`); the implementation catches it and raises the interpreted one, which the interpreted library binds
  to `error` through the same table, so the program's `try` catches it. Only what acts on interpreted values
  themselves is the interpreter's own: `dynamic.copy`, the identity hash of what `is`
  compares, `system.args`, and two of the library's modules whole, `dynamic/valueWriter` and `dynamic/valueReader`,
  which are `dynamic.extern` and `dynamic.intern`. Compiled code's are made of `os/descriptor`, which reads the
  runtime's type descriptors, and an interpreted value has none, so an import of either is given a record of
  builtins over the interpreter's own writer and reader of the format (`builtinModule` in the self-hosted
  interpreters' `builtins`, `builtin_module` in the bootstrap's), and the library's module is never loaded. The identity hash takes its type argument, as compiled code's takes a descriptor
  (`callExternal` in the self-hosted interpreters, `call_external` in the bootstrap's), so that it hashes options and
  variants under the rule `is` uses at that type.

```
                              ┌─────────────────────────┐
                              │    TypedProgram AST     │
                              └────────────┬────────────┘
                                           │
                                           ▼
┌─────────────────────────────────────────────────────────────────────────────────────┐
│                            bootstrap/python/quest/                                  │
│                                                                                     │
│   ┌───────────────────────────────┐           ┌─────────────────────────────────┐   │
│   │   RuntimeEnvironment          │           │   Operational Evaluator         │   │
│   │   (treewalk.py)               │           │   (treewalk.py)                 │   │
│   │                               │           │                                 │   │
│   │   • Scoped lexical frames     │           │   • eval_expr(expr, env)        │   │
│   │   • push_scope() / pop_scope()│ ◄───────► │   • eval_binding(binding, env)  │   │
│   │   • define() / lookup()       │           │   • eval_program(program, env)  │   │
│   │   • assign() / QRef mutation  │           │   • _LoopExit / QuestException  │   │
│   └───────────────────────────────┘           └────────────────┬────────────────┘   │
│                                                                │                    │
│                                                                ▼                    │
│   ┌─────────────────────────────────────────────────────────────────────────────┐   │
│   │   Runtime Values & Memory Model (quest/values/model.py)                     │   │
│   │                                                                             │   │
│   │   • QOk, QBool, QInt, QReal, QChar, QString                                 │   │
│   │   • QRecord (sorted keys), QTuple (positional/named), QArray (mutable)      │   │
│   │   • QVariant, QOption, QClosure, QBuiltinFun, QRef, QAutoVal (dynamics too) │   │
│   │   • Cardelli 'is' / 'isnot' (qvalue_is) & deep equality (qvalue_structural) │   │
│   │   • Canonical string formatting with cycle detection (qvalue_to_str)        │   │
│   └─────────────────────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────────────────────┘
                                           │
                                           ▼
                              ┌─────────────────────────┐
                              │   Output QValue / I/O   │
                              └─────────────────────────┘
```

---

## 2. Runtime Value Hierarchy (`QValue`)

All runtime Quest values derive from the abstract base class `QValue` in `quest/values/model.py`. Every `QValue`
provides a human-readable `type_name` and a `to_str(visited)` method supporting cycle detection.

### 2.1. Primitive Values

| Class | Quest Type | Underlying Python Representation | Canonical Format (`to_str`) |
| :--- | :--- | :--- | :--- |
| `QOk` | `Ok` | Singleton unit instance (`OK_VALUE`) | `"ok"` |
| `QBool` | `Bool` | Singletons `TRUE_VALUE`, `FALSE_VALUE` | `"true"`, `"false"` |
| `QInt` | `Int` | 64-bit signed integer (`int`) | `"42"`, `"-7"` |
| `QReal` | `Real` | 64-bit IEEE float (`float`) | `"2.0"`, `"3.14"` (guarantees decimal) |
| `QChar` | `Char` | 1-character string (`str`), a byte (code 0-255) | `"'a'"`, `"'\\n'"`, `"'\\''"` |
| `QString` | `String` | string of bytes (`str`, codes 0-255) | `"\"hello\\n\""` |

### 2.2. Aggregates and Data Structures

- **`QRecord(fields: dict[str, QValue])`:**
  - Represents unordered collections of labeled fields.
  - Canonical formatting sorts fields alphabetically: `record a=1 b="two" end`.
- **`QTuple(elements: tuple[QValue, ...], labels: Optional[tuple[Optional[str], ...]])`:**
  - Represents ordered sequences supporting dual access: positional indexing via `get_by_index(i)` and labeled
    member selection via `get_by_name(label)`.
  - Formats positional tuples as `tuple 1 2 "three" end` and labeled tuples as `tuple count=10 name="ten" end`.
- **`QArray(elements: list[QValue])`:**
  - Represents fixed-size, mutable linear buffers (`get(i)`, `set(i, val)`, `size()`).
  - Formats as `array of 1 2 3 end`.
- **`QVariant(tag, payload)` & `QOption(tag, payload)`:**
  - Represent tagged sum types with optional payloads.
  - The `ordinal` operator and `opt!tag` compute the zero-based declaration index of `tag` in the static `Option` type
    as written at the use site ([type-system.md §6.8](type-system.md)).
  - Formats as `variant red with 42 end` or `option none end`.

### 2.3. Closures, Functions, and Mutability

- **`QClosure(params, body, env, name=None)`:**
  - Captures the formal parameter names, typed body AST, and lexical activation `RuntimeEnvironment`.
  - Formats as `"<fun>"` (or `"<fun:name>"` if named).
- **`QBuiltinFun(name, fn, doc=None)`:**
  - Wraps host Python callables for primitive operations and standard library modules. Formats as `"<builtin:name>"`.
- **`QRef(value: QValue)`:**
  - Represents mutable cells allocated for `let var` bindings, assignable record fields (`r.a := v`), and
    variable parameters (`:var`).
  - Supports `deref() -> QValue` and `assign(new_value: QValue)`. Formats as `ref(<val>)`.
  - **`QArrayElementRef(array: QArray, index: int)`:** A specialized `QRef` subclass pointing to an element of a
    `QArray`, updating `array.elements[index]` in place upon assignment.
  - **`QTupleElementRef(tuple_val: QTuple, index: int)`:** A specialized `QRef` subclass pointing to a component of a
    `QTuple`, updating the underlying element in place upon assignment.
- **`QAutoVal(value: QValue, type_val: Any)` & `QExceptionVal(name: str, payload: Optional[QValue])`:**
  - Envelopes for auto values, dynamic ones (`dynamic.new(:T v)`, an auto value of type `Auto A::TYPE with a:A end`)
    included, and for runtime exception tagging.

---

## 3. Operational Evaluation Engine

The evaluator in `quest/interpreter/treewalk.py` evaluates typed expressions and bindings:

### 3.1. Scoped Runtime Environment (`RuntimeEnvironment`)
- Operates as a tree of lexical environment frames (`parent: Optional[RuntimeEnvironment]`).
- `push_scope()`: Creates an inner scope for block expressions, function applications, and loop variable frames.
- `pop_scope()`: Restores the enclosing scope.
- `define(name, value)`: Binds a symbol in the local frame.
- `lookup(name)`: Searches outward from innermost to outermost frame; raises `QuestRuntimeError` if missing.
- `assign(name, new_value)`: Resolves an existing variable and either mutates its `QRef` cell or updates the binding.
  A `let` that redefines an interactive slot binds this way too (`bind_let`), rather than in a frame of its own, so
  that closures made earlier see the new value ([repl.md](repl.md) §6).
- `create_root_env()`: Factory pre-populating:
  - Standard constants: `true`, `false`, and `ok`.
  - Monadic operators: `not` (boolean negation), `extent` (array size), `ordinal` (option tag index).
  - Dyadic arithmetic and comparison operators: `+`, `-`, `*`, `/`, `%`, `mod`, `<`, `<=`, `>`, `>=`,
    `++`, `--`, `**`, `//`, `^^`, `<<`, `<<=`, `>>`, `>>=`, `<>`, `/\`, `\/`; not `is` and `isnot`, which the
    evaluator applies where they occur (§3.2).
  - Not the standard library's pre-linked modules, which are resolved on demand (§4.11).

### 3.2. Evaluation Rules

- **Literals:** Directly construct corresponding primitive `QValue` objects.
- **Variables, References & Dereferencing:**
  - `TypedVar(name, symbol)`: Evaluates to the symbol's value (or `QRef` cell) in `env`.
  - `TypedDerefCell(target)`: Evaluates `target`; if a `QRef`, extracts `ref.deref()`.
  - `TypedVarCell(value)`: Allocates a new heap reference cell `QRef(eval_expr(value))`.
  - `TypedSelectRef(target, field)`: Evaluates `target` (unwrapping `QRef` if nested) and returns the field's `QRef`.
  - `TypedIndexRef(target, index)`: Evaluates `target` array and index, returning a `QArrayElementRef`.
  - `TypedTupleSelectRef(target, index, field)`: Evaluates `target` tuple, returning `QTupleElementRef` or inner `QRef`.
  - `TypedAssign(target, value)`: Evaluates `value`, mutates the target reference cell, and returns `OK_VALUE`.
- **Arithmetic & Modulo:**
  - Evaluates integer operators (`+`, `-`, `*`, `/`, `mod`, `%`) and real operators (`++`, `--`, `**`, `//`, `^^`).
- **Relational & Equality:**
  - Integer comparisons `<`, `<=`, `>`, `>=`.
  - Real comparisons `<<`, `<<=`, `>>`, `>>=`.
  - String concatenation `<>`.
  - Equality `is` via `qvalue_is()`; inequality `isnot`.
- **Monadic Operators:**
  - Evaluates `not` (inverts `QBool`), `extent` (returns `QInt` array size), and `ordinal` (returns `QInt` tag index).
- **Conditionals:**
  - `TypedIf`: Evaluates condition; conditionally evaluates `then_branch` or `else_branch`. Short-circuit logic
    (`andif`, `orif`) arrives as `TypedIf` nodes, since desugaring makes conditionals of it.
- **Loops & Control Flow:**
  - `TypedLoop`: Executes body repeatedly until `_LoopExit` is caught; returns `OK_VALUE`.
  - `TypedWhile`: Evaluates condition before each iteration; breaks on `false` or `_LoopExit`.
  - `TypedFor`: Binds the iteration variable in an isolated scope; iterates over inclusive bounds; returns `OK_VALUE`.
  - `TypedExit`: Raises `_LoopExit`.
- **Blocks:**
  - `TypedBlock`: Pushes scope, evaluates bindings sequentially, evaluates the result expression, pops scope.
- **Records & Tuples:**
  - `TypedRecord`: Evaluates fields, wrapping mutable fields (`is_var=True`) in `QRef`. Formats with sorted keys.
  - `TypedTuple`: Evaluates elements, preserving component labels from `QTupleType`. Supports `t.fieldName`.
  - `TypedSelect`: Resolves field on `QRecord` or `QTuple`; automatically dereferences `QRef` in value positions.
  - `TypedSelectRef`: Resolves field on `QRecord` returning the underlying `QRef` without dereferencing (for `@r.f`).
- **Arrays & Mutation:**
  - `TypedArray`: Evaluates elements into mutable `QArray`.
  - `TypedArrayRep`: Evaluates `init_val` exactly once and replicates it across `count` slots.
  - `TypedIndex`: Array indexing `arr[i]`. Raises `arrayOp.error` if out of bounds.
  - `TypedIndexAssign`: Array element mutation `arr[i] := v`. Raises `arrayOp.error` if out of bounds.
  - `TypedAssign`: Extends to record field mutation `r.field := v`.
- **Variants, Options, and Pattern Matching:**
  - `TypedVariant`: Injects tag with optional evaluated payload into `QVariant`.
  - `TypedOption`: Injects tag with optional evaluated payload into `QOption`. Supports runtime ordinal expressions
    (`option ordinal(n) of T ...`), determining the tag dynamically from index `n` in `T`'s written case order.
  - `TypedVariantCheck`: Evaluates `target?tag`, returning `true` on match.
  - `TypedVariantAssert`: Evaluates `target!tag`. On `QOption`, returns a `QTuple` with the case's 0-based ordinal in
    the static type of `target` as element 0 followed by the payload components (e.g. `tuple 1 let x=true end`). On
    `QVariant`, returns the payload directly.
  - `TypedCase`: Evaluates target, matches `target.tag` against branch tags, binds payload to `binder` in child
    scope, and executes branch body. Evaluates `else_branch` if no tag matches.
- **Functions & Recursion:**
  - `TypedFun`: Captures current `env` in a `QClosure`.
  - `TypedTypeApp`: Evaluates callee directly (type erasure).
  - `TypedApp`: Evaluates callee and arguments, creates a child frame binding parameters to arguments, and
    evaluates closure body. In tail position, it returns the call instead, for the call running to make (§3.3).
  - `TypedLetValue` with `is_rec=True`: Automatically binds recursive closures into their own environment frame.

### 3.3. Tail Calls

Every interpreter makes a call in tail position without adding to the calls active, so a tail-recursive loop runs
to any depth instead of stopping at `MAX_CALL_DEPTH` (1000) active calls with `stack.overflow`. The interpreters are
the tree-walkers (`treewalk.py`, `questlang/interpreter/treewalk`) and the IR interpreters (`ir_interp.py`,
`questlang/interpreter/irinterp`), so this covers `-i`, the REPL, and the Jupyter kernel too.

This is not a guarantee of the language. arm64 and WebAssembly make tail calls whenever they can
([arm64.md](arm64.md) §3.7, [wasm.md](wasm.md) §3.3), and the C backend leaves them to clang.

**Tail position in the source.** A call is in tail position when it is:
- a function's body;
- the result of a block in tail position;
- a branch of an `if` in tail position;
- a branch or the `else` of a `case` or `inspect` in tail position.

Nothing else is a tail position:
- a `try`'s body or handlers (the handler stays active while the body runs);
- a loop's body;
- an operand, an argument, or a binding's value;
- a module's initializer, or a phrase at the top level.

A type application that runs its closure (a polymorphic constant such as `list.nil()`) stays an ordinary call.

**Tail position in the IR** (`_find_tail_calls`, `irinterp.findTailCalls`). A call is a tail call when its result
variable is returned:
- directly;
- through `Convert`s of it;
- through jumps to joins that return their one parameter, which is how the lowering joins a tail-position `if`'s
  branches.

A call in a `try`'s body or handler is never one. A function is analyzed the first time it runs.

The IR can find tail calls that the source does not:
- `let r = f(x) r` is one in the IR;
- so is a call that the self-hosted compiler's inliner leaves in tail position, as in `id(f(x))` with `id` inlined.

Compiled code makes the same calls tail calls (`ssa/passes/tailCalls` works on the same shape). Only the frames a
traceback lists, and how deep a program can go, differ.

**The mechanism: a trampoline at the call boundary.** Both tree-walkers already keep a call's variables in
heap-allocated scopes, and the frames they report in a list of their own (`call_stack`, `root.callStack`). So a tail
call needs no new activation:
- The call evaluates its callee and arguments and hands them back. In Python, a `TailCall`; in the self-hosted
  compiler, the root's `pendingCall`, with `ok` returned.
- The call running loops while a call is pending (`run_call`, `runCall`). Each turn renames the frame on top of the
  call stack to the new callee's, binds its arguments in a fresh scope or IR frame, and runs its body, again in tail
  position.

Calls between the two interpreters take part in the same loop:
- An IR closure is a built-in function to the tree-walker. In Python it is a `TailCallable`, with an `activate`
  method. In the self-hosted compiler it is registered in the root's `tailCallables`, whose `run` makes one call of
  it.
- A tail call from an IR function to a library function, or back, replaces the caller's frame as any other does.

Errors raised in a turn are located in the file of the function running then, and record the frames active
([exceptions.md](exceptions.md) §3.2, §4).

**What it changes.** A traceback no longer lists the frames of functions that called in tail position. All the
interpreters drop the same ones, and `tests/python/test_tracebacks.py` checks that they agree. Compiled code lists
the frames of inlined code as their caller's, which may be a frame the interpreters replaced, so compiled tracebacks
are a subsequence of the frames there would be without tail calls ([exceptions.md](exceptions.md) §2.4).
`stack.overflow` still comes at `MAX_CALL_DEPTH` for other recursion (`tests/source/language/tail_calls_overflow.quest`,
`stack_overflow_caught.quest`). `tail_calls_deep.quest` runs each kind of tail call 5000 deep.

---

## 4. Key Architectural & Semantic Decisions

### 4.1. Batch Mode vs. Interactive / REPL Output Semantics
- **Batch Mode (Default):**
  - Completely silent by default.
  - Emits only explicit runtime I/O side effects (e.g. from `writer.putString`).
  - Top-level bindings and expressions execute silently when executing files.
  - With `--echo`, every top-level phrase's result is printed in the interactive notation below; with `-i`, the file
    runs (printing its last phrase's result), and the REPL continues in its environment and frame ([repl.md](repl.md)
    §2.2).
- **Inline Execution (`quest -e '<program>'`) and Interactive Mode:**
  - Evaluates phrases sequentially; only the final phrase produces output (consistent with batch phase semantics).
  - Uses Cardelli's canonical top-level interactive output notation:
    - **Expressions:** Formatted as `<value> : <Type>` (e.g. `42 : Int`). If the expression evaluates to `ok`
      (such as loops, assignments, or explicit `ok;`), output is completely silent.
    - **Value Declarations:** Formatted as `let <name>:<Type> = <value>` (or `let var <name>:<Type> = <value>`
      for mutable bindings). E.g. `let x:Int = 10`.
    - **Type Declarations:** Formatted as `Let <name>::<Kind> = <Type>` (e.g. `Let Color::TYPE = Option red green end`).
    - **Kind Declarations:** Formatted as `DEF <name> = <Kind>`.
- **Phase Output:**
  - `InterpretPhase` returns the final phrase `QValue`.
  - Phase dump output (`InterpretPhase.dump`) formats the final phrase via `format_interactive_result`.
- **REPL Inputs:** The REPL prints every phrase of an input, each in the notation above, and runs each input in the
  frame the previous one left, since a phrase that binds a name continues in a new frame. The bootstrap keeps that
  frame in the context's runtime environment; the self-hosted interpreter returns it with the phrases' results
  (`treewalk.evalProgramPhrasesIn`). An input that fails goes back to the frame it started in ([repl.md](repl.md) §5).

### 4.2. Cardelli Standard Library Modules for I/O
- Rather than inventing custom I/O primitives, runtime I/O strictly follows Cardelli's standard library modules:
  - `writer: Writer`: `putString`, `putChar`, `putInt`, `putReal`, `newLine`, `flush`.
  - `reader: Reader`: `getString`, `getChar`, `getInt`, `getReal`, `isEof`.
  - `conv: Conv`: String-to-number and number-to-string conversions.
  - `ascii: Ascii`: Character classification and ASCII conversions.
  - `int: IntOp`, `real: RealOp`, `string: StringOp`, `arrayOp: ArrayOp`, `word: Word`: Dedicated operations.
- Runtime I/O functions write directly to `sys.stdout` and `sys.stderr` as unbuffered operational side effects.

### 4.3. Cardelli Identity vs. Content Equality (`is` / `isnot`)
- Implements Luca Cardelli's exact specification from *Typeful Programming* (Section 3.1):
  - **Ordinary Value Equality:** Applied to scalar/primitive types `Ok`, `Bool`, `Char`, `Int`, `Real`, and `Word.T`.
  - **Object Identity ("Same Memory Location"):** Applied to all other types (`String`, `Array`, `Record`, `Tuple`,
    `Variant`, `Option`, `Closure`, `Ref`). Distinct string instances compare as `false` under `is`.
  - Content equality for strings is handled via `string.equal(s1, s2)`.
  - A deep recursive structural equality predicate (`qvalue_structural_eq`) with coinductive cycle detection is
    provided for test assertions and data comparisons.

### 4.4. Integer Division and Modulo Semantics
- **Truncation Toward Zero:** Integer division (`/`) and modulo (`%`, or the function `mod(a b)`) truncate toward
  zero as specified by Cardelli (C/Modula-3/MIPS style), differing from Python's floor division:
  - `{0 - 7} / 2` evaluates to `-3` (Python `-7 // 2` is `-4`).
  - `{0 - 7} % 2` evaluates to `-1` (Python `-7 % 2` is `1`).
  - Satisfies invariant: `(a / b) * b + (a % b) == a`.
- **Divide by Zero:** Integer division or modulo by zero raises `int.error` (`QuestException(INT_ERROR_EXC)`), and
  real division by zero (`//`) or `0.0 ^^ r` with `r < 0.0` raises `real.error` (`QuestException(REAL_ERROR_EXC)`),
  following Cardelli's convention that each library interface declares its own `error: Exception(Ok)`. Neither
  takes a payload.

### 4.5. Loop Bounds & Inclusive Iteration
- **Inclusive Range:** For loops (`for k = start upto stop do body end` and `downto`) execute over inclusive ranges
  (`start <= k <= stop` for `upto`, `start >= k >= stop` for `downto`).
- **Zero Iterations:** If bounds are inverted (`10 upto 5`), the loop body executes 0 times.
- **Isolated Loop Variable:** The loop variable `k` is scoped exclusively to the loop body and does not leak into
  the enclosing scope.

### 4.6. Canonical Formatting & Cycle Detection
- Record fields are formatted in sorted key order (`record a=1 b=2 end`) to ensure deterministic output for testing.
- Formatter tracks visited object memory addresses (`visited: set[int]`); upon detecting recursive reference cycles
  (e.g. self-referential mutable records `r.self := r`), emits `...` rather than overflowing the stack.

### 4.7. Array Operations & `arrayOp.error` Exception
- Out-of-bounds indexing (`arr[i]`), out-of-bounds assignment (`arr[i] := v`), and negative array repetition sizes
  raise `QuestException(QExceptionVal("arrayOp.error"))` following Cardelli's `ArrayOp` interface specification.

### 4.8. Array Repetition Evaluation Semantics
- In `array of(count init)`, `init` is evaluated exactly once, and its resulting value is shared across all `count`
  element positions (sharing the underlying object identity for compound or mutable values).

### 4.9. Tuple Member Selection
- Tuple members are selected by label via dot notation (`t.fieldName`) when component labels are present in the
  tuple signature (`tuple let fieldName = val end`). Unlabeled positional tuple components are accessed via pattern
  matching or function parameter binding; no synthetic numeric fields are introduced.

### 4.10. Exceptions and Exception Diagnostics
- **Exception Values & Declaration:**
  - `exception Name: Type end` creates a `QExceptionVal` tag and binds `Name` in the runtime environment.
  - `raise exc with payload end` evaluates `exc` (tag) and optional payload, raising a `QuestException`.
  - `try ... when exc with binder then ... else ... end` catches `QuestException`, matching by exception tag identity.
- **Cardelli Diagnostic Format:**
  - Uncaught exceptions produce diagnostics matching Cardelli's interactive format:
    - With payload: `Exception: <name> with <payload_str>:<payload_type>`
    - Without payload (or Ok): `Exception: <name>`
- **Dynamic Type Reflection & `dynamic.error`:**
  - Dynamic packaging via `dynamic.new(:Type val)` (or inferred `dynamic.new(val)`) creates a
    `QAutoVal(value, type_val)`.
  - Type narrowing via `dynamic.be(:Type d)` dynamically validates that `d`'s packaged type is a subtype of the target
    type, returning the unwrapped value or raising `dynamic.error` (`DYNAMIC_ERROR_EXC`) on mismatch.
  - Type inspection via `inspect dyn when Type with b then ... else ... end` checks subtyping dynamically.
  - If no `when` branch matches and no `else` branch is supplied, raises the language-level exception `dynamic.error`
    (`DYNAMIC_ERROR_EXC`).

### 4.11. Standard Library Modules & Import System
- **Module Pre-linking & Import Semantics (Cardelli §11.3):**
  - Standard library modules (`arrayOp`, `ascii`, `conv`, `int`, `list`, `reader`, `real`, `string`, `system`,
    `word`, `writer`) and their interfaces (`ArrayOp`, `Ascii`, `Conv`, `IntOp`, `List`, `Reader`, `RealOp`,
    `StringOp`, `System`, `Word`, `Writer`) are pre-linked at the top level and in the interactive REPL
    (`STANDARD_LIBRARY_MODULES` in `quest/modules/stdlib.py`, `questlang/modules/stdlib`). They can be used directly
    without an `import` statement outside of modules; every other library module (`dynamic`, say) is imported.
  - Standalone modules (`module ... end`) are isolated from top-level pre-linked module records and must explicitly
    import any required modules using `import mod: Interface`.
  - Standard library interfaces and prelinked modules are resolved on-demand from disk (`lib/`) via the
    unified module loader; their external C symbols are the interpreter's builtins (`builtins.py`:
    `EXTERNAL_FUNCTIONS` and `EXTERNAL_VALUES`).
- **List Operations (`list: List`):**
  - `lib/list.mod.quest`, written in Quest, which the interpreter runs as any other module.
  - Provides `nil`, `cons`, `null`, `head`, `tail`, `length`, `enum`, and `error`.
- **String Substring Precedence (`StringOp.precedesSub`):**
  - `string.precedesSub(s1, start1, size1, s2, start2, size2)` compares substrings lexicographically, raising
    `string.error` on invalid indices.
- **Dynamic Module (`dynamic: Dynamic`):**
  - Provides `new`, `be`, `copy`, `extern`, `intern`, and `error`.
  - Implements JSON serialization for `dynamic.extern` and `dynamic.intern`: a type table and a value, Serde-style
    external tagging for variants and options, and cyclic/shared object graphs via `@id` and `@ref`. Full
    specification in [docs/dynamic.md](dynamic.md) §2.
- **I/O Streams & Files:**
  - `writer.output` connects to `sys.stdout`; `writer.err` connects to `sys.stderr` (language extension).
  - `writer.file(name)` and `reader.file(name)` manage real file handles, raising `writer.error` / `reader.error` on
    I/O failures.
  - `reader.input` connects to `sys.stdin`; `reader.ready()` returns 0.
- **Cardelli Negative Number Conventions:**
  - `conv.int` and `conv.real` prefix negative numbers with tilde `~` (e.g. `"~42"`).
- **String Mutability:**
  - `string.setChar` and `string.setSub` mutate `QString` values in-place while preserving object identity.
- **Array Operations:**
  - `arrayOp.new`, `arrayOp.size`, `arrayOp.get`, and `arrayOp.set` operate directly on the built-in `QArray` type
    and raise `arrayOp.error` on boundary violations.

---

## See Also

- [docs/repl.md](repl.md): Interactive REPL guide, prompts, multi-line rules, terminal handling, and the two REPLs.
- [docs/pipeline.md](pipeline.md): Compiler phase pipeline and unified CLI driver options.
- [docs/type-system.md](type-system.md): Typechecker architecture, semantic types, and term typing rules.
- [docs/TypefulProgramming.md](TypefulProgramming.md): Cardelli's foundational treatise on Quest and language semantics.
