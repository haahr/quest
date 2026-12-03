# Dynamic in Quest

**A plan in progress** (begun 2026-12-01). Compiled code's `dynamic.extern` and `dynamic.intern` move from C into Quest,
as a serializer built to be fast: the work a type needs is done once a type, as a *plan*, and not once a value.
§2 is the design, §3 the steps, and §5 the alternatives that were considered and not chosen: a port of the C over a
reflection interface, a shared type table alone, one serializer for the interpreters too, and repairing the C.

Step 1 measures before anything is built, and step 4 is a place to stop. §3.1 records where the steps stand.

## 1. Today

There are four implementations of the dynamic format ([dynamic.md](dynamic.md), [json.md](json.md) §4):

| Implementation | Where | Types it walks | Values | JSON |
|---|---|---|---|---|
| The bootstrap | `bootstrap/python/quest/values/dynamic_*.py` | `QType` | the interpreter's | Python's `json` |
| The self-hosted interpreter | `questlang/values/dynamic{json,writer,reader}` (1,846 lines) | `types/model`'s types | `values/model`'s, which say what they are | `util/json` |
| Compiled code (C, ssac, arm64, the JIT) | `runtime/quest_serialization.c` (2,174 lines) | run-time descriptors | one word, read by its type | its own |
| WebAssembly | `runtime/wasm/dynamic` (1,700 lines) | `wasm/core`'s `Desc`, a tuple | an `eqref`, read by intrinsics | its own, in Quest |

The compiler's `.qi` files go through the interpreter's (`modules/artifacts/interfacecompiler`). This plan replaces
the third row.

### 1.1. What Is Wrong with the C

- **It reads files anyone may have written, in C.** A review found it reading `1-2` as 1 and `012` as 12, ending
  the program with `runtime.stackOverflow` on a table whose abstract type is its own representation, where the
  self-hosted interpreter raises `dynamic.error` for each, and writing 2^-1017 with a digit more than `conv.real`.
  Step 0 fixed those; that they were there is the point.
- **It does a type's work at every value.** At each record it reads the descriptor again for the field count, each
  field's type, its label, and its offset, and escapes each label again.
- **Its tables don't scale.**

  | Where | What it searches | Grows with |
  |---|---|---|
  | `quest_tg_canonicalize` | every earlier node, a node, a round | the value's distinct types |
  | `quest_tg_ref` | the node of a descriptor | the value's distinct types |
  | `QPtrTable` | 1,024 chained buckets, never more | the value's records, tuples, and arrays |
  | `quest_id_find` | a list of every `@id` read so far | the document's shared objects |

- **It holds the collector off** (`quest_gc_hold`) for the whole of each operation, since its graph, its tables,
  and its parsed tree are stored into one another without barriers. A large document is read with no collection.
- **It builds a tree** of the whole document before it makes a value from it.
- **Nothing is kept between calls.** A program that writes a thousand values of one type builds and canonicalizes
  the same type graph a thousand times.

### 1.2. What No Test Checks

`tests/source/stdlib/json_dynamic.quest` and the twelve `dynamic_*` tests beside it hold the four implementations
to the same text for the values they write. Before step 0 no test read a document that no writer made, which is
where §1.1's first item was found; WebAssembly's `readNumber` had the same fault, written to take the prefix
`strtoll` would.

## 2. The Design

For compiled code on native targets: C, ssac, arm64, and the JIT. The format is version 1's text, byte for byte.

### 2.1. Plans

A *plan* is data made from a descriptor the first time it is met:

| Type | Its plan |
|---|---|
| A scalar | one of a few leaves: `Int`, `Real`, `Bool`, `Char`, `String`, `Ok`, `word.T` |
| A record | an array of entries, a field each in name order: its label already escaped (`"name":`), whether it is `var`, and the field's plan |
| A tuple | the same, with each component's offset |
| A variant or option | an array by tag: the case's name escaped, whether it is bare, and its payload's plan or plans |
| An array | its element's plan |
| An auto type | its components' entries and offsets; the witness's plan is found for each value |
| An auto type's parameter | a leaf holding its depth: the plan is that of the witness that many auto values out, which the walk keeps on a stack of its own |
| An abstract type, a stored type | its representation's plan, with the conversion to make first |

A walk is one loop over a plan's entries, with a branch on the child's kind. No descriptor is read while a value is
walked, with three exceptions the representation makes ([c-representation.md](c-representation.md) §5):

- **a record's field** is at the payload plus the entry of the value's own dictionary, since a record may be a subtype's
  seen at this type. That is one load more a field, and no call;
- **an auto value's witness** is in the value, and its plan is looked up (§2.2). The walk pushes it on its witness
  stack, where a parameter's leaf finds it. The stack is the walk's own, and not the C's global one, so a raise leaves
  nothing to reset;
- **a tuple or an option may be a proxy,** a tagged pointer to a view of another object (`quest_is_proxy`), whose
  components are converted as they are read. The walk tests the tag bit, which is one instruction, and reads a proxy's
  tag and components through the runtime (`quest_option_tag`, `quest_tuple_element`, `quest_option_element`) and not at
  the plan's offsets. Proxies are rare, and `intern` makes none.

A recursive type's plan is cyclic: the plan is entered in the cache before its entries are filled.

Plans are data, and not closures or generated code:

- one plan serves the three walks (the scan for sharing, the writer, the reader), where a closure serves one;
- a type that `intern` made from a document gets a plan as any other does;
- nothing is asked of the compiler or the JIT.

### 2.2. Where Plans Are Kept

Plans last for the process, across calls of `extern` and of `intern`. They are not saved between runs: they hold
offsets and pointers, and making one costs about what writing one value of the type does.

- **By descriptor.** The cache is from a descriptor's address to its plan. Equal types with different descriptors (two
  instantiations of one polymorphic type) have a plan each, which is harmless.
- **The cache is bounded, and holds its keys.** `intern` and instantiation make descriptors on the heap, and the runtime
  has no weak references, so a map from every descriptor ever seen would hold each of them, and its plan, for good. The
  cache has a fixed number of entries (4,096 to begin with) and evicts when it is full. An entry refers to its
  descriptor, so the descriptor is alive, and its address not given to another, for as long as the entry is there. A
  plan refers to its children's plans directly, so evicting one breaks nothing, and a type met again after eviction gets
  a second plan.
- **`QTypeDescriptor` does not change.** An earlier form of this plan put a plan's word in each descriptor made at run
  time. The compiler's descriptors are `static const` (`__DATA,__const` from the arm64 backend), so the word would have
  added 8 bytes to every one of them for nothing, the runtime would have had to tell the two kinds apart before every
  write or fault, `quest_layout_descriptor` would have had to trace the word, and step 6 would have bumped the ABI. The
  bounded cache needs none of that.
- **`intern`'s own descriptors stay out of it.** A document's descriptors are made with their plans, an array of each by
  node, kept with the table (below). Putting them in the cache would evict the program's types once for every document
  read.
- **Tables by witness, on writing.** Where a witness's type has no auto type in it, which its plan says, the canonical
  table's text depends on the witness alone, and is kept with the witness's plan. `extern` of a second value of the type
  builds no graph. A table names an abstract type's representation, which a module registers when it is initialized; in
  a session a module may be loaded after a value of its type was read, so both table caches are emptied whenever an
  abstract type is registered.
- **Tables by text, on reading.** `intern` keeps the last few documents' `"types"` texts with the descriptors made
  from each, so that reading many documents of one type makes its descriptors and plans once. It is a small cache
  with eviction, for the same reason as above, and holds a table's descriptors and plans together.

### 2.3. The Unsound Kernel

Plans hold offsets, so the walks need words and allocation, and not an interface of types and values:

| Group | Operations | Where |
|---|---|---|
| Words | `load`, `put`, and a `putScalar` with no barrier | `os/value`, beside its checked `fetch` and `store` (below) |
| Objects | a record of a descriptor (its payload zeroed, its header's descriptor and its dictionary set, boxed); a tuple; an option of a case; a variant's box; an auto value of a witness; an array of n elements | new externals over `quest_alloc_sized`, `quest_alloc_array`, `quest_record_dict`, `quest_record_box`, `quest_variant_box`, `quest_auto_new` |
| Proxies | whether a word is one; a proxy's tag and components; the object it views | new externals over `quest_option_tag`, `quest_tuple_element`, `quest_option_element`, `quest_unproxy`; the test in line |
| Descriptors, read | kind, name, the parts' count, each part's type, label, offset, and flags; an auto type's bound; an abstract type's representation; a stored type's storage; a record's dictionary at a type | new externals, reads of `QTypeDescriptor` and its `extra` |
| Descriptors, made | a descriptor of each kind from its parts, reserved first and filled after, so that a recursive type's can be cyclic; an abstract type found by name | new externals over what `quest_read_type_table`'s `quest_fill_*_desc` functions do now |
| Types | `isSubtype`, `convert` | new externals over `quest_types.c`'s |

They would be one unsound interface, `os/descriptor`, beside `os/value` and `os/code`
([libraries.md](libraries.md) §4.4), with its C in `runtime/`. Making descriptors stays C: laying out a record or a
tuple is the runtime's business, and the same code serves instantiation.

Descriptors are read only while a plan is made, and made only while a table is read.

**The words must compile in line, and `fetch` and `store` don't.** Each is a call into `quest_code.c`:
`quest_value_fetch` checks the address for null and for alignment and loads; `quest_value_store` does the same, stores,
and calls `quest_barrier_slot`, whatever the word is. A million records of four fields would be four million calls for
`extern` and as many, each with a barrier, for `intern`, where the C's loads and stores are in line, and step 4's bar is
the C's time. `fetch` and `store` stay as they are, since their checks are documented and tested (`value.error`) and the
JIT's own uses are few. Step 3 adds three beside them, each an instruction in the SSA on every native backend and an
inline function in C:

- `load` is a load. There are no checks: the walks' addresses come from plans and from objects the walk just tested,
  and the module is unsound already;
- `put` is a store and the barrier, for a word that may be a pointer. The barrier is a call of `quest_barrier_slot`,
  as it is after every store of a pointer compiled code makes; the C backend's is the inline function;
- `putScalar` is a store alone, for an `Int`, a `Real`, a `Bool`, a `Char`, or a tag, which a plan's leaf knows it is
  writing. The SSA stores the word as an integer, so that the verifier of barriers doesn't ask for one.

The objects `intern` makes are allocated with `quest_layout_words`, as the C's are now: every word may be a pointer, and
the collector looks at each ambiguously. A descriptor made from a document has no layout of its own, and this is what
makes a half-filled object safe (§2.7).

### 2.4. Text

No tree is built in either direction.

- **Writing** appends to one buffer of bytes, which is written when the document is whole, so a value that can't be
  written still writes nothing. A label is copied from the plan, already escaped.
- **Reading** first takes the document from the reader into a text, by a scan that only balances brackets and
  strings: `intern` must leave the reader just after the document, so it can't read ahead. `util/json`'s `read`
  begins with that scan already. The four members' extents are found in the text, `"types"` is read (below), and
  `"value"` is read token by token, the plan saying which token comes next.
- **A record's fields.** Writers put `@id` first and the fields in name order, so the reader compares the bytes that
  come next with `"@id":` and then with each entry's label. A document in another order falls back to finding each
  member's extent first; an `@id` among them is entered in the table of ids before any field is read, since a field
  before it in the text may hold an `@ref` to it.
- **An array's length** is needed before its elements, since the array is allocated, and entered under its `@id`, before
  they are read. The reader counts first: a scan of the array's extent that skips strings and counts commas outside
  nested brackets, with no allocation. Arrays nested d deep are scanned d times more. An array with no `@id` could
  instead be read into a buffer and copied; that is tried only if step 5's numbers ask for it.
- **Strictness.** A key twice, a number not consumed whole, a leading zero, and an unknown escape are refused, as
  `util/json` with `parsingDynamic` refuses them.
- **Numbers.** An integer of 18 digits or fewer is read and written by a loop. A real is written by
  `util/realconv`'s shortest digits, and read by an exact fast path where its digits and exponent are small, and
  by the general one otherwise.

The serializer has no tokenizer of its own. `util/json` has a `Scanner` over a text with a position, and
`skipSpace`, `scanString`, `scanNumber`, `expectWord`, and `scanValue` on it, which its parser is written with and
doesn't export. Exported, with the scan that takes one value from a reader, they are everything below "which token
comes next", which is the only part a plan decides. The scan that takes the document from the reader is that
module's too, the one the interpreter's `intern` runs, so the two can't disagree about where a document ends; and
everything after it reads the text taken and never the reader. One addition: numbers scanned to an `Int` or a `Real`
directly, since `scanNumber` makes a `Value` for each. `"types"`, which is small, is `scanValue`'s tree.

### 2.5. The Type Table

`questlang/values/dynamicjson`'s `canonicalTable` already takes nodes and gives JSON, and mentions neither
`types/model` nor `values/model`. It moves to a library module, `util/dynamicTypes`, which the interpreter and the
new serializer share:

```
interface DynamicTypes
import
    collections/vector : collections/Vector
    util/json : util/JSON
export
    (* A table no writer makes: readTable raises it, and each caller turns it
     * into dynamic.error *)
    error: Exception(Ok)
    formatVersion: Int
    wordType: String

    (* A built-in type's name, or a node's index *)
    Def Ref = Tuple name: String index: Int end
    Def Shape = Tuple kind: String labels: Array(String) flags: Array(Bool) text: String count: Int end
    Def Node = Tuple shape: Shape children: Array(Ref) end
    builtin(name: String): Ref
    nodeRef(index: Int): Ref
    isBuiltin(r: Ref): Bool
    isBuiltinName(name: String): Bool
    varLabel(name: String isVar: Bool): String
    isVarLabel(label: String): Bool
    fieldName(label: String): String

    (* The canonical table of the nodes reachable from roots, and each node's
     * number in it (~1 for a node the table leaves out) *)
    Def Table = Tuple types: json.Value number: Array(Int) end
    canonicalTable(nodes: vector.T(Node) roots: vector.T(Ref)): Table
    refJSON(r: Ref t: Table): json.Value

    (* A document's "types" as nodes, node i the table's entry i *)
    readTable(types: json.Value): Array(Node)
end
```

Two changes from `dynamicjson`'s forms. `Table.index`, a `maps.IntMap` from the compiler's `common/maps`, becomes an
array, since nodes are numbered densely. And `fail`, which raises the interpreter's `dynamic.error` through
`values/model`, becomes the module's own exception, since `lib/dynamic` will import this module and so can't be
imported by it.

**What `readTable` checks** is what the interpreter's `checkNode`, `checkRef`, and `checkPairs` check now
(`dynamicreader`, lines 120 to 266), about nodes alone:

- each entry is an object of one known kind, or an abstract node of `abstract`, `rep`, and perhaps `args`;
- each ref is a built-in type's name or an index within the table;
- labelled lists are lists of pairs, a case's payload is a ref or null, a param's depth is a non-negative integer.

It adds no check the interpreter lacks. Step 0 found two it might have: the interpreter accepts a tuple that names a
component twice, and refuses an abstract type that is its own representation only where a type is made from it or a
value read at it, so a table with such a node that nothing uses is read (§3.1).

What depends on the reader's types stays with the reader: whether an abstract type's name is registered and its
arguments fit, whether a param's depth has an auto type that far out, bounds, and subtyping.

The serializer makes nodes from descriptors as it makes plans, one a descriptor, found by the same cache; so the
search `quest_tg_ref` makes is a lookup.

### 2.6. Sharing and Depth

- **Writing** keeps the first pass, since the format puts `@id` where an object first occurs. Its table is open
  addressing by address, two words an entry, doubled as it fills. A record is entered by its payload, which its
  views share, and a tuple by its original and not a proxy, as now ([dynamic.md](dynamic.md) §2.5).
- **Reading** needs no hash. Writers number ids from 1 in order, so an array by id serves; a document that numbers
  them otherwise falls back to a map.
- **Depth.** No implementation reads or writes a list of a million cells today: each recurses a cell. The walks here
  loop on a value's last part where they can, which is more than "recurse into every field but the last" says:
  - the scan for sharing loops on the last part, and has nothing to come back for;
  - `extern` has the closing brackets to write after the last part. It keeps them on a stack of bytes on the heap,
    pushes a value's closers when it loops into the last part, and pops and writes them when a part ends;
  - `intern` has the last part to store and the closers to read. It reads *into a place*, an object and an offset, and
    not to a result, so the last part's read is given the parent's slot and nothing is left to do in the parent but
    check its closers, which go on the same kind of stack;
  - a part that is converted after it is read (an abstract type's, a stored type's) is not in a last position, and
    recurses.
  A value nested deeper another way ends with `runtime.stackOverflow`, which the stack guard raises and a program can
  catch. This is new behaviour and not a repair; if the place and the stack of closers cost the common case time in step
  4 or 5, they are left out and depth stays as it is.

### 2.7. The Collector

There is no hold. This is the design's largest change to how the runtime behaves, and what its checks are for:

- **An object is allocated zeroed and filled through `store`,** so a collection in the middle of `intern` finds
  objects that are valid and partly filled: their layout is `quest_layout_words` (§2.3), under which a zero and a
  scalar are both passed over. An object with an `@id` is made before its parts are read, as now.
- **A descriptor is reserved and then filled,** and one half-filled may be reached by a collection. It must be
  valid to the collector from the moment it is reserved.
- **Plans, tables, and the buffer** are ordinary Quest data.
- **The table by address** is sound while the heap doesn't move. If evacuation (collector step 7, not taken) were
  ever taken, it would pin what the table holds, or not run during `extern`.
- **A word of unknown kind** is in a frame or a register for the length of a `fetch` and a `store`. The collector
  already scans such words ambiguously ([collector.md](collector.md) §3.3).

### 2.8. Modules

| Module | Sound | What |
|---|---|---|
| `util/dynamicTypes` | yes | §2.5 |
| `os/descriptor` | no | §2.3's externals |
| `dynamic/plans` | no | plans from descriptors, the cache, nodes from descriptors |
| `util/json` | yes | its scanner exported (§2.4) |
| `dynamic/text` | yes | the output buffer, and numbers and strings written into it |
| `dynamic/valueWriter` | no | the scan for sharing, `extern` |
| `dynamic/valueReader` | no | descriptors from nodes, `intern` |
| `lib/dynamic` | no | `new`, `be`, `copy`, `error`; `extern` and `intern` from the two above |

A directory `lib/dynamic/` beside `lib/dynamic.mod.quest` is as `questlang/syntax/parser/` is beside
`parser.mod.quest`. `lib/dynamic.wasm.mod.quest` is unchanged.

### 2.9. What It Does Not Cover

- **The interpreters** run no unsound module and keep their builtin (§5.3).
- **WebAssembly** has no addresses: no `fetch` or `store`, and nothing to hash. It keeps `runtime/wasm/dynamic`,
  and takes the shared type table once native code is finished (step 9).
- **The bootstrap's serializer** stays Python, the reference. The bootstrap must *compile* the new modules, and so
  learns §2.3's externals.
- **`dynamic.copy`** (`quest_types.c`) and the descriptor makers stay C.
- **The format.** A binary format would be faster than any text, and is another question.

## 3. Steps

Each step ends with `tools/check` passing and every existing dynamic test writing the bytes it wrote before. The C
serializer stays the one `lib/dynamic` calls until step 7; before that the new modules are imported only by their
tests.

0. **Say what is right, and test it.**
   - `util/json` with `parsingDynamic` is the specification for a document's JSON: a number is consumed whole, no
     leading zeros, no key twice. The shortest digits that read back are the specification for a real.
   - Add `tests/source/stdlib/dynamic_malformed.quest`: §1.1's documents, the review's others (`var a` beside `a`,
     a param node as a witness), a duplicate `@id`, and an `@ref` with no `@id`, each expecting `dynamic.error`.
     Add 2^-1017 and its neighbours to `dynamic_extern.quest`.
   - Add both to `tests/differential`, so that a mode that disagrees fails there.
   - Fix the C (review §2.24 and §2.25) here. The C stays in use until step 7, so the fixes are not wasted.
   - **Done when** every mode but WebAssembly passes; WebAssembly's failures, if it has them, go to
     [wasm.md](wasm.md)'s list of differences.
1. **A benchmark, and the targets.** `extern` and `intern`, on C and arm64, into [benchmarks.md](benchmarks.md):
   - a deep tree and a wide array of records, a million objects each;
   - a graph with a hundred thousand shared objects;
   - a hundred thousand small values of one type, each its own document;
   - one value of a few hundred distinct types.

   The targets (user, 2026-12-01): the first two no slower than the C; the last three at least twice as fast,
   since those are where the C's tables and the caches differ. **Any result far from these, much better or much
   worse, is reviewed with the user before the next step,** not only a miss.
2. **`util/dynamicTypes`,** moved out of `dynamicjson`, with `readTable` written from the interpreter's checks.
   - Its own tests, `tests/source/stdlib/dynamic_types.quest`, in every mode: equal types spelled as different
     graphs give one table (a recursive type unrolled once and twice, two mutually recursive types entered at
     each); a node no root reaches is left out; the numbering follows the roots' order; each of `readTable`'s
     refusals.
   - Push and cut a release, since the compiler builds against the released library.
   - Then the interpreter on it: `dynamicjson` keeps types to nodes (about 400 lines) and loses `shape`,
     `shapeKey`, `refJson`, and `canonicalTable` (about 170); `dynamicreader` loses its checks (about 150) and
     reads a `Node` where it read a JSON object.
   - **Done when** the fixed point holds, no `.qi` golden changed, and a clean build of the compiler is no slower
     by more than 1%.
3. **`os/descriptor`.** The externals of §2.3, in both compilers' tables and on every native backend, with the ABI
   bumped; and `os/value`'s `load`, `put`, and `putScalar` in line on each (§2.3), checked by reading the
   instructions of a loop over an array's words. Step 4's measurement means nothing before this. Its tests read the
   descriptors of known types and print values by them. Run under `QUEST_GC_CHECK=layouts,stress`.

   The step has the half `extern` needs: descriptors read, proxies, `isSubtype`, `convert`, and a record's
   dictionary. Descriptors made and the objects' constructors come with step 5, whose reader says what they must
   be, with their tests (each kind made, a recursive one among them, compared by what `dynamic.be` then accepts)
   and a second ABI bump.
4. **Plans and `extern`.** `dynamic/plans`, `dynamic/text`'s writing half, and `dynamic/valueWriter`.
   - Its tests call it beside the C on every value in the dynamic tests and compare the bytes, and on values a
     generator makes: types and values at random, with views, proxies, stored types, sharing, and cycles.
   - Run step 1's benchmark, and review the numbers with the user whichever way they fall. The plans' cache is part of
     this step; the tables by witness are step 6's, so the small values and the many types are reported here and judged
     there. **This is the place to stop:** if the first two come out more than 1.5 times the C's time with nothing left
     to try, the plan ends here, with steps 0 and 2 kept and the reason written into
     [optimization-experiments.md](optimization-experiments.md).
5. **`intern`.** `util/json`'s scanner exported (a library change, released first) and `dynamic/valueReader`, with no
   hold.
   - Tests: every document the tests have, step 0's malformed ones, and step 4's generator's values written and
     read back; each read also under `QUEST_GC_CHECK=stress,barriers,incremental,sites`, which is what finds a
     half-filled object or a store without its barrier.
   - A raise in the middle of a read (a malformed document a megabyte in) leaves nothing but garbage.
6. **The tables' caches** of §2.2: the table by witness and the tables by text, with no change to the runtime. Measured
   by the benchmark's small values; a cache that doesn't show there is left out.
7. **The switch.** `lib/dynamic`'s `extern` and `intern` become the Quest ones.
   - `quest_serialization.c` loses its JSON, its graph, its tables, and both walks, about 1,700 of its 2,174 lines;
     what `os/descriptor` and `dynamic.copy` stand on stays.
   - Every dynamic test in every compiled mode; the C fixed point and the arm64 one; the differential harness.
   - Measure the start of a JIT run of a program that imports `dynamic`, and the size of a compiled one, before and
     after: `lib/dynamic` imports two modules now and would import seven and `util/json`'s.
   - Release.
8. **Documents.** [dynamic.md](dynamic.md) §3, [json.md](json.md) §4's table,
   [c-representation.md](c-representation.md) where it describes the C serializer, [libraries.md](libraries.md) for
   `os/descriptor` and `util/dynamicTypes`, [collector.md](collector.md) where it lists the serializer's hold,
   [benchmarks.md](benchmarks.md).
9. **WebAssembly's type table,** only after steps 0 to 8 are finished for native code (user, 2026-12-01): §5.2's
   WebAssembly half. `runtime/wasm/dynamic` takes `util/dynamicTypes` for writing and `util/json` with `readTable`
   for reading, and loses its own canonical table and JSON (about 480 lines). Then §5 of this document goes to
   [optimization-experiments.md](optimization-experiments.md), and this file is deleted.

Steps 3, 5, and 7 change the runtime or the ABI. None before step 9 changes WebAssembly: it has its own variant of
`lib/dynamic`, and the new modules are never compiled for it.

### 3.1. Where It Stands

| Step | State |
|---|---|
| 0 | done 2026-12-01 (below) |
| 1 | measured 2026-12-01 at load, the seconds to be taken again ([benchmarks.md](benchmarks.md) §53) |
| 2 | done 2026-12-02 (below) |
| 3 | done 2026-12-02 (below), its making half moved to step 5 |
| 4 | done 2026-12-02 (below); shared at 1.5 times accepted (user) |
| 5 | done 2026-12-02 (below); records and plain 1.3 times the C's time, the collector's work, accepted (user) |
| 6 | done 2026-12-02 (below): every target met with both halves in Quest |
| 7 | done 2026-12-02 (below): the C serializer deleted whole (ABI 105) |
| 8 | done 2026-12-02: [dynamic.md](dynamic.md) §3.6 has §2 as it was built |
| 9 | not started |

**Step 0.** `tests/source/stdlib/dynamic_malformed.quest` (22 documents from standard input) and
`tests/differential/dynamic_malformed.quest` (30 documents and 9 reals, each from a file of its own) agree in all twelve
modes, WebAssembly among them, so `tests/differential/known.txt` has no line for either. What was fixed:

- **The C** takes a document's text whole from the reader before it parses any (`quest_json_take`, the scan
  `util/json`'s `read` makes), so a document refused for any reason leaves the reader just after it. It had left it
  in the middle after `-01.5`, and every later read from that reader was out of step. A number must be one JSON
  number whole. An abstract type that is its own representation is refused where a value is read at it. A witness
  that is a param node is the enclosing auto value's witness, not its own. Reals are written by
  `quest_format_real`, `conv.real`'s.
- **WebAssembly's `readNumber`** refuses what is not one number, once the document has been read to its end. It
  read the same seven documents the C did, as 1, 12, 1, 1.5, 1.0, 1.0, and -1.5.

**One difference is left.** A table whose array's element is an abstract type that is its own representation, with the
value `[]`, is refused by the interpreters, which make the array's type, and read by compiled code and WebAssembly,
which never read a value at the element. Step 5's reader refuses it, by following each abstract node a root
reaches when it makes the descriptors, and its test has the document.

**Step 1.** The C is far slower than the targets assumed on three workloads: a million records take 40 s to write (a
table of 1,024 buckets that never grows), a `Real` costs about 100,000 instructions to write, and 100,000 shared objects
take 26 s to read (a list of ids searched from its start). The targets stay as written (user, 2026-12-01): the question
is whether the serializer in Quest is at least as good as the C. `plain`, records with no `Real`, was added to the
workloads, and is judged as `records` is.

**Step 2.** `util/dynamicTypes` is in the library (`c8b11a5f`, released) and the interpreter is on it (`a7a3588a`,
released): `values/dynamicJson` is 157 lines shorter and `values/dynamicReader` builds types and values from nodes. The
fixed point holds and no `.qi` golden changed. The release with the port compiles the compiler in 656.8 G instructions
against 659.8 G for the one before it, 0.45% fewer, with five commits of other work between them. Two things were found
on the way:

- **Step 0's test from standard input failed on WebAssembly,** and had since it was pushed: malformed JSON stopped that
  reader in the middle of a document, and each later read began inside the one before. The differential test gives each
  document a file and could not see it, and the suite that runs the other on WebAssembly was skipped for step 0.
  WebAssembly's `intern` now takes a document whole before it parses any (`389a2d13`), as the C does.
- **The WebAssembly backend can't import a function a module exports as another module's** (`let isBuiltinName =
  dt.isBuiltinName`). The interpreter's six are functions that call the library's; the fault is in
  [tasklist.md](tasklist.md).

**Step 3.** `os/descriptor` reads descriptors, proxies, and views (ABI 103), and `os/value` has `load`, `put`, and
`putScalar`. `tests/source/stdlib/os_descriptor.quest` describes a type of every kind and prints values of each by their
descriptors alone, on both compilers and every native backend, and under `QUEST_GC_CHECK=layouts,stress`. Three things
were not as the plan had them:

- **Nothing of `os/value` was in line in a module that imports it,** the new words no more than `fetch`: each call went
  to the module's wrapper, and `new` and `be` to two more. An importer had a module's external type as that type by
  its name, and as an opaque word in the types of the module's values, and a call with a word held so is never made
  direct. The types of the values now have the external type too (the self-hosted compiler's
  `createModuleExportScope`), which makes every library external on `process.T`, `code.Region`, and `raised.T` a
  direct call as well; and the SSA makes `new` and `be` of a one-word value the word. A loop that sums an array's
  words is then a load and an add on arm64, and one that fills it a store. The C backend calls `quest_value_load`
  and `quest_value_put_scalar`, which are inline, and still reaches `new` and `be` through the wrappers: its numbers
  in step 4 will carry two calls a word unless its printer learns the same.
- **`fetch` and `store` keep their checks** (§2.3), and the unchecked words are new names.
- **The two compilers describe a type parameter's argument differently** inside generic code: the bootstrap as stored
  (in the parameter's bound, where it has one), the self-hosted compiler as the type itself where it knows it. Both are
  right, and a walk reads the same value by either; a plan's maker must take both.

**Step 4.** `dynamic/plans`, `dynamic/text`, and `dynamic/valueWriter` are in the library, and nothing calls them
but their tests and the benchmark. The writer is `valueWriter` and the reader will be `valueReader`: a module of
`lib/dynamic/` named `writer` is found in place of the library's `writer` by its neighbours. The numbers are in
[benchmarks.md](benchmarks.md) §54: no workload is slower than the C, the large values meet their target, and shared
is 1.5 times faster where 2 was asked, a `Real`'s digits being most of its time in either writer.

- **Its tests.** Every test that has a dynamic value in it (59 programs) gives its golden output with `lib/dynamic`'s
  `extern` made the writer's, by a copy of the module found before the library's, which is how the benchmark times it
  too. `tests/source/stdlib/dynamic_value_writer.quest` writes the values only a program's own types make (views,
  proxies, generic code's stored values, the library's abstract types, bounded and nested auto values, cycles, the
  values refused) by both writers and compares the bytes; `dynamic_value_writer_random.quest` generates 1,000
  documents of random types and values, with objects shared at their types and at supertypes, has `dynamic.intern`
  read them, and compares the two writers' documents of each of the 777 it reads.
- **The C refused a value it should write,** which the first of those found: generic code that gives its own type
  parameter to an abstract type operator (`dynamic.new(:maybe.T(A) ...)` in a function not specialized) makes a
  stored descriptor of a stored descriptor, and `quest_unstore` took off one. It takes off all of them now.
- **`sb.int` writes a negative number with `~`,** Quest's sign and not JSON's, which no test with the writer in
  `extern`'s place had in it; `text.int` writes the sign itself.
- **The walk recurses,** as the C's does, and a value nested deep enough ends the program as it does in C. §2.6's loop
  over a last part is not made.
- **The C backend's two calls a word** (step 3) do not show: its instructions are fewer than arm64's on tree,
  records, and shared, and within 6% of them on the others.

Three things every reader did alike were found and decided (user, 2026-12-02): an integer past an `Int`'s range is
refused, a tuple type or an auto type that names a component twice is refused, and a document nested deep enough
still ends a compiled program with `runtime.stackOverflow`. Every reader was changed to the first two before step 5.

**Step 5.** `dynamic/valueReader` is in the library (ABI 104), with `os/descriptor`'s making half and the objects'
constructors, and nothing calls it but its tests and the benchmark. The numbers are in
[benchmarks.md](benchmarks.md) §55: against the C, `intern` is level on tree and 35 times fewer instructions on
shared, and takes 1.3 times the C's time on records and plain, 1.55 on small, and 2.3 on types. The first two are
the collector, which the C holds off for the whole of a read and so never pays for in the benchmark; with no
collector the reader is 12% to 19% fewer instructions than the C on all three large values. The user accepted
that (2026-12-02): the hold is one of §1.1's faults. small and types are a type table made for each document, and
are judged at step 6.

- **Its tests.** `tests/source/stdlib/dynamic_value_reader.quest` reads about 170 documents by both readers and
  compares the values or the refusals: every kind of type and value, sharing and cycles, members in any order,
  whitespace, and each malformed document of step 0. `dynamic_value_writer_random.quest` has both read each of its
  generated documents, and each again with whitespace between its tokens and with every object's members
  reversed. Both run under both compilers and each native backend, and under
  `QUEST_GC_CHECK=stress,barriers,incremental,sites` and `layouts,stress`.
- **A record is read by its plan's labels in their order,** which is how every writer writes one; a record written
  another way is read by finding its members. An object whose `"@id"` is not its first member can be referred to
  by an `"@ref"` that comes before the id in the text, so a value whose first reading is refused is read once
  more, with those objects found first and read by their members. A document no writer makes costs two readings
  to refuse.
- **An array with no `"@id"` grows as it is read,** and is copied once to its length; one with an `"@id"` must
  exist before its elements are read, since an element may refer to it, so its elements are counted first.
- **An abstract type that is its own representation** is refused when a type a value is read at reaches it,
  whether or not a value is read at it, as the interpreters refuse it: step 0's one difference, which the C keeps
  until step 7 deletes it.
- **The C's strings refuse a raw control character,** as every other reader did; the generator found it.
- **`json.take` keeps its text in pieces,** not a string builder, and asks a reader for its end only where a
  number may end: it was a third of a read's time before, and is now what the C's scan costs. The C's scan in its
  place was tried and was no faster.

**Step 6.** Both caches of §2.2 are in, and the numbers are in [benchmarks.md](benchmarks.md) §56, the writer and the
reader in Quest together against the C's two: small is written 6 times faster and read 4 times, types 6 and 2.2,
and tree, records, and plain are read 1.2 to 1.4 times faster than the C reads them, where step 5 had records and
plain slower. Every target is met but shared's writing, at 1.55 times, which the user accepted at step 4.

- **A table by witness** is a string in the witness's plan (`opening`): the document's text up to its value. It
  is kept when the first walk meets no auto value, since the table is then the witness's type's alone, whatever
  the type; a value with an auto value in it has its table made as before. It lasts as long as the plan does.
- **Tables by text** are the last 8 a reader read, each with its nodes and its descriptors, the oldest replaced.
  The descriptors' plans are in `plans`' cache by their addresses, as any descriptor's are, and not kept apart as
  §2.2 has it: the tables kept are few, so their descriptors do not crowd the program's out. A reader of documents
  of more than 8 types in turn makes each one's descriptors again, and fills the plans' cache as it did.
- **A table with an abstract type keeps its nodes and not its descriptors,** which are made again for each
  document. §2.2 would empty the caches when an abstract type is registered, and the runtime has no way to say
  one was without a change to it; a descriptor made of a table has the document's representation only until a
  module registers the type, so one kept across a module's loading could be stale. Such a table saves its parsing
  and its checks, and no more. The writer's table needs no such care: its plan is of the program's own descriptor.
- **The table read last is passed over by one comparison** of its text with the document's, in place of a scan
  of the document's, and so is each key the reader expects (`stringOp.equalSub`).
- **A reading makes its table of ids and its second pass's table only when it needs them,** and finds a
  document's four members without a vector of them.
- **`intern`'s instructions depend on which writer ran before it** in the benchmark's process, by the heap it
  leaves: the reader after the C's writer takes 10,913 instructions a record on records, and after the writer in
  Quest 7,966. §55's figures are after the C's writer, and step 7's configuration is the other.

**Step 7.** `lib/dynamic`'s `extern` and `intern` are `valueWriter.extern` and `valueReader.intern` (ABI 105), and
`runtime/quest_serialization.c` and its header are deleted whole, 2,252 lines and not the 1,700 this plan counted:
`os/descriptor`'s C went into `quest_code.c` at steps 3 and 5 and `dynamic.copy` was never in the file, so nothing
stood on what was left. [benchmarks.md](benchmarks.md) §57 has what a program that imports `dynamic` costs.

- **The interpreters supply `dynamic/valueWriter` and `dynamic/valueReader` themselves.** Both load a module's
  imports when they load it, and refuse `os/descriptor` by name, so `lib/dynamic` importing the two would have
  ended every interpreted program that imports `dynamic`. An import of either is given a record of builtins over
  the interpreter's own writer and reader (`builtin_module`, `builtins.builtinModule`), and the builtins by the C's
  symbols are gone. A variant of `lib/dynamic` would not do: variants are a backend's, and the bootstrap has none.
- **A reader or writer that is closed or fails is `dynamic.error`,** as the C had it; the modules had let
  `reader.error` through, which `tests/source/language/dynamic_runtime_ports.quest` found.
- **The tests that compared the two implementations** compare what is left to compare. `dynamic_value_writer`
  has `dynamic.extern` to a file against the writer's string, and `dynamic_value_reader` `dynamic.intern` from a
  file against the reader's of the string. `dynamic_value_writer_random` reads each generated document, writes
  it, reads what it wrote, and reads the document respelled two ways, and prints a digest of all 787 documents
  written: 776 are read and 11 refused, which is what the C and the reader in Quest agreed on at step 6, the two
  the C alone read (§3.1, step 0's difference) now refused.
- **The interpreters refuse 43 of those documents that compiled code reads,** and both give one digest. The ones
  looked at are [dynamic.md](dynamic.md) §3.5's difference, an abstract type's name with a representation other
  than an earlier document's, and a table with a param node that nothing refers to, which the interpreters check
  and compiled code never reaches. The test does not run interpreted.
- **`benchmarks/dynamic/run.py`** has no `--writer` and `--reader`: there is one of each.

## 4. Risks

- **Speed is a guess.** The design removes work the C does, but Quest's loops over words may not match C's. Step 1
  sets the bar and step 4 is early enough to stop.
- **Collections in the middle of `intern`** have never happened. §2.7 and step 5's checks are for that.
- **The compiler trusts types that unsound code can get wrong.** Unsound Quest is no worse in kind than C, and
  there is less of it: the walks use two unsound operations where the C is unsound in every line. But a C frame is
  scanned ambiguously whatever the C takes a word for, and a Quest frame's map says which words are pointers. A
  word of unknown kind given a pointer's type is followed by the collector as one. So such a word stays a
  `value.T` until a plan says what it is, and step 5's collector checks are run over the walks.
- **It is new code** replacing code that has been read and has run for a long time.
- **Every program that imports `dynamic` grows,** and under the JIT compiles more at its start. Step 7 measures
  it.
- **The bootstrap** has to compile unsound modules with new externals, on its C backend alone.

## 5. Alternatives Not Chosen

### 5.1. A Port of the C over a Reflection Interface

This document's first form. An unsound interface, `runtime/reflect`, of about fifty operations: reading and making
descriptors (`kind`, `part`, `newDesc`, `setPart`, `instantiate`), reading and making values of unknown kind
(`field`, `element`, `caseOf`, `newRecord`, `setSlot`, `newVariant`), and identity (`same`, `identityHash`).
WebAssembly would implement it over `wasm/core`, native targets over C externals, and `runtime/wasm/dynamic`, moved
out and renamed, would run on both. Its argument was that this had been done once, on WebAssembly, so only the
interface was missing.

Not chosen, for what a review of it found:

1. **WebAssembly's serializer is not written to an interface.** It reads `Desc` as a tuple on 116 lines; its
   reader makes an object *from* an `Array(Any)` and fills that same array with plain stores; and `recPayload`,
   `recDict`, `dictIndex`, `unproxy`, and `storedField` are in its body. Moving it onto the interface rewrites its
   whole value layer.
2. **`identityHash` has nothing under it on WebAssembly,** where a reference has no address. The serializer there
   searches linearly for shared objects, descriptors, and ids.
3. **It kept the C's shape.** A read of a descriptor or a slot at every value, each now a call where the C reads
   in line; a tree of the document; nothing kept between calls. It could only be slower than the C.
4. **It didn't say that the hold goes,** which is the change the collector notices (§2.7).
5. **"Every step writes the same bytes" could not hold,** since the implementations disagree about malformed
   documents (§1.1), and its last step had no number for "close enough".

What this plan takes from it: the serializer in Quest, and the list of what native code must allow.

### 5.2. One Type Table, and Nothing Else

Share `util/dynamicTypes` (§2.5) between the interpreter and WebAssembly, move WebAssembly's reading onto
`util/json`, and leave the C alone, or have it call a Quest closure for the canonical table in the middle of
`extern` (a function value is a `QClosure *`, and C can call one, though none in the runtime does).

Not chosen as the plan, since it leaves every item of §1.1 but the first table's row. Its first half is step 2.
Its WebAssembly half is step 9, held until native code is finished:

- **Writing:** `addNode` fills the library's `Node`, and `sameShape`, `classOf`, `visit`, `canonicalize`,
  `writeRef`, and `writeTable` go (about 190 lines), with a quadratic table gone with them.
- **Reading:** `intern` reads with `json.read(rd parsingDynamic)`, the module's own JSON goes (about 290 lines),
  and `readTypes` makes descriptors from `readTable`'s nodes. This is what would make WebAssembly refuse `1-2`.

### 5.3. The Interpreters on the Same Serializer

One serializer for the self-hosted interpreter and compiled code. For it: one of everything, and the same answer
in every mode. Not chosen:

- **Making types doesn't fit one interface.** Descriptors are reserved and then filled, so a recursive type is a
  cycle in memory. The interpreter's reader builds `types/model` terms, where recursion is a binder.
- **Values differ in kind.** The interpreter's say what they are; compiled code's are words read by plans of
  offsets, which mean nothing to `values/model`.
- **Two value models in one program.** The self-hosted compiler is compiled code, so its binary would hold both.
  The library's variants choose a module's implementation by target, not by who imports it, so the serializer
  would take its operations as a record of functions, and every slot read would be an indirect call.
- **`.qi` files ride on the interpreter's.** A fault in a shared serializer would break building the compiler.
- **The bootstrap keeps Python** either way.
- **Less cross-checking.** Independent implementations hold each other to the format. That is what found §1.1's
  first item.
- **Neither interpreter runs an unsound module,** so `dynamic` stays a builtin there whatever is shared.

The interpreter does share the type table (step 2), which is the part that has no value model in it.

### 5.4. Repairing the C

Give `QPtrTable` buckets that grow, hash `quest_tg_ref`'s and `quest_tg_canonicalize`'s searches and the ids, and
fix the review's faults. Perhaps 150 lines, no new interface, no risk to the collector.

Not chosen as the whole answer: it leaves the type's work at every value, the tree, the hold, nothing kept between
calls, and 2,174 lines of C reading untrusted text. Its last item is step 0 all the same, and if step 4 stops the
plan, this is what is done instead.

### 5.5. Plans as Closures, or as Generated Code

- **Closures:** a Quest function a type, built by combinators from its parts'. An indirect call a child where data
  has a load and a branch; a function a walk, so three a type; a cell to tie a recursive type's knot. Neither is
  clearly faster, and data is simpler.
- **Generated code:** the compiler emits a writer and a reader for each type. Faster in kind, with offsets as
  constants. But a dynamic value's type is known where it was packed and not where `extern` is called, and a type
  from a document has no generated code at all, so plans would remain as the fallback. A compiler feature, worth
  considering only if step 4's measurement shows the branch.

### 5.6. Reading at an Expected Type

`internAs(:A rd)`: the compiler generates a reader for `A`, the document's table is checked against `A`'s nodes,
and the value is built by ordinary constructors. No unsound code, no plan, and the fastest of all.

Not chosen, since it changes what reading means. `intern` gives a value of the document's own type, which may have
fields `A` doesn't, and `dynamic.be(:A …)` views it at `A` with those fields still there. Read at `A`, they are
dropped. It could be added beside `intern` later.
