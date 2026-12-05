# Shared Payloads

A plan, not yet started (2026-12-04), to follow [depth-guard-plan.md](depth-guard-plan.md). It makes `dynamic.extern`
and `dynamic.intern` keep the sharing of an option value and of an auto value that a program can store to, and so
write one that holds itself. It changes the format of [dynamic.md](dynamic.md) §2, with the version left at 1.

## 1. Today

The writers enter a record, a tuple and an array in their table of objects met, write one reached twice with an
`"@id"`, and refer to it after with `"@ref"`. An option value and an auto value are objects too, and are not entered
([questlang-review.md](questlang-review.md) §3). Tried on 2026-12-04, in the JIT, a compiled program and both
interpreters:

- **Sharing is lost.** One `cons` cell with a `var head`, held twice by a tuple, is written in full twice and read
  as two cells. Before, a store through one reference is seen through the other; after `extern` and `intern`, it is
  not. Nothing is raised. The same with a tuple for the cell is read shared.
- **A cell that holds itself** (`cons` with a `var next` that is the cell) has nothing to end the walk, which runs
  out of stack; in compiled code that ends the process ([exceptions.md](exceptions.md) §6). Once the depth guard is
  in, it raises `dynamic.error`, and is still not written.

What cannot make either:

- **A payload with no `var`.** No program can tell two copies of it from one, and it cannot hold itself: `let rec`
  refuses a value that refers to itself outside a function ("Recursive value 'l' cannot be evaluated during its own
  definition"), and a function is not externable. A cycle through such a payload passes through a slot that can be
  stored to somewhere else, which is in an object that is entered.
- **A variant.** A compiled variant is its tag and its value, two words with no location of its own
  ([extensions.md](extensions.md), "A variant is its case and its value"), and no form was found that stores to a
  variant's `var` case: a case's binder is immutable, and `v!a := k` is refused ("Assignment target must be a
  mutable variable or field"). A payload that is a tuple or a record is entered as one. So variants stay as they
  are, which the review's item had otherwise. If a store to a `var` case exists or is added, a variant with one
  joins the rule below, with `{"@id": n, "<tag>": value}`.

## 2. The Format

Decided with the user on 2026-12-04: only what holds a `var` is entered; the forms below; the version stays
`"quest": 1`.

### 2.1. What Is Entered

- **An option value of a case that has a `var` component.** The rule is the case's and not the type's: in
  `Option nil cons with var head: Int tail: L end end` a `cons` is entered and a `nil`, which is a bare tag, is not;
  a case of the same type with no `var` among its components is not.
- **An auto value whose type has a `var` component.** `Dynamic.T` has none and is never entered.

A type table already says which these are (`"var head"` among a case's or an auto type's components), so a reader
knows from the type where an `"@id"` may be.

### 2.2. The Forms

An entered value reached once is written as it is today. One reached more than once is written in full where it is
first reached, with an identifier, and as `{"@ref": n}` after, in the same numbering as records, tuples and arrays
(§2.5: from 1, in the order the writer first reaches the shared objects):

| Value | Reached once | Shared, the first time |
|---|---|---|
| option, a case with a `var` | `{"cons": [1, "nil"]}` | `{"@id": 3, "cons": [1, "nil"]}` |
| auto value with a `var` | `{"@type": T, "@value": [...]}` | `{"@id": 3, "@type": T, "@value": [...]}` |

No case's name begins with `@`, so the `"@id"` cannot be taken for a tag. Writers put `"@id"` first; readers take it
anywhere among the members, as they take a record's.

A value that holds itself is then written once:

    {"@id": 1, "cons": [1, {"@ref": 1}]}

### 2.3. What Readers Refuse

- **An `"@id"` on an option's case with no `var`, on an auto value with none, or on a variant.** No writer writes
  one, and refusing it keeps one document for one value, which the tests of a document read and written again as
  itself rest on.
- **An `"@ref"` to an object whose type is not a subtype of the type it is read at,** as for a record or a tuple
  today.

### 2.4. Who Can Read What

- **A new reader reads every document written before.**
- **A reader from before refuses a document with one of the new `"@id"`s,** with `dynamic.error`: it takes
  `"@id"` for a case that the type does not have. Such a document is of a value that today is written with its
  sharing lost, or cannot be written at all.
- **A document that today's writers write changes** only where an entered value is reached more than once. Where it
  does, the identifiers after it in the document move up by one.
- **`.qi` files** are written by the interpreter's writer; whether the compiler's own types put an entered
  value in one twice is checked in step 0. If any does, the `.qi` format's version moves with the ABI's, as it does
  for any change to what a `.qi` holds.

## 3. In Each Implementation

Four writers and four readers: compiled code's (`lib/dynamic/`), the self-hosted interpreter's
(`questlang/values/`), the bootstrap's (`bootstrap/python/quest/values/`), and WebAssembly's runtime's
(`runtime/wasm/dynamic`).

- **A plan says which cases are entered** (compiled code): a flag for each case of an option's plan, and one for an
  auto type's, made with the plan. A value of a case not flagged is scanned and written as it is today, with no
  lookup, so a list of immutable cells costs what it does now.
- **The scan** enters a flagged value by its address and goes into its components only the first time, which is
  what ends a cycle.
- **A proxy is entered as the object it views.** An option held at a supertype whose tags are numbered otherwise is
  a tagged pointer to a view (`descriptor.isProxy`, `unproxy`); the scan and the writer take the original's address,
  as they do for a tuple's proxy.
- **The reader** makes the object when it meets the `"@id"`, before it reads the components, so that an `"@ref"`
  inside resolves; and gives an `"@ref"` read at another type the object converted (`descriptor.convert`), as it
  does a tuple's. For an auto value the object is made once the witness is read, which the `"@type"` before the
  `"@value"` allows.
- **The interpreters** enter by the value's identity, as they do a record's; WebAssembly's runtime by reference,
  in its list of objects met.
- **Echo** is not changed: it cuts such a cycle already, in every mode.

**Which type an object is written at.** A shared object is written at the type of the place it is first reached,
and referred to from places of other types. For records and tuples the readers ask that the first type be a subtype
of each later one. What a writer does when the first place is the supertype, and whether an option's proxy can be
read back the other way, is not known for options, and step 0 has a test for each order before anything is built.

## 4. Steps

Each step is committed with its tests passing. Compiled code's goldens are the self-hosted compiler's and the
bootstrap's separately; a golden that several implementations share is updated with one and checked with the others.

0. **Tests of today's behaviour,** written to expect the new one and pending until their step:
   - a `var` cell held twice, stored to through one reference after it is read, in every mode;
   - a cell that holds itself, and a ring of three, written, read, and written again as the same bytes;
   - an auto value with a `var` component held twice;
   - a cell reached first at its own type and then at a supertype, and in the other order;
   - a document with an `"@id"` on each thing that may not have one;
   - documents from today's writers, kept as files, which must go on being read;
   - a count of the entered values reached twice in the tree's `.qi` files (§2.4).
1. **The format,** in `dynamic.md` §2.4 and §2.5, as §2 here.
2. **The bootstrap's writer and reader,** which are the shortest, and fix the documents every other implementation
   is checked against.
3. **The self-hosted interpreter's** (`questlang/values/dynamicwriter`, `dynamicreader`).
4. **Compiled code's:** the plans' flags, `valuewriter`, `valuereader`. `benchmarks/dynamic/run.py` before and
   after: no workload there has a `var` payload, so the bar is no change beyond the 1% of the benchmarks' own
   variation; and a workload of `var` cells is added, to say what an entry costs.
5. **WebAssembly's runtime.**
6. **`dynamic_value_writer_random`:** its generator makes `var` components and shares objects, so it shares entered
   values too, and its counts and digest move. `tools/differential -k dynamic` in all twelve modes.
7. **The documents:** `dynamic.md` §2.5's paragraph on sharing that is not kept goes, §3.1, §3.2 and §3.6 say what
   is entered; `questlang-review.md` §3's item goes; `libraries.md` where it describes the plans. This plan is then
   deleted.

## 5. Open

- **Variants** (§1): left out on the finding that nothing stores to a `var` case.
- **The type a shared object is written at** (§3), for step 0.
- **The cost of an entry** in compiled code is one probe of the table by address for each entered value, in the scan
  and again in the writer. It is not measured.
