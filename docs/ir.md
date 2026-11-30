# Quest Intermediate Representation (IR)

This document specifies the intermediate representation between the typed AST and the C backend
(`bootstrap/python/quest/ir/`). The self-hosted compiler's IR (`questlang/ir/`) follows it module for module, and
its printer writes the same textual form (§10). The IR's dumps are the self-hosted compiler's goldens, not the
bootstrap's ([testing.md](testing.md) §2.8), so the two compilers' IR may differ where the self-hosted one optimizes.
The IR is one data structure, refined by a sequence of small passes (nanopass style); each pass establishes invariants
that the IR verifier checks. The backends consume the last stage: the C printer (§8.5), and in the self-hosted
compiler the SSA's builder, from which `ssac` and the arm64 backend, the default, compile ([ssa.md](ssa.md)).

---

## 1. Purpose and Position in the Pipeline

```
source → tokens → AST → typed AST ─┬─→ interpreter
                                   └─→ lower → Core IR → (simplify) → specialize → closure-convert
                                         → (unbox) → represent → describe → (thunks) → C printer → C → clang
                                                                                    └→ SSA → ssac or arm64
```

The passes in parentheses are the self-hosted compiler's alone (§8.4.1, §8.6, §8.7). Lowering the typed AST into
the IR and running small, single-responsibility passes ensures that:

- representation decisions and the conversions between representations are made once, by one pass, and are visible
  in the IR as explicit nodes (the C printer only prints);
- specialization and closure conversion are IR-to-IR transforms whose results are ordinary IR, analyzed and printed
  like anything else (no side tables keyed by AST node identity, no clones that analyses miss);
- every binder is a symbol, so identity never depends on names;
- types stay as written, alias names and all, and the backend decides by their shapes (§4), computed from them,
  in which aliases are stripped and applications reduced;
- expression-versus-statement plumbing (destination passing, temporaries for `if` and blocks as values) disappears
  into the normal form;
- each stage can be dumped (goldens) and verified (invariants) on its own.

The interpreter stays on the typed AST. It shares nothing with the lowering, which makes it an independent oracle:
every golden test compares the two.

## 2. Design Principles

1. **One IR, refined by passes.** A single set of node types. Each pass may only use the nodes its stage allows
   (§9), and the verifier checks the stage's invariants after it.
2. **A-normal form with join points.** Every intermediate value is named by a `let`. Arguments of operations are
   atoms (variables and constants). Control flow that produces a value joins through an explicit join point
   (§6.3), equivalent to an SSA block with arguments; lexical scope plays the role of dominance.
3. **Structured control flow.** `if`, `switch`, `loop`, and `try` stay structured, so the C printer produces
   structured, readable C, and exceptions remain regions rather than edges.
4. **Single assignment for compiler values; mutable variables only where the source has them.** Source-level
   `let var` locals are mutable variables with an assignment node; everything else is bound once. A local that a
   closure captures is held in a box instead, a tuple of one `var` component, and closures may not capture `var`/`out`
   parameters ([type-system.md](type-system.md) §6.2.3); so every mutable local whose address is not taken can be
   promoted to SSA values, which the self-hosted compiler's `ssa/passes/promote` does ([ssa.md](ssa.md) §4.1).
5. **Symbols for every binder.** Variables, functions, join points, type parameters, and globals are IR symbols
   (unique ids, with a name hint for printing). Lookups are by symbol only.
6. **Types are kept as written, decided by their shapes; type arguments become values.** Quest cannot erase types
   (`Dynamic`, auto types, and `inspect` use them at run time), so type abstraction and application are explicit,
   and a later pass turns them into descriptor values (§7).
7. **Target-independent, ABI-aware.** The IR knows nothing of C syntax or AArch64 registers, but its lowered stage
   fixes representations as the Quest runtime ABI defines them ([c-representation.md](c-representation.md)), which
   compiled C and native code share with one runtime and one serialized form of dynamic values.

## 3. Program Structure

An IR **unit** corresponds to a compilation unit (a program, or a module compiled on its own):

- **Functions:** `fun f [type params] (params): result = body`. Top-level and module functions, specialized clones
  (§8.1), and, after closure conversion, every lifted local function. Each has a symbol; module members also carry
  their module's symbol and export name.
- **Globals:** top-level values and module-level `var` state, each a symbol with a type. Top-level rebindings
  (`let x = 1 ... let x = 2`) are distinct symbols, so distinct globals.
- **Module records:** a module's exported record, its layout, and its lazy initializer function
  ([c-representation.md](c-representation.md) §5.6). The initializer ends by making the record, a record literal of
  the module's members (`record m_record` after the module's members, `ir.Module.record`), which the printer stores
  in the module's global. A `var` member is a `var` field of the record, and code outside the module reads and writes
  it there (`record_field` of `module m`, not `member m.x`), since the member's own variable holds only its value when
  the initializer ended. A module file's unit is its module alone, with its
  **exports**: its interface's members at the interface's types, bound in its initializer after its members (converted
  from the members, at the abstract types' representations, by the represent pass). Its record holds them, and it
  exports a
  C function `qv_<module>_<member>` for each that is a function or a polymorphic value, the ABI other units call
  (`codegen/c/declarations.py`, `module_function_signature`).
- **Main:** the program's top-level phrases, in order, as the body of an initializer, including echo (§6.6).
- **A phrase unit** (`unit.phrase`), one input of the JIT's REPL ([jit.md](jit.md) §3.2), has an empty main: its
  phrases are the initializer of a module of its own, `qj_<n>`, whose exported record holds its top-level bindings,
  and the modules it declares are named `qj_<n>_<name>`. Earlier inputs' bindings are members of their modules,
  which it imports. Its top-level value bindings are slots ([repl.md](repl.md) §6), each held in a box, a
  one-component `var` tuple that uses load and redefinitions store to, and that the record holds.
- **Imports:** the units it depends on and the symbols it uses from them; interfaces (`.qi`) are unchanged.

Type declarations do not appear as items: the types in the IR, through their shapes, carry everything later stages need,
and the printer derives C struct declarations from the shapes it meets. After the describe pass (§8.4), the unit lists
its **static data**: the static descriptors its operations refer to, the static offset tables of its record literals,
and the tag maps of its `variant_tags` plans, which a backend emits.

## 4. Types: Shapes and Representations

### 4.1. Shapes

Every binder and every operation's result has a **shape**, the backend's view of a Quest type, computed once per
canonical type (`shape(t)`, cached by the hash-consed type):

| Shape kind | Components |
|---|---|
| `int`, `real`, `bool`, `char`, `string`, `ok`, `word` | — |
| `tuple` | ordered value components (name, shape, `var`); type components are erased from the layout |
| `record` | fields (name, shape, `var`) |
| `variant` | cases (name, payload shape), ordered by name |
| `option` | cases (name, payload component shapes), ordered by name |
| `array` | element shape |
| `fun` | parameters (shape, mode `value`/`var`/`out`), result shape |
| `all` | type parameters (symbol, bound), body shape |
| `auto` | type component bound, signature |
| `exception` | payload shape |
| `typevar` | a type variable: a type parameter in scope, or an abstract type of a module or interface (`m.T`); symbol, bound |
| `abstract` | opaque: an abstract type elaborated as such, an application of an abstract operator, a path type (`x.T`) |
| `external` | C-level opaque type |
| `operator` | a type operator (`Fun(X::K) T`), passed for a higher-kinded type parameter: opaque |
| `rec` | a reference into a recursive group: the canonical recursive graph of `types/canonical.py` |

Aliases are stripped and operator applications reduced before a shape is built; recursion is explicit through
`rec` references into the canonical graph, so that equal recursive types, however written, share one shape. In a
whole program (§8.6), the self-hosted compiler's shapes see through a module's abstract types without a bound to
their representations, substituted before the type is canonicalized, while its opaque shapes (`shapes.opaqueShape`),
which descriptors, echo, static descriptors' identity, records' names, and the representations registered for
dynamic values use, keep them opaque, so that what a program does is the same whole or not. Outside the module,
`genericLayout.abstractInstance` then gives no generic layout, and a plan between types of one shape is none. A
bounded abstract type (`T::POWER(B)`) stays opaque, since outside its module it is seen at its bound, which numbers
its cases and fields otherwise; so does every abstract type of a module compiled apart rather than merged (the prelinked
library modules, `conv`, `int`, `ascii`, `string`, `arrayOp`, `real`, and `list`), whose representations are
registered as a module compiled apart's (`abstractTypes.setRegisteringApart`), which transparent shapes leave out.
Variant and option types are equal whatever order they list their cases in, so their shapes (and canonical forms)
order cases by name: equal types have one layout and one numbering of tags. An option's ordinal counts instead in
the order of its static type as written, which lowering records on the operations that read or make one. Each
shape keeps its canonical type and its structure (the unfolding of a recursive type), from which descriptors and C
names are made. A canonical form names its binders afresh, so a polymorphic function type's shape has type parameters
(and value parameter names) of its own, not those of the type as written. The typed AST keeps its types (with alias
names) for the interpreter and for printing; IR nodes that print types (echo, error messages) carry the original
type alongside the shape.

**Types as written.** Every IR variable's type is the type as written, by design, so that dumps and echo show the
program's alias names (`let p: Point`). Passes decide by shapes; where one needs the written structure of such a
type (a component's type for a variable it makes, a function type's quantifiers and signature, whose symbols a
call's type arguments refer to, or what echo writes), it asks `repr/written.py`, the one module below lowering that
looks inside types as written.

### 4.2. Representations

From the represented stage on (§9), every binder also has a **representation**, the ABI's class for its values:

| Representation | C | Used for |
|---|---|---|
| `word` | `QVal` | a value of an unbounded type parameter, stored generically |
| `int`, `real`, `bool`, `char` | `QInt`, `QReal`, `QBool`, `QChar` | scalars |
| `ptr(layout)` | `T *` | strings, tuples, options, arrays, closures, auto values, exceptions |
| `record(view)` | `QRecordVal` (16 bytes) | a record and the offset table of its view |
| `variant(tags)` | `QVariantVal` (16 bytes) | a variant and its tag space |
| `descriptor` | `const QTypeDescriptor *` | a run-time type (§7) |
| `void` | — | `Ok` results |

Inside an aggregate, a value is held in a **slot** of one word (`slot_representation`): a record or variant as a
pointer to an immutable 16-byte box, a `Bool` or `Char` as a word of its own, anything else as its representation, so
that a slot holds exactly the value's `word` form. The location a `var` or `out` parameter points to holds a record or
variant boxed too (`location_representation`). The represent pass makes boxing at slots explicit (§8.3): a variable
may be **boxed**, holding its record or variant in its slot representation (printed `x: box(T)`): a value read from a
slot is bound boxed and then unboxed, so that storing it into another slot reuses its box, and a mutable variable
whose address is taken, or a `var` or `out` parameter, of a record or variant type is boxed (a use of it reads the
value from its box).

A **layout** describes an aggregate in memory: its shape, together with which positions hold a type parameter's
value stored generically (as a `word`, or for a bounded parameter, as the type argument's own value in the bound's
representation). Since every slot is a word, layouts over type parameters agree in memory; two layouts of the same
shape differ only where a closure's C signature does (a `word` result in a register agrees only with integers and
pointers), or where a module's abstract type is held viewed at its bound. Whether two layouts agree is decided by
`generic_layout_agrees` (§8.3), mirroring
the runtime's `quest_layout_equivalent`.

## 5. Atoms, Operations, and Bindings

The nodes are defined in `ir/nodes.py`, printed by `ir/printer.py`, and checked by `ir/verify.py`. `ir/walk.py` has
the traversals the passes share, and the IR's explicit traversal of nodes' fields (`fields_of` and `rebuild`,
`contents`, `replace_vars`, `view_map_of`), with an entry or case for each class of node, which every walker of fields
uses rather than reading the dataclasses' fields by reflection, so that the Quest port, which has no reflection,
writes each traversal once (`tests/python/test_traversals.py` checks the tables against the dataclasses).

**Variables are objects.** An IR variable (`Var`) has a name hint and its Quest type (with alias names, for printing);
its shape is the type's, derived rather than stored, so that a pass rewriting types (specialization substitutes type
arguments) cannot leave the two disagreeing. A function's result is likewise its result type. A variable is bound by
exactly one binder, and every use refers to the same object, so identity never depends on names; the printer makes names
distinct (`x`, `x.1`). Lowering maps each typed-AST symbol to its variable once.

**Atoms** are variables and constants (`Int`, `Real`, `Bool`, `Char`, `String`, `ok`). Operations take atoms only.

A **let** names the result of one operation, or copies an atom:

```
let t1: Int = prim +(x, 1)
```

The operations, by group (the stage column says where they may appear; `C` is Core, `R` represented):

| Group | Operations | Stage |
|---|---|---|
| Scalars | `prim op(a...)`: arithmetic, comparison, logic, string concatenation, identity (`is`) | C+ |
| Calls | `call f [τ...](a...)` (a function bound by `funs`, or a function value in a variable), `call m.x [τ...](a...)` (a module's member), `type_app f [τ...]` (a polymorphic value applied to types only) | C+ |
| Modules and externals | `member m.x` (a module's member as a value), `external "symbol"` (a C value, or a C function as a closure), `call external "symbol" [τ...](a...)` (the body of a function defined as `external`: a call of the C function, with its type parameters' descriptors) | C+ |
| Closures | `closure f {a...} [τ...]` (a closure of the unit's function `f`, capturing the atoms, and supplying the enclosing functions' type parameters it takes first), `env_field(env, i)` | after closure conversion |
| Tuples | `tuple(a...)` (value components; type components kept for printing; `box a` for a record or variant boxed in the tuple's allocation, after §8.3), `tuple_field(t, i)` | C+ |
| Records | `record(name = a, var name = a...)`, `record_field(r, name)` | C+ |
| Variants and options | `variant(tag, a)`, `option(tag, a...)` or `option(#n in (cases), a...)`, `is_tag(v, tag)`, `payload(v, tag)` (for an option, `payload(v, tag) #n`, its tuple starting with the case's ordinal `n`); a selection through an option's `v!tag` used as a location lowers instead to a one-case `switch` whose binder is the option's own payload, its else `payload(v, tag)`, which raises there, `ordinal(v) in (cases)` (ordinals count in `cases`, the names of the cases of the option's static type as written) | C+ |
| Arrays | `array(a...)`, `array_rep(n, a)`, `index(a, i)` | C+ |
| Auto values | `auto[τ](a)` | C+ |
| Exceptions | `exception Name` (generative), `exception_payload(e)`, `caught_exception(e)` | C+ |
| Addresses | `addr x` (a mutable variable), `addr r.name`, `addr t.#i`, `addr a[i]`, `cell(a)` (a fresh cell, for `var(e)`), `load p` | C+ |
| Cells | `is_set x`: whether a variable declared without a value (an `out` argument's cell, §8.3), null until then, has been assigned | R+ |
| Conversions | `convert(a, plan)` (§8) | R+ |

From the represented stage on, operations also carry the represent pass's decisions about how they reach their
operands' components, printed after them: `via original` or `via proxy` on a read of a tuple's component (and a store
into one, its address, an option's tag or payload, and `is`) of a value that may be a proxy (§8.3); `via stored types`
on a record field read converted by the offset table's stored types; `with runtime offsets` on a record literal whose
view's offset table is found at run time; `converting (plans)` on a `type_app`; and an inspect case's arm.

From the described stage on (§8.4), every run-time use of a type also carries a **descriptor operand**: a descriptor
variable (a `Var` of the `descriptor` type, bound by the function, thunk, or inspect it is used in), `descriptor(τ)`
(a static descriptor; `echo_descriptor(τ)` for echo's), or `instantiate(τ, d...)` (a template τ, whose holes `?0`,
`?1`, ... stand for type parameters, instantiated with their descriptors). Descriptor operands are pure expressions,
not atoms named by lets. They print in place of type arguments (`call f [descriptor(Int)](x)`, `closure g {x}
[descriptor_A]`), and after the operations and plans that use them: `of d` on `is` of QVal words, record literals (with
`with offsets(V <- L)` for a static offset table, or `with runtime offsets(d)`), stored field reads, auto values,
inspect cases, and echo; `view(d1, d2)`, `runtime(d1, d2)`, and `record_view(d)` plans; a thunk's descriptor
variables after an `adapt` plan or a `type_app` (`[qd_0: descriptor]`), whose fields print in braces; an inspect's
witness after its value (`inspect v (witness: descriptor)`), and its arms' converted components with the descriptors
they convert from and to (`component(witness, descriptor(Int))`). A function's descriptor parameters print before
its parameters.

Library functions (`dynamic.new`, `arrayOp.size`, ...) are calls of module members, not operations of their own. A
module reference (the `m` of `call m.x` and `member m.x`) is the module itself: one the unit defines (`module m`), or
one it imports (`import m = "path" : Interface`, with its canonical name), never a name to look up. The lowering
maps the symbol a module's name binds (recorded on `TypedModule` and `TypedImportItem`) to it, and a standard
library module used without an import gets an import of its own. An import carries the record type of its interface
(`ir.Import.record_type`, its members' types as written), which lowering finds in the environment, so that the
backend needs no scope to read an imported member or to declare the functions the module exports.
Operations that can raise (calls, array indexing, `payload` of the wrong tag, division) do so through the enclosing
`try` regions (§6.4); the IR does not mark them, as no stage needs edges to handlers.

**Statements** besides `let`:

- `var x: τ = a` declares a mutable variable, and `x := a` assigns it. Only source-level `let var` locals and
  `var`/`out` parameters are mutable; a use of one reads it, and how a `var` parameter is passed (by pointer) is the
  printer's business. `addr x` takes the address of one for a `var` or `out` argument (`@x`). Mutable variables of a
  unit's or module's top level are globals (in the self-hosted compiler, those that a function or another top level
  names, §8.2).
- `let rec (x: τ ...) { body }` binds recursive values: `body` computes each variable's value (a constructor or a
  function), and closures made in it may refer to all of them. A backend stores a closure's captures of them once
  `body` has run; `body` may hold another `let rec`, whose closures may capture the outer one's variables, which are
  stored once the outer `body` has run.
- `store r.name := a`, `store t.#i := a`, `store a[i] := v`, and `store *p := a` store into a `var` component, an
  array element, or the location at an address.
- `do op` evaluates an operation for its effect.
- `funs { fun f [A::K](x: τ, var y: τ): τ { body } ... }` binds functions, top-level, module, and local alike: the
  members of a `funs rec` see one another (and themselves), and those of a plain `funs` do not. An anonymous function
  is bound to a temporary. Closure conversion (§8.2) tells top-level from local functions by their free variables.
- `echo x : τ` and `result x : τ` print a top-level phrase's value (§6.6).

**Positions** (the self-hosted compiler's IR only). Each statement that makes code where it is (a `let`, a `var`, an
assignment, a store, a `do`, an `if`, a `switch`, an `inspect`, an `echo`, a `return`, a jump, a `break`, a
`continue`, a raise) has the source position of the expression or binding it was lowered from: an offset in the unit,
whose files are numbered as raise sites' are (`nodes.fileOffset`), or none (`nodes.stmtPos`, ~1). Loops, `try`s,
join points, and functions have none, as their bodies have their own. Positions are for the native code's line table
([arm64.md](arm64.md) §3.16) and the dumps (§10); they change nothing a pass does.

## 6. Control Flow

A **body** is a sequence of statements; a terminator, if any, is last. The terminators are `return a`, `jump
k(a...)`, `break l`, `continue l`, `raise a [with p]`, and `unreachable` (after a call that cannot return, such as
`exit`). Structured statements (`if`, `switch`, `inspect`, `loop`, `try`, `join`) may appear anywhere in a body: a
branch that ends without a terminator continues with the statement after the structured statement.

### 6.1. Conditionals and Switches

```
if a { body } else { body }
switch tag(v) { case cons (c: τ): { body } case nil: { body } else: { body } }
```

`switch` covers `case` on variants and options, by tag; a case may bind the payload. A conditional or `case`
*expression* jumps to a join point with its value (§6.3). A `switch tag(v) decided` (and a `payload(v, tag) decided`),
which the simplifier makes (§8.6), has a value known to be of its one case, which it takes with no test of the tag.

### 6.2. Loops

```
loop l { body }
```

`loop` repeats its body; `break l` and `continue l` leave or restart the labeled loop. Quest's `while`, `for`, and
`loop ... exit` lower to it: `for i = a upto b` becomes a mutable counter, a test, and `continue`.

### 6.3. Join Points

A join point is a local continuation, used only in tail position:

```
join k(r: Int) { rest of the block, using r } in {
  if c { jump k(1) } else { let t: Int = call f(x); jump k(t) }
}
```

Its parameters are the values flowing into it (an SSA block's arguments). Lowering uses a join point for every
construct that produces a value on more than one path: `if`, `case`, `inspect`, and `try` expressions. After the
continuation (which may itself end without a terminator), control continues with the statement after the `join`.
Join points are not values, are never captured by closures, and are jumped to only from their own body; the C
printer prints them as a labeled block with variables for their parameters, or inlines a join point used once.

### 6.4. Exceptions

```
try { body } handle (e: Exception) { body }
raise a
```

`try` is a region: a `raise` in the body, or in any function it calls, transfers to the handler. The handler's variable
holds the exception raised together with its payload: `prim is(e, E)` compares the exception, and `exception_payload(e)`
reads the payload, and `raise e` raises it again with the same payload. Branches of a Quest `try ... when ... else ...
end` become tests of the exception's identity in the handler, re-raising when none matches. `caught_exception(e)` is the
exception as a value of `raised.T`, for an `else` branch that names it ([raised.md](raised.md)): a heap copy of the
handler's state (`quest_raised_capture`). What a `try` catches, printed after `try`, is listed exceptions (`catching
(a...)`), `all`, `all traced` (an `else` that names the exception, whose raise captures its frames,
[exceptions.md](exceptions.md) §5.1), or unknown (nothing printed). The C printer prints `try` with `setjmp`/`longjmp`
(as [c-representation.md](c-representation.md) §7 describes), popping the handler on every way out of the body (falling
off its end, or a jump, break, continue, or return). C makes a non-`volatile` local modified between `setjmp` and
`longjmp` indeterminate afterwards, so the printer declares `volatile` every mutable variable that is assigned in a
`try` body and live in its handler or after the `try`. The IR makes this decidable from the region structure.

### 6.5. Inspect and Dynamic

`inspect` (auto values and dynamic values) is a structured statement, like `switch`: each case tests the value's
run-time type against a type (subtype or exact match) and binds the value's components as of that type. Conversions
of the components are explicit `convert` operations in the case (§8). For an auto value, the represent pass records
how each case gets its components from the payload stored in the witness-independent layout (an `InspectArm`, printed
after the case's binders): which are converted by descriptor, the bound a bounded type parameter's values are viewed
at, and for an exact case whether the stored payload is shared or converted when the run-time layouts agree, and
whether a layout error is raised when they do not.

### 6.6. Echo

`echo x : τ` prints a top-level phrase's value with its original Quest type (for alias names), as the driver's
`--echo` does; `result x : τ` prints the value of a program's last phrase, as the driver always does.

## 7. Type Parameters and Descriptors

In Core IR, a polymorphic function has type parameters (`fun f [A <: P] (x: A): A`) and calls supply type arguments
(`call f [Int] (x)`); shapes mention type parameters as `typevar` symbols. The **describe** pass (§8.4) makes them
values, following the uniform quantifier rule ([c-representation.md](c-representation.md) §6.4):

- each type parameter gets a descriptor variable, a parameter of representation `descriptor` preceding the value
  parameters (`ir.Function.descriptor_params`; one its closure supplies is read from its environment);
- each type argument becomes a descriptor operand: a static descriptor for a type that mentions no type parameter in
  scope, the descriptor variable for a type parameter in scope, and `instantiate(template, d...)` for a type that
  mentions type parameters in scope, whose template has a hole per parameter (§4.2), found by symbol;
- the other run-time uses of types (auto values, `inspect`, `is` of QVal words, record literals, echo, and the plans
  converted by `quest_convert`) take descriptor operands likewise.

Descriptors in scope are keyed by the type parameter's symbol, so a caller's `A` and a callee's `A` never meet by
name.

## 8. Passes

### 8.1. Specialize

`ir/specialize.py`. Clones a polymorphic function bound by a `funs` statement (top-level, local, or a member of
one of the unit's modules), substituting the type arguments of a call for its type parameters, and redirects the
call to the clone. A call is specialized when it supplies all the function's type parameters, its type arguments
are closed (they mention no type parameter of the functions enclosing the call, for which a clone would have no
descriptor; the enclosing function's own clones specialize the call in turn), and the selective trigger of
[c-representation.md](c-representation.md) §6.4.3 holds: a type argument that is or holds (in tuples, options,
arrays, or cells) a record or variant, decided on its shape; or a `var` or `out` parameter, or a tuple parameter or
result, over the function's type parameters, also decided on its shape (so a tuple type written through an alias or
a type operator's application, `Box(A)`, counts as one written out). A call is not specialized when a type parameter's
bound is or holds an option or variant and its argument is of another shape (`renumbers_cases`): lowering records, on
the operations that read or make an option or variant (an ordinal, a switch's cases, a payload), the cases of its
type as written, the bound's in the function, and the argument's numbering may differ (`Option some ... end` numbers
`some` 0, `Option none some ... end` 1); generic code reads such values through the bound, converting them, but a
clone would apply the bound's numbering to the argument's values.

In the self-hosted compiler the copying is `questlang/ir/clone`'s, which the inliner shares (giving its copies fresh
labels too, since they sit in their callers). The clone has fresh binders throughout and is bound by the same `funs`
statement as the original, so it is in scope wherever the original is and sees the same free variables (a local
function's clone captures what the original does). A clone of a module's function is also a member of the module
(`first_spec1`), which calls from outside the module name. Clones are specialized in turn, and shared by function and
type arguments (by identity, never by name), so a recursive function's clone calls itself; clones made for calls in
clones are bounded in depth (16), beyond which calls stay generic, since polymorphic recursion (a function of `A`
calling itself at `List(A)`) would otherwise specialize without end. A `type_app` whose instance is not a function (a
polymorphic value, such as `hashMap.newIdentityMap`) runs the function applied, so it is specialized as a call without
arguments would be, and becomes a `call` of the clone, which takes no parameters, so that its result is laid out
natively, as the specialized calls given it take it, rather than converted from the generic layout. A call of a module's
member from outside the module is not specialized when, at its type arguments, the member's type as the interface gives
it holds an application of one of the module's abstract types whose native layout differs from the generic one, as
outside the module values of it have ([c-representation.md](c-representation.md) §5.1): the clone would convert them at
every call. Specialization runs *before* closure conversion: a clone's local functions are part of the clone, and are
lifted with it.

### 8.2. Closure-convert

`ir/closure.py`. Lifts every function, top-level and nested alike, to the unit's functions, and replaces each `funs`
statement with lets of `closure f {captures...}`. A function's captures are its free variables (by identity) other than
globals, in the order of their first use; globals are the variables the unit's top levels (its main body and its
modules' initializers) bind outside loops, each bound at most once in a run, which lifted functions use directly. The
self-hosted compiler's globals are fewer (`walk.globalVariables`): of those variables, the ones a function
names, another top level names, or that are a module's members, exports, or record; the rest are locals of the top level
that binds them, kept in registers rather than memory, as a called-once function's loop variables are once it is inlined
there (`02_expressions_control_flow`'s `testLoop`). Since closures do not capture mutable locals (the lowering boxes
those they would), captures are values, copied into the closure; the lifted function reads them from its environment
(`fun f {env} ...`) at its start, `let x = env_field(env, i)`, and uses those variables in their place. Nested functions
are converted first, so a function's captures include what the closures it makes capture.

A function nested in a polymorphic one takes the enclosing functions' type parameters as its leading type
parameters (same symbols, so its types need no rewriting), which its closure supplies: `closure g {x} [A]` inside
`f [A]`. Recursive local functions that capture one another (or themselves) are made in a `let rec`, whose closures
refer to the variables being bound; the C printer fills in those captures once all the group's closures are
allocated, as the IR interpreter does. In the self-hosted compiler, a group outside any polymorphic function whose
functions capture nothing but one another needs no environment: each reads the others as static closures,
`let g = closure g {}`, and the group's own closures are static too. A local function the simplifier specializes
(§8.6) is such a group, capturing itself, and would otherwise allocate a closure each time its enclosing function
runs (boyer's `rewrite`).

**Known closures** (`walk.knownClosures`, the self-hosted compiler's): both backends call a closure's function
directly when the variable called holds a known closure: one a let makes, a copy of a variable that holds one, or a
read of a lifted function's environment at an index where every closure made of that function captures a variable
holding a closure of one function. The last is a local function's call of another it names (zebra's `isConsistent`
calling `same`), which closure conversion makes a capture; the analysis runs to a fixed point, so a chain of captures
is known too. The closure called is passed as its environment, as for any known closure.
`language/captured_known_calls` shows each case.

`type_app` stays an operation, on closures from this stage on: instantiating a polymorphic closure binds its next
type parameters, which the C printer emits as a runtime instantiation call using descriptor values (§7), converting
arguments and result by the plans the represent pass records on it (§8.3).

### 8.3. Represent

`ir/represent.py`. A binder's representation is its shape's (`repr/layout.py`, shared by every backend, which
computes layouts from shapes and caches them per shape), so the pass inserts `convert` wherever a value's
representation or layout differs from the one its use requires. Its decisions are made on shapes. The variables it
makes have types as written, with their alias names, which the IR prints (§5): the types of components of a type as
written (`written_structure`), and the signatures of function types as written, whose type parameters' symbols are
those the call's type arguments and the callee's parts refer to (§4.1). This is the
single conversion operation:

```
let y: Box(Bool) = convert(x, plan)
```

The uses that require representations: a let's copy, an assignment, a return, a jump's argument, and a store take
the type of what they bind, assign, return, pass to, or store into; a call's argument its callee's parameter type,
and its result comes in its callee's result type; a component of a tuple, record, variant, option, or array being
made its component's type, and one read comes in the type its aggregate gives it. A member of one of the unit's
modules is called (or read) from outside at its interface's types and converts to the module's own at the boundary.
A polymorphic call's argument converts first to its parameter's type at the type arguments, then to the
parameter's generic representation (a bounded type parameter's values are held at their own view, so nothing
converts for them), in the context of the call's instantiation (and its
result back the same way); a `var` or `out` argument whose location is laid out differently from its parameter is
passed as a temporary of the parameter's representation (a shadow cell), copied in for `var` and out to the location
after the call. A callee need not assign an `out` parameter, and the location then keeps its value: an `out`
argument at a generic parameter's instantiation (an `Int` at `A`) is copied in as a `var` argument is, and any other's
cell is declared without a value, null in every backend until assigned, and written back only when `is_set` says
the callee assigned it (`language/out_generic_unassigned`, `language/out_converted_unassigned`); a location holding a record or variant boxed agrees with a generic parameter's `word` and is passed
by `cast`. An auto value's payload is stored in the auto type's witness-independent layout, its type
component's values at their own type (inspect reads them by the stored descriptor). Plans (`plan`):

| Plan | Meaning |
|---|---|
| none | used as it is |
| `box`, `unbox` | between a native scalar, pointer, record, or variant and its QVal word |
| `record_view` | a record viewed at a supertype, with its offset table (from the runtime map) |
| `variant_tags` | a variant's tag remapped by the static table of a subtype pair, when the cases' order differs |
| `view` | converted by the runtime between two views' descriptors: a tuple or option upcast to a supertype at which components change view, as a proxy of the original ([c-representation.md](c-representation.md) §5.8); a bounded type parameter's value (at its own view) used at another type; a variant or option from a module's abstract type's view at its bound to another type's |
| `cast` | a pointer to an aggregate whose layouts agree in memory, viewed through the other struct: a tuple or option whose slots agree word for word, however their types differ (c-representation.md §5.1), functions agreeing where their closures are called alike (every part passed as a word, records and variants as pairs); records so alike, and arrays of such elements, need no plan at all |
| `unproxy` | a cast to a tuple or option type that cannot be a proxy from one that may be: the original serves, as no component changes view |
| `slot_box`, `slot_unbox` | a record or variant put in a new box to be stored into a slot, and read from its box (a boxed variable) |
| `copy` | a new tuple, each component converted by its own plan and read as the plan's access says (an auto value's payload, stored in its witness-independent layout) |
| `runtime` | `quest_convert` between the native layout's descriptor and the generic layout's (a template instantiated with the type arguments): layouts that disagree at a polymorphic call (closures among the components whose C signatures differ) |
| `adapt` | a closure wrapped in a thunk of the target's signature converting its arguments (from the target's parameter types to the closure's) and its result; none where every part is only boxed or unboxed between a pointer and a `QVal` and the backend holds both in one register or reference (`choice.referencesAlike`: arm64 and wasm, not C, whose types differ), or, on arm64, between any word-sized scalar (a `Bool`, a `Char`, a `Real`'s bits) and a `QVal` (`choice.wordsAlike`), which in the self-hosted compiler calls the closure's code directly at its own types |
| rejected | a conversion that would copy mutable data laid out differently: a compile-time error of the program's (`RejectedConversion`), which the pass reports at the statement whose conversion it is, in that statement's file (every compiled target, the JIT included) |

Function types are compared with the target's type parameters renamed to the source's, and recursive ones
coinductively. A value of a type parameter bounded by a record, variant, option, or tuple type is held at its own
view, its type argument's, so it converts (`view`) only where it is used at another type; a module's abstract type's
is held viewed at its bound, and converts to that view whatever the layouts.

A type application records its plans (`TypeApp.plans`): for a polymorphic value of no parameters, its value's plan
from the generic result at the type arguments; for a function, those of the thunk the instance is, converting each
argument from the instance's parameter type to the function's generic one and the result back. An inspect case
records its arm (§6.5), and binders converted from the arm's type are bound by lets at the case's
start. A function whose value parameter is annotated with a supertype of its variable's parameter type takes the
variable's (lowering binds the annotation's at entry, and the copy converts).

**Slots and proxies.** The pass's last step (`ir/slots.py`) decides how values are stored into and read from slots,
and read through proxies:

- an operation that reads a record or variant from a slot (a tuple's component, a record's field, an array's element,
  a location, a module's member, a variant's or exception's payload, a QVal word unboxed, and a record literal, made
  in its box) binds a boxed variable, as does a variant case's binder of its payload, and a `slot_unbox` conversion
  the value; storing the value into another slot, or boxing it into a QVal word (a `box` plan from the boxed
  variable), reuses its box;
- an operation that stores a record or variant into a slot (a tuple, record, option, variant, or array being made, a
  store, a cell, an assignment of a boxed mutable variable, a raised exception's payload, and an echoed value, which
  the runtime takes as a QVal word) takes a box: the one remembered, or a new one (`slot_box`); a tuple or record
  being made boxes the others in its own allocation instead (`embedded`, printed `box a`). A payload or echoed value
  is a slot of one word, so the C printer only reinterprets the slot's word as a QVal (and back), and boxes nothing;
- a read of a component of a tuple or option whose type may be proxied (`may_be_proxied`), a write of a tuple's var
  component and its address, an option's tag, and `is` record their access: direct (the value is not a proxy: its
  type cannot be one, or, for a tuple's component read or a copy's, the function made it), from the original (it may
  be a proxy, but the component cannot change view), or through a proxy (checked, and converted);
- a record field read records whether it goes through the offset table's stored types (`RecordField.stored`), and a
  record literal whether its view's offset table is found at run time (`MakeRecord.runtime_offsets`).

Static decisions (whether layouts agree, whether a copy would lose updates) are made by `generic_layout_agrees` and
`generic_layout_copies_mutable_data` in `repr/generic_layout.py`, which a differential test
(`tests/python/test_layout_differential.py`) checks against the runtime's `quest_layout_equivalent`. After this pass,
every operation's atoms have exactly the representations the operation requires.

**Identity.** `is` is object identity for tuples, records, and arrays, so a conversion must not copy them. Every slot
being a word, a polymorphic call converts aggregates over unbounded type parameters by `cast`; an upcast that changes
a component's view, and a `runtime` conversion at a polymorphic call over a bounded type parameter, make a proxy of
the original rather than a copy, which `is` sees through ([c-representation.md](c-representation.md) §5.8). The
runtime still copies a tuple or option where the target type cannot be proxied (only a closure among its components,
whose C signature changes with a generic layout). The conversion matrix (`tests/conversions/generate.py`) tests the
rule, so that it is checked rather than incidental; `language/view_proxies` tests upcasts.

### 8.4. Describe

`ir/describe.py`, after represent, producing the described stage. It gives every run-time use of a type its
descriptor operand (§5, §7), keyed by symbol:

- a type parameter in scope is its descriptor variable (`ir.DescriptorParam`): a function's, bound by the function
  for each of its type parameters (its own passed before its parameters, those its closure supplies read from its
  environment); a thunk's (an `adapt` plan's, or a function `type_app`'s, `thunk_params`), bound for the type
  parameters of the type it is adapted to, which its plans name by the symbols the represent pass recorded
  (`thunk_symbols`: the target's, and the source's that `shared_signatures` renamed them to); and, in an inspect's
  arms, the inspected auto value's type component (`ir.Inspect.witness`), under the auto type's own symbol;
- a type mentioning no type parameter in scope is its static descriptor; one mentioning some is its template, a hole
  for each, instantiated with their descriptors;
- the generic layout of a polymorphic callee's type (a `runtime` plan's) is its template with a hole for each of the
  callee's type parameters too, instantiated with the type arguments' descriptors.

The uses: type arguments of calls, closures, type applications, and external calls; auto values' witnesses; inspect
cases' types and arms' converted components (and an exact arm's plan); `is` of QVal words; a record literal's own
type, and with runtime offsets its view; a field read through stored types; echo (an echo-only static descriptor for
a closed type, which writes its type components with their alias names); and the `record_view`, `view`, and `runtime`
plans, nested ones included (a copy's view fields, an adapter's fields). A thunk is a C function of its own, passed
only its own type parameters' descriptors: a type there that mentions a type parameter of the enclosing function is
rejected (`UnsupportedDescriptor`; no program does).

In the self-hosted compiler, describe also decides how each `is` and `isnot` compares (`nodes.Identity`), so that each
backend only switches on the decision: QVal words, variants, and options compared by case or component (an identity
rule) by their descriptor; records by their payloads; anything else, and a handler's exception variable, by their
words (the originals' when the access is `original`). The dump writes all but the last after the operands, `prim
is(a, b) by variant of descriptor(T)`. wasm compares exceptions (which its handlers hold in their
state) and options in its own way first, as its representation of them needs.

In the self-hosted compiler, a lifted function whose body never uses the descriptors of the enclosing functions' type
parameters (§8.2) loses them once the functions are described (`unusedEnclosing`): those type parameters and
descriptor variables are dropped, its closures pass no type arguments for them, and a closure left capturing nothing
is static, `closure f {}`, rather than allocated each time its enclosing function runs. Dropping one closure's
descriptors can leave another's unused (an enclosing function that only passed them on), so the pass runs to a fixed
point.

A function whose body reads values of a type parameter bounded by a record, variant, option, or tuple type through the
bound (a field, a component, a tag, a payload) gets a view map for it (`ir.ViewMapParam` in `Function.view_maps`,
printed as `view_map` lines at the function's start: the type argument's view map at the bound, from the parameter's
descriptor and the bound's), and each such operation the view map it reads through (`view_map`, printed `through ...`),
since generic code holds those values at their own view ([c-representation.md](c-representation.md) §5.1).

The pass lists the unit's static data (`ir.StaticData`): the static descriptors its operations refer to (templates among
them), the static offset tables of record literals (`ir.OffsetTable`: the view and the layout, registered with the
runtime for dynamic values when both are closed; a module's record is a record literal, §3), and the tag maps of
`variant_tags` plans (`ir.TagMap`), and the types whose aggregates C declares (`types`: those of the unit's variables,
operations, and plans, of its record literals' own layouts and its inspect arms' payloads, of its imports' interfaces,
and of its offset tables, `unit_types`); and each module's abstract types' registrations for dynamic values
([dynamic.md](dynamic.md) §2.3). An echo of a package with a prefix, whose line is known statically from its type as
written, becomes an echo of its text.

Descriptor operands are small pure expressions rather than values named by lets, by design, so where they are
evaluated is a backend's choice: the C printer evaluates each where it is used, and a native backend could share them.
They could not all be let-bound: the thunks of `adapt` plans and type applications bind their own descriptor variables
without an IR body, and an inspect arm uses the witness's before its case's body begins. (Binding the others would
share little: an instantiation repeated in a function costs a lookup in the runtime's cache, and few programs repeat
one.)

#### 8.4.1. Thunks (the Self-Hosted Compiler)

In the self-hosted compiler, the described stage ends with `questlang/ir/thunks`, which makes the thunks (that the
bootstrap's C printer makes as it prints) functions of the unit, so that every backend (the C printer, and the SSA's
backends, [arm64.md](arm64.md) §7.5) compiles them as it compiles any function. The bootstrap has no such pass: its C
printer makes its thunks itself.

- **An `adapt` plan's adapter** is a function of the plan's target type (`qa_adapt`) whose environment is the closure
  it adapts, of the plan's source type: its `env` variable has that closure's type, unlike a lifted function's,
  whose environment is a struct of captures read by `env_field`. It takes the target's type parameters (the plan's
  thunk parameters, which become the function's descriptor parameters), passes them on to the closure, converting
  each argument by the plan's fields and the result by the last (a call returning `Ok` returns `ok`, which is `Ok`'s
  value where the result is a type parameter's). A `var` or `out` parameter whose types differ in layout is passed
  on as a temporary of the closure's parameter type, as `refArgument` passes one at a call: it starts from the
  location's value converted by the parameter's field (an `out` parameter's whose word is a pointer starts null), and
  is converted by the plan's `writebacks` and stored into the location after the call (an unassigned one's only if
  the closure assigned it); the slots pass then decides the adapter's slots, as it did the unit's. A function
  `type_app`'s thunk does the same with its `plans` and `writebacks`. The plan names its adapter (`Plan.thunk`, printed
  `adapt by qa_adapt`) and keeps neither thunk parameters nor fields, which are the adapter's; a conversion by it is a new
  closure of the adapter whose environment is the converted closure. A conversion of a known function (a variable
  bound to a closure without captures or type arguments, or a copy of one) is instead the static closure of an
  adapter of its own, without an environment, which calls the function directly: so a module's exported function
  (§8.5) whose interface's type differs from its own calls the adapter directly, and the adapter the function. So is
  a conversion of an imported module's member of function type (a variable bound by `member` of an import), whose
  adapter calls the member as any call of an imported member does (through `qv_<module>_<member>`): a member never
  changes once its module is initialized, which is before its importer's code runs. `hashMap.new(intEqual
  hash.int)` and `sort.sort(a sort.intCompare)` allocate nothing for their functions (`language/imported_adapters`).
- **A closure made only to be converted** (a variable bound to a closure with captures, used once, by the conversion,
  of a function made into no other closure and without type parameters, descriptors, or view maps of its own) is
  made at the converted type instead: a closure of `qa_lambda`, a copy of its function (`ir/clone`) whose parameters
  and result are the plan's target's, converting its parameters by the plan's fields and each return by the last.
  It has the function's captures in the function's order, and reads them as the function does; the closure's `let`
  and the function, unused, are dropped. A lambda passed to a library's generic function (`vector.map(v fun(x: Int):
  Real ...)`, `hashMap.forEach(m fun(k v) ...)`) is then one allocation, where the closure and its adapter were two
  (`language/converted_lambdas`). Within one unit, the specializer's clones of generic functions already take such
  closures at their own types.
- **A conversion of an immutable global** (one the main body or a module's initialization binds outside loops, by a
  let or as a join's parameter, and that functions read, `walk.globalVariables`) by a plan whose descriptors are
  static or its own adapter's is made once, where the global is bound, into a global of its own: after the let, or
  at the start of the join's continuation. Every conversion of it by that plan, anywhere in the unit, reads the
  converted global. model-elimination's `matchConv = literalsConv(...)`, converted at each of millions of calls, is
  converted once (`language/global_conversions`).
- **A type application whose instance is a function** is a closure of its thunk (`qa_type_app`), capturing the function
  applied and taking the type arguments, as closure conversion's lifted functions take their enclosing functions' type
  parameters: the thunk's type parameters are the applied function's first ones, supplied by the closure, then the
  instance's own (the application's thunk parameters). It calls the function with all of them, converting by the
  application's plans. A module's member applied to types is first bound by a let, the module's own or an imported
  one's: the variable the member is bound to is the module's, in scope in its initialization alone.
- **An external C function used as a value** is the static closure of a function calling it (`qx_<symbol>`), without
  its type parameters' descriptors; a call of a variable bound to one, without type arguments, is an external call.

Thunks alike are one function: adapters by the types they convert between and their plan's layout, type
applications' thunks by the applied type, the instance's, and the type arguments, and externals' by symbol and type,
as the bootstrap's C printer shares its thunks. The pass gives adapters to the plans of conversions, type
applications without thunks, inspect arms, and the copies among them, and to those in the thunks it makes, which may
need adapters of their own.

### 8.5. Print C

Prints the last stage as C (`codegen/c/printer.py`): struct declarations and descriptors for the layouts it meets, a
function per IR function, structured statements for structured control, labeled blocks for join points (or inlined
bodies), and `volatile` mutable variables where §6.4 requires. C names derive from symbols and their name hints
(`g_<name>`, `l_<name>`, `qf_<name>`, with a suffix when two symbols share a hint in one scope; see
[name-mangling.md](name-mangling.md)), keeping the generated C readable for debugging. The printer makes no
representation decisions: it prints the plans, boxed variables, accesses, inspect arms, and type applications' plans
the represent pass recorded, and calls `quest_convert` only to print a conversion recorded as one (`view` and
`runtime` plans, a field read through stored types, an inspect arm's converted components). It prints the
descriptors it is given and makes none (§8.4): it names descriptor variables (a function's parameters, a thunk's
`qd_<k>`, an inspect's `->type_desc`), declares the static descriptors (with those of their parts) and the offset
tables and tag maps of the unit's static data, and calls `quest_instantiate_descriptor` for an instantiated template.
It declares the structs of the aggregates of the unit's listed types (`ir.StaticData.types`), and the C compiler
checks that every struct the C names is among them. What it still decides is how to spell the IR in C: the C
signatures of thunks (in the bootstrap; the self-hosted compiler's are functions, §8.4.1) and of a module file's
exported functions, the `static_assert`s of the tuple casts it prints,
and the reinterpretation of a slot's word as a QVal (and back) for a variant's or exception's payload and an echoed
value, which the slots pass gives it in their slot forms.

### 8.6. Simplify, Inline, and Contify (the Self-Hosted Compiler)

The self-hosted compiler optimizes the Core IR before specialization, into the Simplified stage (§9). The bootstrap
does not: it goes from Core to Specialized, and the behavior goldens stay shared while each compiler's IR goldens are
its own ([testing.md](testing.md) §2.8). Its settings, and open work on it, are in [inlining.md](inlining.md).

**Why the Core IR.** Before specialize and closure conversion, functions are `funs` with free variables and types are
explicit, with no representations or conversions yet. Inlining there removes what later passes would build: a
higher-order call (imp-for's `forLoop(1 n fun(i) ...)`) whose argument becomes a known local function, inlined or
contified in turn, rather than an allocated closure called indirectly; a polymorphic function inlined at closed type
arguments, so that represent never sees the call and makes no conversions between native and generic layouts; `var`
and `out` arguments whose addresses are no longer taken, which the SSA's promotion gains from. After closure
conversion it is too late for closures, and after represent every conversion must be preserved. The SSA expands only
the runtime's helpers inline ([ssa.md](ssa.md) §4); clang inlines within a C unit.

**Principles:**

- **Always on.** No option enables or disables it (`QUEST_SKIP_PASSES` leaves out only the SSA's passes,
  [ssa.md](ssa.md) §4.1); `QUEST_INLINE` overrides its bounds for measuring ([inlining.md](inlining.md) §1).
- **Across modules in whole programs** (`--whole-program`, [build-process.md](build-process.md) §1.2), whose
  modules are one unit (`driver/whole`), **and from a few inlined modules.** Separate compilation gets no unfoldings:
  `.qi` files and manifests carry no bodies, so an importer depends on interfaces alone and builds keep their
  parallelism. The exception is the inlined modules (`modules/inlined`: `util/maybe`, `util/iter`, and
  `collections/vector`, and any `--inline-module` names): an importer elaborates such a module's source and holds a
  copy of what it reaches of it, an opened module (`ir/opened`), with no exports, its symbols the unit's own. The copy
  keeps the module's functions and scalar constants; a member with identity (an exception, a string, a variable,
  anything computed) is read from the compiled module's record, and a function that reaches a private one is not
  copied, so the module's state stays single. Nor is a function whose body is larger than a bound, by
  the inliner's measure, or one that uses such a function: what a unit copies it compiles again, so the bound keeps a
  build's cost near that of one without copies. The bound is 15 for a function of data alone, and for one that takes
  or returns a function, or a value that holds one (an iterator, seen through its inlined module's representation), it is the largest the inliner takes at a call with
  type arguments (60, its threshold and its polymorphic bonus): such a function gains by its caller's functions being
  known in its body, and a larger one would not be inlined. The unit's shapes stay as they are without
  copies, every abstract type opaque: a copy's code, which names the representations, meets the unit's values
  through represent's conversions between an abstract type and its representation (§8.3), which change no value
  where the type's generic and native layouts agree, as at `vector.T(Int)` and `maybe.T(Real)`. A call goes to the
  copy, and may be inlined, only where the member's interface type, at the call's type arguments, holds no abstract
  type whose layouts disagree (`genericLayout.abstractLayoutsDifferAt`; `iter.T(Real)`, whose closures' signatures
  change with `Real`); others stay calls of the compiled module, as the specializer leaves them generic (§8.1).
  Units that copy a module and units that do not link together. The copies are pruned to what the unit reaches
  before the simplifier and again after it. The unit's manifest records the sources it copied from
  ([build-process.md](build-process.md) §4.3).
- **Deterministic:** sizes, counts, and source order, never a hash table's iteration order, so that the self-hosting
  fixed point holds.
- **Tracebacks lose inlined frames,** as they lose frames clang removes ([exceptions.md](exceptions.md) §2.4).
- **No `inline` or `noinline` annotations** unless measurements show the heuristics cannot do without them.

**The simplifier** (`questlang/ir/simplify`, dumped as `ir_simplified`, run as `run_ir_simplified`) runs in rounds,
at most six, each followed by contification:

- copy propagation, only between variables of equal types (spelled the same way or not: an alias and the type it
  names are one type), so that no later pass sees a variable's type change;
- constant propagation (not of Strings, whose identity `is` compares) and folding, with `if` and `switch` on
  constants; `Int` arithmetic wraps, so only division can raise, and a division by zero is not folded;
- dead `let`s, closures, allocations, and modules' members nothing reads included, and unused `funs`;
- a `switch` on an option or variant made in the same function, and `!` of one; a case of a known option that binds
  its payload is left, since the binder shares the option's payload, which compiled code copies from the tuple it was
  made of (a variant's payload is the value itself), but decided: its one case, taken with no test of the tag;
- the tag tests, `!`s, and `switch`es of an immutable variable in the then-branch of an `if` on its `is_tag`, where
  its case is known: `if o?made then o!made.x := v end` tests the tag once, its `!` and its location's `switch`
  decided. A `tuple_field` read of an immutable variable's component that an earlier one made, with only pure
  `let`s between, or the start of an `if`'s branch (no call, store, or other statement), is a copy of the earlier
  read, so that a `var` component read twice, `h.slot?made` and `h.slot!made`, is one value, whose tag is known too;
- projections of a tuple made in the same function, bound directly or through copies of immutable variables of
  another type (a module's abstract type for its manifest one, a prefix supertype), which copy propagation leaves:
  the component is `var` in neither the projection's type nor the made tuple's, and its argument is a constant or
  an immutable variable; the tuple itself is left to dead-code removal;
- `ordinal` of a known option, and `is` between known options of different cases or of one case made without
  components ([c-representation.md](c-representation.md) §5.3);
- a join point jumped to only at its body's end straightened, and a jump to a join point whose continuation only
  returns made a return, which makes a call before a jump to the function's end a tail call.

**Inlining** (`questlang/ir/inline`: the functions, their components, and sizes; a call's expansion; with
`questlang/ir/clone`, specialize's cloner, which gives a copy's loops and join points fresh labels). A `type_app` whose
instance is not a function (`maybe.none(:Int)`, `lists.nil(:A)`) runs its function as a call without arguments would
(§8.1), and is considered as one. A call is inlined when its callee is a function a `funs` statement binds (or a copy of
one), not recursive, and called once or small enough: its size, in IR operations and statements, less its bonuses, at
most 30. The bonuses are for what inlining at this call removes: 30 for closed type arguments (the largest, since the
caller is then left with no polymorphic call), 10 for an argument that is a known function the callee calls, 5 for a
constant. Each `var` or `out` argument must be the address of a variable in scope, which stands for the parameter. Not
inlined:

- a function with a bounded type parameter, whose code sees values at the bound (an option's ordinal counts the
  bound's cases), which a type argument substituted for the parameter would change;
- a polymorphic function that calls an external at type arguments (`hash.identityHash`, say), which takes and returns
  the parameter's values as `QVal` words, as a type argument's need not be, and nothing would box them;
- a recursive function at all, rather than only into its own component, so that none is unrolled once per round
  (but one is specialized, below);
- past the unit's growth bound: three quarters of its size, or 1000, whichever is more, each copy counting its size
  less the call's (2), which it replaces, so that copies no larger than their calls (`maybe.none`'s) do not spend it.
  The rounds' bound stands for a caller's bound and a depth bound. A whole program's unit holds only the members of
  its modules that its code can reach (`whole.dropUnreachable`, before the simplifier): from its main body and from
  what its modules' initializers do other than bind a member to a pure operation or a function, through the
  variables each uses and the members it names; the others' bindings are deleted, and a module whose record nothing
  reads as a value has none. So the bound is measured from, and spent on, code that can run; otherwise copies into
  library members imp-for never calls spend it before the simplifier reaches its main body
  ([benchmarks.md](benchmarks.md) §20.1).

A body whose one return is its end is spliced in place; any other becomes a join point's body, whose continuation is the
rest of the caller's body, its returns jumps to it. In a whole program, a call of one of the unit's modules' members
(`call m.x`) is inlined as a call of the member's function is, when the interface's type for the member is represented
as the function's own (`genericLayout.signatureRepresentation`), and the simplifier visits the modules' initializations
before the main body. The variables of its module's that the function names are out of the caller's scope: each must be
an immutable member that is not a function (whose calls would stop being known), and the copy reads it as the member
(`let error.2 = member util/maybe.error`) at the call, as `maybe.unwrap`'s copy reads the exception it raises. They are
found in the function's body as it is at the call, not as the round began: a call inlined into the function earlier in
the round (a generic helper's, `fail(:Int)`, whose body is `raise error`) may have brought some in. Outside a
whole program, where abstract types are opaque, the member must be of an exception's type, which is laid out alike
inside and outside its module.

**Specialization on a known function.** A function recursive through itself alone has *static parameters*: the
value parameters that every call it makes of itself passes unchanged, at its own type parameters, when it names itself
in no other way (`lists.app`'s `f`, `foldl`'s, but not its accumulator). A call of one whose argument for a static
parameter is a function the round knows is specialized (`inline.staticArgumentTransform`) by the inliner's rules but recursion, its
size less its bonuses at most the threshold and without the unit's growth bound: a local function of the other
parameters, whose body is the callee's copied with its type parameters substituted and the static parameters replaced
by their arguments, its calls of itself calls of the local function, is bound at the call, and called. The known
function's calls in it are then known, and inlined; and contification makes it a loop where its calls of itself are
tail calls (`app`, `exists`, `foldl`), or leaves it a local function, whose closure is made once per call (`map`). The
copy replaces a closure made at the call and a call through it on each step, so the growth bound, which the largest
functions meet first, does not apply. `language/specialized_recursion` shows each case; ratio-regions takes about
half its time ([benchmarks.md](benchmarks.md) §20.1).

**Contification** (`questlang/ir/contify`, MLton's term), after each round: a function of value parameters and no
type parameters, every use of which is a call, one outside its body and the rest tail calls of itself in its body
(not in a `try`'s region; an `Ok` call is in tail position when control falls from it to `return ok`), becomes a loop
at the outside call, which need not be in tail position. The call's result is a join point's parameter, whose
continuation is the rest of the caller's body; the function's returns jump to it, its tail calls assign mutable
variables for its parameters and continue, and each iteration binds the parameters to them, so that its own
functions capture values as before. A function that never calls itself and is not recursive through others is left
to the inliner: as a loop at a module's top level, its bindings would be the loop's rather than the module's globals,
which its functions would capture. One recursive through others, which the inliner never inlines, is contified, so
that a mutually recursive pair becomes one loop. With inlining, contification is what turns imp-for and tailfib into
loops.

`language/simplified_code`, `language/inlined_calls`, and `language/contified_loops` show what each does and what it
leaves.

### 8.7. Unboxed Results (the Self-Hosted Compiler)

`questlang/ir/unbox`, after closure conversion and before represent, marks a function as returning its result unboxed
(`Function.unboxedResult`) when every call of it is known (its closures only called, directly), every return is of a
tuple made for the return alone, and every call's result is only read from; those tuples and results become unboxed
variables (`Variable.unboxed`, printed `unboxed(T)`). The C printer holds one as its struct by value, and the SSA as
its components' values, a function returning one returning them as its results. The tuple has one or two components,
each an `Int`, `Bool`, `Char`, or `String` and none `var`, so that no conversion, box, or proxy applies and two words
of results fit every backend's convention. Tuples have identity, so this is decided from the body, not the type.
`language/unboxed_results`' `fibPair` allocates nothing.

## 9. Stages and Invariants

| Stage | After | Invariants (checked by the verifier) |
|---|---|---|
| **Core** | lowering | ANF: operation arguments are atoms; every variable is bound once and used only in its scope; functions do not use mutable variables of enclosing functions; jumps name enclosing join points with matching arity, and breaks and continues enclosing loops, within one function; returns only in functions; terminators last; ordinal operations record a permutation of their option's cases, and option payloads their ordinals (`ir/verify.py`). Types are as written (§4.1); passes decide by their shapes, in which aliases and unreduced applications cannot occur. Type parameters are checked on the typed AST (`typechecker/scoping.py`), as abstract types of modules are type variables too |
| **Simplified** | the simplifier, inliner, and contification (§8.6) | as Core; an inlined call's copy has fresh binders and labels. The self-hosted compiler's alone: the bootstrap goes from Core to Specialized |
| **Specialized** | §8.1 | as Core; every specialized call refers to an existing clone |
| **Closed** | §8.2 | no `funs` statement remains; every closure is of one of the unit's functions; those functions use only their parameters, their environment, and globals (the variables the unit's top levels bind outside loops). `type_app` remains, an operation on closures |
| **Represented** | §8.3 (after `questlang/ir/unbox`, §8.7, in the self-hosted compiler) | every value is used in the representation its use requires (a let's copy, an assignment, a return, a jump's argument, and a call's arguments and result have the C representations of what they bind, assign, return, or pass to; a boxed value's is its slot representation); conversions only through `convert`; slots (components of tuples, records, and arrays being made, stores, cells) take records and variants boxed, but for those embedded; only variables of record or variant types are boxed; an unboxed variable is a tuple of one or two Int, Bool, Char, or String components, made for a return, or the result of a call of a function returning one, only read from |
| **Described** | §8.4 | every run-time use of a type has its descriptor operands (type arguments, auto values' witnesses, inspect cases and arms, `is` of QVal words, record literals, stored field reads, echo, the plans converted by descriptor), and every function its type parameters' descriptor variables; every descriptor variable an operand uses is bound where it is used and of the `descriptor` type (a thunk's plans use only the thunk's own); no static descriptor or template mentions a type parameter whose descriptor is a variable there (nor, in a thunk, one of the enclosing function's); the static descriptors and tables operations refer to are the unit's static data. In the self-hosted compiler
(§8.4.1), every `adapt` plan has its adapter and no thunk parameters or fields, and no type application's instance is a
function. The IR interpreter also checks that each operation's descriptors describe the types they stand for |

The verifier runs after every pass when `QUEST_CHECK_IR=1`, which the test runners set (like
`QUEST_CHECK_CANONICAL`); production builds skip it.

In the self-hosted compiler, the verifier's failures and every other internal error of lowering and the passes (a
conversion, descriptor, or closure no pass can make) are one exception, `nodes.irError`, raised by `nodes.internal`.
Each caller (the driver, the build's unit compiles, the JIT) catches it alone and reports its message as the
compiler's error. A conversion `represent` rejects because it would copy mutable data is the program's error instead,
reported as a diagnostic at the statement whose conversion it is.

## 10. Textual Form

Every stage can be dumped (`--dump-after ir_core`, `ir_closed`, ... in the driver), for goldens and debugging. The
self-hosted compiler's dumps end each statement that has a position (§5) with it, `@line:col` in the unit's own file
(`@k:line:col` in its kth merged one), as in `let %3: Int = call square(n.1) @8:63`; the examples below leave them
out:

```
fun length [A :: TYPE] (l: List(A)): Int {
  switch tag(l) {
    case cons: {
      let c: Tuple head: A tail: List(A) end = payload(l, cons)
      let t: List(A) = tuple_field(c, 1)
      let n: Int = call length [A] (t)
      let r: Int = prim add(1, n)
      return r
    }
    else: { return 0 }
  }
}
```

and, described (§8.4; types print as written, representations follow from them, and the reads of a list that may be
a proxy go through it):

```
fun length [A::TYPE](descriptor_A: descriptor, l: List(A)): Int {
  join k3(r: Int) {
    return r
  } in {
    switch tag(l) via proxy {
      case cons (c: Tuple head: A tail: List(A) end) via (proxy, proxy): {
        let t: List(A) = tuple_field(c, 1) via proxy
        let n: Int = call length [descriptor_A](t)
        let r.1: Int = prim +(1, n)
        jump k3(r.1)
      }
      else: {
        jump k3(0)
      }
    }
  }
}
```

A caller at `Bool` passes its list as it is (every slot is a word) and the descriptor of `Bool`:

```
let n: Int = call length [descriptor(Bool)](flags)
```

## 11. Open Questions

- **Separate compilation of specializations.** Specializing calls of another unit's functions needs the callee's IR,
  which `.qi` files do not carry; they stay unspecialized unless units ship their Core IR.
