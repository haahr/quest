# Quest Dynamic Types & Serialization (`dynamic.extern` / `dynamic.intern`)

This document specifies the design, runtime representation, and JSON serialization format for Quest dynamic
types (`Dynamic.T`, also named `Dynamic`). The `dynamic` module is an ordinary library module,
`lib/dynamic.mod.quest`: `new` and `be` are written in Quest, `copy` is a runtime operation declared `external`, and
`extern` and `intern` are two library modules' (`lib/dynamic/valueWriter` and `valueReader`), which are Quest in
compiled code (§3.6) and the interpreters' own for a program interpreted: `bootstrap/python/quest/values/`
(`dynamic_json.py`, `dynamic_writer.py`, and `dynamic_reader.py`) and `questlang/values/`.

---

## 1. Overview & Theoretical Foundation

In Cardelli's *Typeful Programming* (§9.1 and Appendix), dynamic types provide a type-sound mechanism for handling
heterogeneous data, persistence, and run-time metaprogramming. A dynamic value packages an arbitrary runtime value
together with its type. As Cardelli defines it, `Dynamic.T` is the auto type `Auto A::TYPE with a:A end`
([type-system.md](type-system.md) §6.12), so a dynamic value is an auto value whose one component `a` is the value:

```quest
interface Dynamic
import
    reader: Reader
    writer: Writer
export
    Def T = Auto A::TYPE with a: A end
    error: Exception
    new(A::TYPE a: A): T
    be(A::TYPE d: T): A
    copy(d: T): T
    intern(rd: reader.T): T
    extern(wr: writer.T d: T): Ok
end
```

*A discrepancy in Cardelli:* the prose of §9.1 defines `Dynamic_T` as `Auto A::TYPE with a:A end`, but the
`Dynamic` interface in his appendix writes `Def T = Auto A::TYPE with :A end`, with an unnamed component. An unnamed
component cannot be selected, which would leave an `inspect` binder no way to reach the value, so Quest follows
§9.1. The global type name `Dynamic` also denotes this type.

- **`dynamic.new(:Type val)`**: `auto :Type with val end`.
- **`dynamic.be(:TargetType d)`**: `inspect d when TargetType with x then x.a else raise error as TargetType end
  end`: the value if `d`'s type component is a subtype of `TargetType`, otherwise `dynamic.error`.
- **`inspect d when T with x then ... end`**: as for any auto value, `x` is the component tuple, and `x.a` the
  packaged value.
- **`dynamic.copy(d)`**: A new dynamic value with the same type component and value (the value itself is shared).
- **`dynamic.extern(wr, d)`**: Serializes `d` into a stream in a cycle-safe, JSON-compatible representation.
- **`dynamic.intern(rd)`**: Deserializes a dynamic value from an input stream, reconstructing the object graph,
  resolving cyclic/shared references, and restoring the packaged type for subsequent `dynamic.be` checks.

---


## 2. Wire Format, Version 1

The interpreters (`bootstrap/python/quest/values/dynamic_json.py` and its writer and reader, and
`questlang/values/`), compiled code (`lib/dynamic/`), and WebAssembly's runtime (`runtime/wasm/dynamic`) implement
it. Types are structured nodes in a table, not Quest type expressions
printed as strings, because printing a recursive type shares nothing (a single `syntax_ast` type printed as 5 MB),
reading one would need a Quest type parser in every reader, and nested dynamics would repeat their whole type.

A serialized dynamic value is one JSON document that holds a **type table** and a **value**. Every type the
document mentions is written once, as structured JSON, in the table; types and values refer to table entries by
index. Values are decoded by following their type, so the value encoding stays close to plain JSON.

### 2.1. Document

```json
{
  "quest": 1,
  "types": [ <TypeNode>, ... ],
  "type": <TypeRef>,
  "value": <Value>
}
```

- **`quest`**: the format version, an integer. A reader rejects versions it does not know (`dynamic.error`).
  It is independent of the build ABI version (docs/build-process.md §5.2), although `.qi` files use this
  format, so changing it also bumps the ABI.
- **`types`**: the type table. Nested dynamic values anywhere in `value` use the same table.
- **No object repeats a key,** anywhere in the document (a record's field, a type node's tag, the document's own
  members): a reader refuses one (`dynamic.error`), since which of its values a reader took would differ. Every
  reader does: the runtime's, and both interpreters' (decided 2026-11-15).
- **A read takes the whole document,** the JSON value that starts at the first character after whitespace and ends
  where its brackets balance, and only then refuses or decodes it. A refused document, for a repeated key or any
  other reason, leaves the reader just after it, so the next read from the same reader starts at the next document.
  Text that is not JSON at all leaves the reader wherever the scan stopped: at the end of the input, or after the
  character that broke it.
- **`type`**: the type of the dynamic value.
- **`value`**: the value, encoded as §2.4 describes for that type.

The top level is not a value, so its keys need no `@`.

### 2.2. Type References and Type Nodes

A **TypeRef** is either the name of a built-in type, as a string, or a non-negative integer index into
`types`:

| Built-in name | Type |
| :--- | :--- |
| `"Ok"`, `"Bool"`, `"Char"`, `"String"`, `"Int"`, `"Real"` | the basic types |
| `"Dynamic"` | `Dynamic.T` |

A **TypeNode** is a JSON object with exactly one key, naming the type constructor:

| Node | Type |
| :--- | :--- |
| `{"record": {"<label>": TypeRef, ...}}` | `Record ... end` |
| `{"tuple": [["<label>", TypeRef], ...]}` | `Tuple ... end` (value components only, in order) |
| `{"variant": {"<tag>": TypeRef \| null, ...}}` | `Variant ... end`; `null` for a case without a payload |
| `{"option": {"<tag>": TypeRef \| null, ...}}` | `Option ... end`; a case's components are a `tuple` node |
| `{"array": TypeRef}` | `Array(T)` |
| `{"fun": {"params": [["<mode>", TypeRef], ...], "result": TypeRef}}` | a monomorphic function type |
| `{"exception": TypeRef}` | `Exception(T)` |
| `{"abstract": "<module path>.<name>", "rep": TypeRef}` | an abstract type exported by a module (§2.3) |
| `{"abstract": "<module path>.<name>", "args": [TypeRef, ...], "rep": TypeRef}` | an application of an abstract type operator exported by a module (§2.3) |
| `{"external": "uint64_t"}` | the external type `uint64_t`, the representation of `word.T` (§2.3) |
| `{"auto": {"bound": TypeRef \| null, "components": [["<label>", TypeRef], ...]}}` | `Auto A <: B with ... end` (`bound` is `B`), or `Auto A::TYPE with ... end` (`bound` is `null`) |
| `{"param": N}` | the type parameter of the auto type `N` auto types out from this reference (0 is the innermost) |

A **label** is a field name, prefixed with `var ` when the field is mutable (`"var next"`). An unnamed tuple
component has the label `""` (or `"var"` when mutable). Identifiers cannot contain spaces and `var` is a
keyword, so labels are unambiguous. A function parameter is written by its mode alone (`""`, `"var"`, or `"out"`),
since parameter names do not affect function types. `Out(T)` does not occur in the types of values.

Variant and option cases are listed in the order of their names, which is how compiled code numbers them
(types listing the same cases in different orders are equal, [type-system.md](type-system.md) §6.8); a reader
accepts them in any order. An option case with components (`cons with head: Int tail: L end`) refers to a tuple
node for them; a case without, and a variant case without a payload, has `null`.

**Recursive types are cycles in the table.** Quest's recursive types are equi-recursive: two types are equal
when their infinite unfoldings are, and a recursive type is a finite graph with type constructors at the nodes
(Typeful Programming §4.7). The table is that graph, so it needs no `Rec` binder: a reference back to an
enclosing node is the recursion. For example, `Rec(L) Option nil cons with head: Int tail: L end end` is

```json
"types": [
  {"option": {"cons": 1, "nil": null}},
  {"tuple": [["head", "Int"], ["tail", 0]]}
]
```

Type operator applications are reduced before writing (`List(Int)` is written as the type it denotes), and
aliases are written as their meaning.

**Canonical tables.** Both backends write the same table for the same type, so that their output can be
compared, as the golden tests do. A writer builds the graph of the types it meets (from types in the interpreter,
from descriptors in compiled code, which unroll recursive types differently), merges structurally equivalent nodes
(partition refinement to the coarsest bisimulation, starting from each node's constructor and labels), and numbers
the remaining nodes in the order a depth-first walk first reaches them: from the dynamic value's type, then from
the types of nested dynamic values in the order their values are written, visiting each node's components in the
order the node lists them (record fields by name, cases by name, tuple components and parameters in
order, then a function's result; an abstract node's arguments, then its representation). An abstract node's name is
part of its label, as a field name is. The table is therefore minimal, and equal types have one entry. A reader does not
rely on this: it compares types structurally, never by index.

**Auto types bind their type parameter.** An auto node's components refer to it by `param` nodes, counting auto
types outward as de Bruijn indices do, so that equal auto types have equal nodes whatever their parameters are named
(compiled code's descriptors refer to it the same way, as `quest_type_bound_vars[N]`). In
`Auto A::TYPE with a: A inner: Auto B::TYPE with b: B back: A end end`, `a` and `b` are `{"param": 0}` and `back` is
`{"param": 1}`. `Dynamic.T`, which is `Auto A::TYPE with a:A end`, is written by its built-in name. A type whose
references to a parameter would need different indices in different unfoldings (an auto type inside a recursive
type that passes through it and mentions an outer auto type's parameter) is not regular in this form and is not
encodable.

**Not encodable.** Polymorphic types (`All`), tuple types with type components (abstract tuples), and type
operators themselves have binders that this table does not express. Nor are external types other than `uint64_t`.
`dynamic.extern` raises `dynamic.error` for a type containing one. A later version of the format could add binder
nodes.

### 2.3. Abstract Types

Cardelli allows every dynamic value to be externed except readers and writers (Typeful Programming §9.1), and
requires the type in a dynamic to be *closed*: it may not contain free type variables. A module's abstract type
`a.T` is closed in that sense, because it is named through the global name space of compiled modules, in which
`a.T` matches `b.T` precisely when `a` and `b` are the same module (§7.3, the diamond import). An abstract type
extracted from a local tuple value (`t.A`) depends on that value and is not closed. Type parameters of enclosing
polymorphic functions are not free in this sense: a type such as `Tuple fst: A snd: Int end` given to
`dynamic.new` inside generic code stands for its instance at the call's type arguments, which is what the dynamic
value records ([type-system.md](type-system.md) §6.12).

- **`dynamic.new` rejects value-dependent abstract types.** The typechecker reports a static error when the type
  given to `dynamic.new` contains an abstract type whose root is not a module (a let-bound tuple, a parameter, a
  block variable), since the type would escape its scope.
- **Module abstract types are written by global name and representation.** A module abstract type is written as
  `{"abstract": "geo/coord.P", "rep": TypeRef}`: the module's canonical path (docs/modules.md §2.3), a dot, the
  type name, and the type that implements it. The writer gets the representation from the module that defines it
  (in the interpreter, the module's environment; in compiled code, a descriptor the module registers for each
  exported abstract type). The canonical path is relative to the include paths and the program's directory, so a
  program that reads with different roots sees a different name, and treats the type as unlinked.
- **Abstract type operators are written applied.** An application such as `list.T(Int)` is written as
  `{"abstract": "list.T", "args": ["Int"], "rep": TypeRef}`, whose representation is the operator's representation
  applied to the arguments, so a reader never needs type operators.
- **External representations.** `word.T` is implemented as `external "uint64_t"`, which is written as the node
  `{"external": "uint64_t"}`, and its values as JSON integers. Other external types (the representations of
  readers and writers among them) cannot be externed, as Cardelli excludes readers and writers.
- **On `intern`, the representation is checked.** If the reading program links the module `geo/coord`, the
  abstract type is read as `coord.P` only if the recorded representation is equal (as an equi-recursive type) to
  that module's actual representation; otherwise `intern` raises `dynamic.error`. This catches a file written
  by a program linked with an older implementation of the module.
- **An unlinked module's type stays opaque.** If the reading program does not link the module, the type is
  reconstructed as an opaque nominal type with the same global name and representation. No static type in the
  program names it, so `dynamic.be` can only succeed at `Dynamic`-compatible types, and externing it again
  writes the same node. The first document a program reads with the name fixes its representation, and its number
  of arguments, for the program's run: a later document that gives the name another is refused with
  `dynamic.error`, since the two values would have one type, which is compared by its name, and two
  representations. An operator applied to other arguments is another type, with a representation of its own.

Within the language, abstraction is preserved: only `dynamic.be(:coord.P d)` yields the value, and only at type
`coord.P`. The JSON text does expose the representation, as it exposes every value.

### 2.4. Values

Decoding is directed by the type, so the same JSON shape can mean different things at different types (an array
is an `Array` or a `Tuple`; a string is a `String`, a `Char` or a payload-free case). A value that does not fit
its type raises `dynamic.error`.

| Type | JSON | Notes |
| :--- | :--- | :--- |
| `Ok` | `null` | |
| `Bool` | `true` / `false` | |
| `Int` | integer | Readers must parse 64-bit integers exactly, not through a double. |
| `Real` | number | As Python's `repr` writes it: the shortest digits that read back exactly, positional for decimal exponents in [-4, 16) (`100.0`, `0.0001`) and otherwise `1e+16`, `1e-05`. Infinities are the strings `"Infinity"` and `"-Infinity"`; NaN is not a `Real` value. |
| `Char` | one-character string | |
| `String` | string | Standard JSON escaping. |
| `Record` | `{"<field>": value, ...}` | Keys sorted; exactly the type's fields; `var` fields hold their current value. |
| `Tuple` | `[value, ...]` | In component order. |
| `Array(T)` | `[value, ...]` | |
| `Variant` | `"<tag>"` or `{"<tag>": value}` | Serde-style external tagging. A case without a payload, or with payload type `Ok`, is the bare tag. |
| `Option` | `"<tag>"` or `{"<tag>": [value, ...]}` | A case without components is the bare tag; otherwise its components, in order. A value of a case with a `var` component may be shared (§2.5). |
| `Dynamic.T` | `{"@type": TypeRef, "@value": value}` | The nested value's type is in the document's table. |
| other auto types | `{"@type": TypeRef, "@value": [value, ...]}` | The witness, then the components in order, each at its type with the witness for the auto type's parameter (for `{"param": N}`, the witness of the `N`th enclosing auto value). A reader rejects a witness that is not a subtype of the auto type's bound. A value of an auto type with a `var` component may be shared (§2.5). |
| abstract type | the value at its representation type | |
| `external "uint64_t"` | integer | From 0 to 2^64 - 1. |

### 2.5. Sharing and Cycles

`extern` and `intern` preserve sharing and circularities within one dynamic value, but not across values
(Typeful Programming §9.1). Records, tuples and arrays, and the option and auto values that a program can store
to, are written in full the first time when they are reached more than once, with an identifier, and as a reference
afterwards:

- A shared record has an `"@id": n` key alongside its fields. Field names never begin with `@`.
- A shared tuple or array is written as `{"@id": n, "@items": [value, ...]}`; the type says which it is.
- A shared option value of a case with a `var` component is written as `{"@id": n, "<tag>": [value, ...]}`. No
  case's name begins with `@`.
- A shared value of an auto type with a `var` component is written as
  `{"@id": n, "@type": TypeRef, "@value": [value, ...]}`.
- Every later occurrence is `{"@ref": n}`.
- A shared object written at another type than its place's has `"@as": TypeRef` after its `"@id"`, and is written as
  that type has it (below).

Identifiers are integers, numbered from 1 in the order the writer first reaches the shared objects. Only objects
reached more than once get one. An object's `@id` always precedes its `@ref`s in the document, so a reader can
allocate the object when it meets the `@id`, before reading its components. Writers put `"@id"` first; readers take
it anywhere among an object's members. Empty tuples and the components of an option value are never written as
shared: compiled code has one empty tuple, and stores an option's components in the option value itself. So an option
value and the tuple that a case's binder gives of it (`when cons with c`) are written as two objects, each shared
with itself only.

A cell that holds itself is written once, where before it could not be written:

    Let Rec L = Option nil cons with head: Int var next: L end end

    {"@id": 1, "cons": [1, {"@ref": 1}]}

**An object reached at several types.** A record may be held as itself and through a view with fewer fields, a
tuple at a prefix of its components, an option at a type with more cases. A reader asks of each `"@ref"` that the
type the object was read at be a subtype of the type the reference is read at, so a writer writes the object at the
least of the types it is reached at. Where the place it is first written has another type, a supertype's, the object
is written there in full at the least type, which `"@as"` names, and a reader reads it at that type and has it at
the place's type, as it would an `"@ref"` to it. A pair of a view of one field and the record of three it is a view
of, in that order:

    "types": [{"tuple": [["", 1], ["", 2]]}, {"record": {"c": "Real"}},
              {"record": {"a": "Int", "b": "String", "c": "Real"}}]

    [{"@id": 1, "@as": 2, "a": 1, "b": "two", "c": 3.0}, {"@ref": 1}]

An object written with `"@as"` has an `"@id"` whether or not anything refers to it, and the type `"@as"` names is a
root of the type table. Of types that are each other's subtypes the first reached is the one written at. Where the
types have no least (two views of a record, neither with all the other's fields, and the record itself not reached),
the object is written once for each of the least among them, and read as that many objects. No program can tell
them from one unless a `var` component is in two of those types, when a store through one would be seen through
the other; `extern` then raises `dynamic.error`, as it does for two array types, whose elements can always be
stored to. A program can tell them by identity (`is`). `extern` also raises where the type to name with `"@as"`
mentions the parameter of an enclosing auto type and the object was reached at that type inside other auto values,
with other witnesses, than the place it is first written ([tasklist.md](tasklist.md)).

**Which option and auto values are shared.** The rule is the case's, and not the type's: in `L` above a `cons` may
have an `"@id"` and a `nil`, a bare tag, may not, nor may a case of the same type with no `var` among its components.
An auto value may have one where its type has a `var` component; `Dynamic.T` has none. A type table says which these
are, so a reader knows from the type where an `"@id"` may be. Where there is no `var`, no program can tell two copies
from one, and no value can hold itself except through a slot that can be stored to, which is in an object that is
shared; so such a value reached twice is written in full twice and read as two, and a list of immutable cells costs
no lookup. A variant is never shared: it is its tag and its value, with no location of its own
([extensions.md](extensions.md)), and nothing in the language stores to a variant's `var` case.

**What a reader refuses,** with `dynamic.error`:

- an `"@id"` on an option's case with no `var`, on an auto value whose type has none, or on a variant: no writer
  writes one, and refusing it keeps one document for one value;
- an `"@ref"` at a type that the type the object was read at is not a subtype of, as for a record or a tuple;
- an `"@as"` with no `"@id"` beside it; one that names a built-in type, an abstract type or a parameter; one whose
  type is not a subtype of its place's, or is the same type as its place's, which a writer writes without one; and
  one on a variant or on a `Dynamic.T`.

An `"@id"` that no `"@ref"` refers to is read, and `"@as"` is taken anywhere among an object's members. A reader
from before 2026-12-05 refuses a document with an `"@id"` on an option or an auto value, taking it for a case the
type does not have, and one with an `"@as"`, taking it for a field the type does not have; such a document is of a
value that was written then with its sharing lost, or could not be written, or was written and could not be read.
The version is still `"quest": 1`.

### 2.6. Non-Externable Values and Errors

- Readers, writers and closures cannot be externed; nor can values whose type is not encodable (§2.2), including
  values of external types other than `uint64_t`. `extern`
  raises `dynamic.error`. (Cardelli allows functions to be externed; that needs a code representation that this
  format does not have.)
- Exception values cannot be externed either. Each evaluation of an exception expression makes a new exception,
  and handlers match exceptions by identity, so an exception read back from a file could never be caught by any
  handler in the reading program. Types may still mention `Exception(T)` (for instance in a variant case the value
  does not use), so the type node exists.
- `intern` raises `dynamic.error` on malformed JSON, an unknown `quest` version, a type reference out of range,
  a type node it does not recognize, a value that does not fit its type, an undefined `@ref`, an abstract type
  whose representation does not match (§2.3), or one whose representation, followed through abstract types, never
  reaches a type that is not one.
- **A value, a document or a type nested past what the stack holds** raises `dynamic.error` from `extern`, `intern`
  and `be`, at a depth that is each implementation's own (§3.6, Depth): a thousand levels are handled everywhere,
  and millions nowhere.
- **A number is one JSON number, whole:** `1-2`, `012`, `1.`, and `1.5.2` are malformed, though a C library's
  `strtoll` or `strtod` would read the start of each. Every reader refuses them
  (`tests/source/stdlib/dynamic_malformed.quest`).
- **An integer past an `Int`'s range is refused** where an `Int` is read, and as an `@id` or an `@ref`: §2.4 asks
  that integers be read exactly, and such a one can't be. It is still a `word.T`'s value up to 2^64 - 1, and a
  `Real`'s, rounded to the nearest. Readers once took the nearest `Int` (user, 2026-12-02).
- **A tuple type or an auto type that names a component twice is refused,** `var` or not, as the language refuses the
  type. Components with no name are as many as there are.

### 2.7. Formatting

`extern` writes compact JSON with no whitespace (`separators=(",", ":")`), so output is deterministic across
the interpreter and compiled code.

---

## 3. Implementation Architecture

The JSON text itself is `util/json`'s ([libraries.md](libraries.md) §1.13) in the self-hosted interpreter, Python's
`json` in the bootstrap's, and `util/json`'s scanner and `dynamic/text` in compiled code (§3.6); WebAssembly's
runtime parses with `util/json` and writes a value's text itself. All write the same bytes for the same document,
which `tests/source/stdlib/json_dynamic.quest` checks. The self-hosted interpreter, compiled code, and WebAssembly's
runtime share the type table's canonical form and its checks (`util/dynamicTypes`,
[libraries.md](libraries.md) §1.24).

### 3.1. Writing

Writing takes two passes over the value: the first finds the objects reached more than once, among those that may be
shared (§2.5), and collects the types
of the dynamic value and of the nested dynamic values it reaches; the type table is then made canonical (§2.2); the
second pass writes the document. Both passes follow the value's type, so a record viewed at a supertype writes only
that type's fields.

The first pass keeps the type each object was first reached at, and notes a later reach at a type that the first is
not a subtype of. Only then is the value walked twice more before the table is made (§2.5): once to collect every
type each object is reached at, the object walked at each, with the witnesses around it; and, the type each is
written at chosen, once as the first pass again, each object walked at that type and known by itself and that type.
Every implementation does the same, so the documents agree; `tests/source/stdlib/dynamic_shared_supertypes.quest`
has the cases.

### 3.2. Reading

Reading takes one pass over the value, after the type table is turned into types. An object with an `@id` is
allocated and registered before its components are read, so `@ref`s inside it and after it resolve to it. An auto
value's is allocated once its witness is read, which `"@type"` before `"@value"` allows. An object with an `"@as"`
is read at the type that names, as the same object without the `"@as"`, registered at that type, and converted to
its place's type as an `"@ref"` to it is.

Each implementation knows an object by what it has for an identity: the bootstrap by Python's `id` of a record, of an
option's components or of an auto value's; the self-hosted interpreter by maps on identity, with one of their own for
option and auto values, which are known by their components' tuple; compiled code by address (§3.6); and
WebAssembly's runtime by reference, in a list of the objects met, each with whether it is an object, an option or an
auto value.

- **Interpreter** (`bootstrap/python/quest/values/dynamic_reader.py`): builds `QType`s from the graph. A node reached
  again while it is still being built is a back edge, so the node becomes a recursive type `Rec(X) ...` and the
  back edge becomes `X`; any choice of binder places gives an equal type. No Quest parser is involved.
- **Compiled code** (`lib/dynamic/valueReader`): builds `QTypeDescriptor`s directly, since descriptors are
  already graphs: one descriptor is reserved per node, and their references are then filled in (`os/descriptor`).
  `dynamic.be` keeps comparing descriptors structurally (`quest_is_subtype`).

Every reader takes the whole value from its reader before it decodes any of it, so a refusal comes after the
document is consumed and leaves the reader just after it (§2.1): the bootstrap by a count of brackets, the
self-hosted interpreter with `util/json`'s `json.read`, and compiled code and the wasm runtime with `json.take`,
which is that function's scan.

### 3.3. Descriptors in Generated C

Static descriptors carry the full structure of their type (record and tuple labels with `var` flags, case
payloads, function parameters and results), so compiled code's writer produces the type table from them. The opaque
descriptor of a module's abstract type is named by its global name (§2.3), and its representation is found
through the module's registration (§3.5). A descriptor's `.name` is used only in diagnostics (and, for
opaque types, in comparisons), so it is the type printed and cut off at 80 characters (`short_type_name` in
`quest/types/dump.py`, `shortTypeName` in `questlang/types/dump`). Static descriptors are not registered with the
runtime or looked up by name, and the runtime parses no type strings.

### 3.4. `.qi` Files

Interface artifacts are documents of this format (§2.1), and their contents are its values. Their signatures are
Quest-syntax strings (`typeSig`, `manifestType`), not type nodes, because they are compiler metadata that need type
variables and path types.

### 3.5. Abstract Types

- **Interpreter.** Elaborating a module records each exported abstract type in a process-wide registry
  (`quest/modules/abstract_types.py`), by the symbol id of its opaque type and by its global name, with its
  representation (the definition in the module's internal scope). The opaque type has one symbol id per global
  name, in every environment: the interpreter evaluates a module in an environment of its own, and the type it
  reads must be the one the program was checked with. The writer looks up an abstract type, or the operator of an
  application, and writes the value at the representation (applied to the arguments). The reader looks up the
  name: for a linked module it checks that the recorded representation is equal (`is_type_equal`) to the
  module's, applied to the arguments, and yields the module's abstract type; for an unlinked one it makes one
  opaque type per global name and registers it with the recorded representation, so that values read with the
  same name have the same type, and externing them again writes the same node.
- **Compiled code.** Each module registers its exported abstract types when it is initialized
  (`qv_mod_<name>_init`), with `quest_register_abstract_type(name, arity, rep)`. An abstract type operator
  registers its representation as a template whose holes are the operator's parameters, so its application's
  representation is `quest_instantiate_descriptor` of the template at the arguments, which is the layout in
  which a value of the application is held outside the module. A value of an abstract type is held outside its
  module as a `QVal`, so the writer writes it through its representation as it writes a value stored in the
  representation of a type parameter. A bounded abstract type (`T::POWER(B)`) is held outside its module as a
  value of its bound, viewed at the bound, so its descriptor is a stored descriptor (`QTYPE_KIND_STORED`) of the
  opaque type in the bound's representation, and `quest_convert` treats a module's abstract type as its
  representation: the writer and `dynamic.be` view such a value at the representation or at the bound as they
  need. The reader looks up the name, checks the representation by subtyping in
  both directions, and makes an opaque descriptor of its own for an unlinked name, with the
  recorded representation. `word.T` has its own descriptor, `quest_type_Word`.
- **Unlinked names in compiled code.** The runtime keeps the descriptor made of the first document that had each
  unlinked name at each list of arguments (`quest_unlinked_abstract_agrees`, `quest_types.c`), and
  `descriptor.checkAbstract` is false for a later one whose arity differs or whose representation, at equal
  arguments, is not a subtype of the kept one's in both directions. WebAssembly's runtime keeps the same list in
  `runtime/wasm/dynamic`. Both check the abstract types that the type of a value read reaches, a linked module's
  too, and not a table's other nodes, which are no types of the document's value; the interpreters make a node's
  type when it is reached. `tests/source/stdlib/dynamic_unlinked_abstract.quest` holds every implementation to
  the same answers, and [tasklist.md](tasklist.md) has where they still differ.

### 3.6. Compiled Code: Plans

In compiled code on the native targets (C, ssac, arm64, and the JIT), `extern` and `intern` are Quest:

| Module | Sound | What |
|---|---|---|
| `util/dynamicTypes` | yes | The type table: nodes, the canonical table of a graph of them, and a document's `"types"` read and checked. The self-hosted interpreter's is the same module |
| `os/descriptor` | no | A descriptor read part by part, descriptors made from parts, objects made of a descriptor, proxies and views ([libraries.md](libraries.md) §4.4.1) |
| `os/value` | no | A word loaded or stored at an address: `load`, `put` (with the collector's barrier), `putScalar` (without) |
| `dynamic/plans` | no | A type's plan from its descriptor, the plans' cache, a type's node |
| `dynamic/text` | yes | JSON's scalars written into a buffer |
| `dynamic/valueWriter` | no | The scan for sharing, and `extern` |
| `dynamic/valueReader` | no | Descriptors from nodes, and `intern` |

The interpreters run no unsound module, and an interpreted value has no descriptor, so they supply the last two
themselves, over their own writer and reader ([interpreter.md](interpreter.md) §1). WebAssembly has no addresses, and
has its own variant of `lib/dynamic` over `runtime/wasm/dynamic`, which walks a value by its descriptor and shares
only `util/dynamicTypes` and `util/json` with these.

**A plan** is data made from a descriptor the first time it is met, by which a value of the type is walked:

| Type | Its plan |
|---|---|
| A scalar | one of a few leaves: `Int`, `Real`, `Bool`, `Char`, `String`, `Ok`, `word.T` |
| A record | an array of entries, a field each in name order: its label already escaped (`"name":`), whether it is `var`, and the field's plan |
| A tuple | the same, with each component's offset |
| A variant or option | an array by tag: the case's name escaped, whether it is bare, whether an option's case has a `var` component and so may be shared (`entered`), and its payload's plan or plans |
| An array | its element's plan |
| An auto type | its components' entries and offsets, and whether one is a `var`; the witness's plan is found for each value |
| An auto type's parameter | a leaf holding its depth: the plan is that of the witness that many auto values out, which the walk keeps on a stack of its own |
| An abstract type, a stored type | its representation's plan, with the conversion to make first |

A walk is a loop over a plan's entries with a branch on the child's kind, and reads no descriptor, with three
exceptions the representation makes ([c-representation.md](c-representation.md) §5):

- **a record's field** is at the payload plus the entry of the value's own dictionary, since a record may be a
  subtype's seen at this type;
- **an auto value's witness** is in the value, and its plan is looked up;
- **a tuple or an option may be a proxy,** a tagged pointer to a view of another object, whose tag and components
  are read through the runtime and not at the plan's offsets. Proxies are rare, and `intern` makes none.

A recursive type's plan is cyclic: it is entered in the cache before its entries are filled. Plans are data, and not
closures or generated code, so that one plan serves the three walks (the scan for sharing, the writer, the reader),
a type that `intern` made from a document gets one as any other does, and nothing is asked of the compiler.

**Plans are kept** for the process, by their descriptors' addresses, in a cache of 4,096 entries that evicts when it
is full: `intern` and instantiation make descriptors on the heap, and the runtime has no weak references, so a map
of every descriptor ever seen would hold each for good. An entry refers to its descriptor, which is therefore alive
and its address not another's while the entry is there. A plan refers to its children's plans directly, so an
eviction breaks nothing, and a type met again gets a second plan.

**Writing** walks the value twice by its plan: once to find the objects reached more than once (a table by address,
open addressing, a record entered by its payload, which its views share, a tuple and an option by its original and
not a proxy, and an auto value by its address plus one, since its first component may be a tuple held in place at
that address) and the witnesses of the auto values inside; and once to append the document to one
buffer, which reaches the writer only when it is whole, so a value that can't be written writes nothing. An option
value or an auto value is looked up only where its plan says it may be shared, and the first walk goes into one's
components only the first time, which is what ends a cycle. An entry's mark holds the descriptor of the type the
object was first reached at with its count, so the test for a reach at another type (§3.1) is a compare where an
object is reached again, and nothing where it is not; the walks that follow one keep a map by address of their own.
The reader finds an `"@as"` where it reads an object by its members, which it does when the object is not as it
expected: it makes a text of the object with the `"@id"` first and without the `"@as"`, and reads that at the type
named. A label is copied from the plan, already escaped.
Between the two the canonical table is made from the plans' nodes
(`dynamicTypes.canonicalTable`). Where the first walk meets no auto value, the table is the witness's type's alone,
and the document's text up to its value is kept with the witness's plan: a second value of the type has no table
made.

**Reading** takes the document's text from the reader (`json.take`), finds its four members, reads `"types"` as a
tree (`dynamicTypes.readTable`, which checks it), makes a descriptor of each node, and reads `"value"` a token at a
time, the plan saying which token comes next. No tree of the value is built.

- **A record's fields** are read by comparing the bytes that come next with `"@id":` and then with each entry's
  label, which is how every writer writes one. A record written another way is read by finding its members. An
  object whose `"@id"` is not its first member can be referred to by an `"@ref"` before the id in the text, so a
  value whose first reading is refused is read once more, with those objects found first.
- **An option value** is read as before where the byte after its brace's key does not begin `"@`: its case's name,
  then its components into an object large enough for any case. Otherwise it is an `"@ref"`, or an `"@id"` and then
  the case, whose object is registered before its components are read; in a second reading the `"@id"` may be after
  the case. A tree of options is read in as many instructions as before there was such a path
  ([benchmarks.md](benchmarks.md) §58).
- **An array with no `"@id"`** grows as it is read and is copied once to its length; one with an `"@id"` must exist
  before its elements are read, since an element may refer to it, so its elements are counted first.
- **Ids** are numbered from 1 in order by every writer, so an array by id serves; a document that numbers them
  otherwise falls back to a map.
- **The last 8 type tables read are kept,** by their text, each with its nodes and the descriptors made of it, so
  documents of one type make them once; the table read last is passed over by one comparison of its text. A table
  with an abstract type keeps its nodes and not its descriptors, which are made again for each document: a module
  loaded later may register the type, and a descriptor made before that would be stale.
- **An abstract type that is its own representation** is refused when a type a value is read at reaches it, whether
  or not a value is read at it, as the interpreters refuse it.

**The collector** may run at any point of either walk: there is no hold. An object read is allocated zeroed, with
the layout of words, under which a zero and a scalar are both passed over and every word is taken ambiguously, and
is filled through `put`, whose barrier a store of a pointer needs. A descriptor is reserved, valid to the collector
from that moment, and then filled. The writer's table by address is sound because the heap does not move
([collector.md](collector.md)).

**Depth.** Every walk here recurses a level of what it walks: of the value, of a document's value, or of a type.
A value may be a list as long as memory holds, and a document is
nested as deep as its writer liked, so no stack is sure to hold the walk; and compiled code that runs out of stack
ends the process, with no handler run ([exceptions.md](exceptions.md) §6). Each walk therefore brackets its
recursion with `dynamic/depth`'s `enter` and `leave`, and raises `dynamic.error` where `enter` is false:

- **Compiled code asks how much of the stack is left** (`os/value`'s `stackLow`: under 1 MB above the stack guard's
  limit), once every 16 levels, so each walk stops where its own frames no longer fit and no depth is written down
  anywhere. A `dynamic/depth.T` is two words, the level and the level at which to ask next, and the writer and
  the reader add to the level themselves where it is under the next asking, since a call to another module is not
  inlined. Against no guard at all the cost is 2.0% of the instructions to write a tree of options, 1.7% to write
  documents of 300 types, and under 1% in every other row of `benchmarks/dynamic` (2026-12-04).
- **The walks guarded** are the writer's `scan`, `emit` and `refOf`, the reader's `read` and `visit`, and `plans`'s
  `make`, whose guard is the module's own, started again with the cache after a `make` that raised.
  `util/dynamicTypes`'s canonical table is made with a stack of its own, since that module is no part of the
  unsound library and is interpreted as written.
- **`util/json` recurses a level of the text and has no guard.** The compiled reader gives it one thing, a type
  table's text, and counts that text's brackets first: more than 16 inside one another is no table.
- **WebAssembly cannot ask.** A module does not see its stack, and an engine's trap is no exception, so
  `runtime/wasm/dynamic` counts levels (`lib/dynamic/depth.wasm.mod.quest`) against 4,000, half of what reading a
  document has room for in the 8 MB the driver gives a program under wasmtime (8,100 levels measured, 16,200 under
  node). It parses a whole document with `util/json` before it walks it, so the text's brackets are counted against
  the same number first. A page's stack is a sixteenth of the driver's; what overflows there is the host's to
  catch, as any deep recursion is ([wasm.md](wasm.md) §6.3).
- **The self-hosted interpreter** is compiled code, and its writer and reader (`questlang/values/`) bracket their
  walks of a value, of a document's value and of a type the same way, asking the stack. It holds a document as a
  tree of JSON between the text and the walk, so `values/dynamicJson` has a `parse` and a `dump` of its own that
  keep the containers they are inside in vectors and call `util/json` for scalars alone: neither recurses, and no
  count of the text's nesting is needed. Compiled to WebAssembly, where it cannot ask, its walks count against
  2,000.
- **An interpreted program that imports `dynamic/depth`** (the self-hosted interpreter's own writer and reader,
  when an interpreter runs them, as a test does) has no stack to ask about but its interpreter's, and `os/value`
  is not interpreted. Both interpreters supply the module themselves (`builtinModule`), counting levels against
  the limit the walk gives, as WebAssembly's variant does.
- **The bootstrap** turns Python's `RecursionError`, raised anywhere under its writer or its reader, into
  `dynamic.error`.
- **Subtyping on descriptors** (`quest_is_subtype`, which `dynamic.be` calls) recurses a level of the two types in
  C. It asks `stackLow` at each level and fails the proof where it is true, as it does when its fuel is gone, so
  `be` of a value whose type the reader had stack for raises `dynamic.error` and does not end the program.

`tests/differential/dynamic_depth.quest` has a value and a document of each kind a thousand levels deep, which every
mode handles, and millions deep, which every mode refuses. `tests/source/stdlib/dynamic_depth_types.quest` has a
type table that is a chain of a million types, for compiled code alone, since the interpreters take minutes over it.

What is not guarded:

- **Time.** The canonical table's classes are found by rounds of refinement, and a chain of $n$ types takes $n$
  rounds over $n$ nodes: writing a value whose type is a chain of 40,000 takes six minutes
  ([tasklist.md](tasklist.md)). No type a program declares is such a chain; a document's may be, and a program that
  writes back what it read pays for it.
- **Other recursion over a type in C**: converting a value between two views of a type nested as deep
  (`runtime/quest_views.c`) recurses a level of the type, unasked. It follows a subtype check of the same types,
  which fails first on a stack that low, but nothing proves that it always does.
- **A page's stack** is a sixteenth of what the driver gives a WebAssembly program, less than 4,000 levels of a
  document take; what overflows there is the host's to catch, as above.
- **`util/json`** in a program of its own: `json.parse` and `json.dump` recurse a level of the text.
- **The margin is a guess.** 1 MB is for the 16 levels between two askings, the raise, a handler, and a collection
  begun that deep; the largest guarded frame was not measured in each backend, nor a collection's own need there.

[benchmarks.md](benchmarks.md) §53 to §57 measure these modules against the serializer in C they replaced
(2,252 lines of `runtime/`, whose tables of objects and of ids did not grow, and which held the collector off for
the length of a call).

---

## 4. Example Serialization

### Cyclic Record in Quest
```quest
Let Node = Record id: Int var next: Dynamic.T end
let n1 = record id = 1 var next = dynamic.new(:Ok ok) end
let n2 = record id = 2 var next = dynamic.new(:Node n1) end
n1.next := dynamic.new(:Node n2)

let d = dynamic.new(:Node n1)
dynamic.extern(writer.output d)
```

**Serialized JSON output (compact on the wire, formatted here for clarity):**
```json
{
  "quest": 1,
  "types": [
    {"record": {"id": "Int", "var next": "Dynamic"}}
  ],
  "type": 0,
  "value": {
    "@id": 1,
    "id": 1,
    "next": {
      "@type": 0,
      "@value": {
        "id": 2,
        "next": {"@type": 0, "@value": {"@ref": 1}}
      }
    }
  }
}
```

The record type is written once, though three dynamics use it. When decoded with `dynamic.intern(reader.input)`,
`n1.next.next` is identical to `n1` in memory, and `dynamic.be(:Node d)` succeeds.

### Recursive List
```quest
Let Rec IntList = Option nil cons with head: Int tail: IntList end end
let l = option cons of IntList with tuple let head = 1 let tail = option nil of IntList end end end
dynamic.extern(writer.output dynamic.new(:IntList l))
```

```json
{
  "quest": 1,
  "types": [
    {"option": {"cons": 1, "nil": null}},
    {"tuple": [["head", "Int"], ["tail", 0]]}
  ],
  "type": 0,
  "value": {"cons": [1, "nil"]}
}
```
