# Manifest definitions plan

An interface's manifest type (`Def X = A`) and manifest kind (`DEF U = K`) are
not obligations on the module that implements it. *Typeful Programming* §7.2
says they "could be expanded at all their points of use". This plan has the
module see them without repeating them, in both compilers. It then removes
the repeats from the tree and makes a repeat an error.

## 1. What is wrong today

These were confirmed in both `./quest` and `./questboot`. The test programs
are in the scratchpad, under `defs/`.

1. **Conformance requires every manifest `Def`.** `checkConformance`
   (questlang/modules/elaboration.mod.quest; the bootstrap's
   modules/elaboration.py) walks every type of the interface. It fails with
   "does not implement required type" when the module has no type of that
   name, even when the interface defines it. (`defs/one`)
2. **A module can't see its interface's `Def`s or `DEF`s by name.** Its scope
   is `e.baseScope` plus its imports, so `Point` is undefined. `Plain_Point`
   already works, because interfaces are registered for the whole session.
   (`defs/four`)
3. **A `Def` that mentions an abstract type of its interface can't be
   implemented at all.** Take `T::TYPE` and `Def Pair = Tuple a: T b: T end`.
   The module's `Let Pair = Tuple a: T b: T end` is rejected as "defines
   manifest type 'Pair' incompatibly". The manifest comparison doesn't
   substitute the module's `T` for the interface's. (`defs/two`)
4. **The same gap is in the export scope.** `createModuleExportScope` gives a
   manifest `Def` a fresh symbol, but keeps its definition as written. So
   outside the module, `Pair` would mention the interface's `T` rather than
   the opaque `m.T`. The values' types are substituted only for abstract
   types, so a value of type `Pair` would be wrong too. This is latent, since
   item 3 stops any such interface from compiling.
5. **`DEF` kinds are not checked.** A module's `DEF K` that differs from its
   interface's is accepted silently. Only value signatures that use it catch
   the mismatch.

The tree's numbers, from a text scan:

- lib/ and questlang/ have 519 manifest `Def` members, counting each member
  of an `and` group, in 114 modules. Every one is repeated in its module.
- tests/ has 21 manifest `Def`s in 13 modules and 2 `DEF` kinds, all
  repeated.
- No interface has a `Def` that mentions one of its own abstract types (item
  3), and none in lib/ or questlang/ has a `DEF`.

## 2. Decisions (the owner's, 2026-11-28)

- **Names:** both forms work. Inside `module m : I`, `I`'s manifest `Foo` and
  `K` are visible by name, and `I_Foo` and `I_K` mean the same thing.
- **Repeats:** a module's type or kind that repeats an interface's manifest
  one is allowed if it is equal, and an error if not. This lasts until the
  cleanup (step 8). After it, any repeat is an error (step 9).
- **Abstract types in a `Def`:** fully supported. Inside the module, `Pair`
  means `Tuple a: T b: T end` with the module's own `T`. Outside, it means the
  same with the opaque `m.T`.
- **Cleanup:** the plan's last steps, after a release with the fix. The
  release compiler builds stage 1 from questlang/, so questlang/ can't drop
  its repeats until a release accepts that.

## 3. Design

**One substitution per view.** An interface's types are symbols with ids, and
a manifest definition refers to the interface's other types by id. Each place
that sees the interface in another context builds one substitution, from the
interface's ids to that context's:

| Where | An abstract `T` becomes | A manifest `Foo` becomes |
|---|---|---|
| Inside the module (new) | a pending symbol, defined when the module defines `T` | a copy, its definition substituted |
| Conformance | the module's `T` | the module's own `Foo`, if it repeats it, else the copy |
| The export scope | the opaque `m.T` | the export's fresh symbol, its definition substituted |

The ids are allocated for every type before any definition is substituted. So
a `Def` that mentions an earlier or later `Def`, or a `Def Rec ... and ...`
group, maps every reference. Kinds are substituted the same way, with
`substituteInKind`. A first step confirms that `model.substitute` replaces a
reference to a manifest type's id. If a manifest type is referred to by its
own id and its definition is looked up, the substitution must map that id.

**The module's view.** `elaborateModule` makes a scope between
`e.baseScope` and the module's internal scope. It holds a copy of each
manifest `Def` and `DEF` of the interface, substituted as above, so the
module's bindings see `Foo` and `K` and can shadow them.

For each abstract `T`, it makes a pending symbol with a fresh id and no
definition. The pending symbol is not declared by name: `T` stays undefined
until the module defines it, as now. The body is elaborated binding by
binding. After each binding, any type it declared with the name of a pending
abstract type supplies that symbol's definition (`symbols.defineType`), as the
module's own `T`. So a use of `Pair` after `Let T = Int` sees `Tuple a: Int b:
Int end`, and one before it is an error, which is ordinary scoping.

**`I_Foo` inside the module.** `I_Foo` already resolves through the
session's interfaces, to the interface's own symbol. Inside `module m : I` it
must resolve to the copy instead, or `I_Pair` would mention the interface's
`T`. The elaborator's lookup for a manifest name checks whether `I` is the
module's own interface and, if so, uses the module's view. This applies to
both `typeManifest` and `kindManifest`.

**Conformance.** A manifest `Def` the module doesn't define is satisfied. One
it does define must equal the interface's, compared under the conformance
substitution, which fixes item 3. A `DEF` the module defines must be the same
kind (subkind both ways), compared under the same substitution, which fixes
item 5. Abstract types and values are checked as now.

**The export scope.** `createModuleExportScope` substitutes the manifest
definitions as well as the values' types, which fixes item 4. It gets no
kinds (§5).

**The `.qi` gains the interface's kinds (found in step 3, ABI 95).** A `.qi`
recorded no `DEF` kinds, so a module or client that reads its interface
through the `.qi` (the JIT, separate compilation) couldn't name `K` or `I_K`
at all. Each `.qi` now has `kinds: Array(Record kind: String name: String
end)`, holding the kinds the interface itself defines. The `.int.h` and the
`.qm` are unchanged.

**As built, the copies are deferred, not pending types.** The design above
first had pending symbols, defined later by id. The backends have no kind or
type environment, so they saw a pending type as abstract: `p.a + p.b` was
boxed, and the JIT rejected the SSA. Instead, a copy that mentions abstract
types is declared only once the module has defined all of them, with the
module's own `T` substituted in as an alias reference. That alias reference
matches how the module's own uses of `T` refer to it, and so how its
representation is matched with the exported `m.T`. Using `Pair` before `Let
T` is "Undefined type 'Pair'", with a help note.

**Found and left out of this plan:**
- An array whose elements mention an abstract type, such as `Array(Tuple a: T
  b: T end)`, can't cross a module boundary in the JIT or `quest compile`
  ("converting a value of type Array(...) to Array(... m.T ...)"). This holds
  with no manifest types at all.
- The language server's go-to-definition finds nothing for an interface's
  manifest name used in a module that doesn't repeat it, since the view's
  copies have no declaration site. Linking them to the interface's
  declaration needs the module's interface unit in the navigation index.

## 4. Steps

Both compilers change in each step, per the two-compilers policy. Each step
runs its own tests, the questlang unit tests and the arm64 fixed point. The C
fixed point, with bootstrap stage 1, runs once at the end (step 7).

1. **Tests first.** They should fail before the fix. A module test set
   (interface, module, client) under tests/source/modules covers:
   - a manifest `Def` the module omits and uses by name and as `I_Foo`;
   - a `Def Rec ... and ...` group, omitted;
   - a `Def` mentioning an abstract `T` (`Pair`), omitted, and another
     repeated;
   - a `Def` mentioning another `Def`;
   - a `DEF` kind, omitted, including `POWER` of a `Def`;
   - a client that uses `Pair` with `m.T`.

   Every test runs single-file, separately compiled (the `.qi`), and whole
   program, through every backend: interpreter, JIT, c, ssac, arm64, wasm and
   the bootstrap. Error tests cover:
   - an unequal repeated `Def`;
   - an unequal repeated `DEF`;
   - a use of `Pair` before the module defines `T`.
2. **Substitution in conformance and the export scope** (items 3 to 5). Get
   the id-mapping and the two-pass allocation right here first, where the
   behaviour is easiest to observe.
3. **The module's view and `I_Foo`** (items 1 and 2). The scope of copies, the
   pending abstract symbols, and the lookup for `I_Foo`.
4. **The bootstrap**, mirroring steps 2 and 3 in modules/elaboration.py and
   the manifest lookup in elaborate_types.py.
5. **Tooling.** Check that the language server's go-to-definition from a use
   of `Foo` in a module reaches the interface's `Def`. Check that the
   formatter and `quest fmt --check` need no change.
6. **Docs.** docs/modules.md says manifest definitions belong to the interface
   and need not be repeated. docs/type-system.md §3.1 says the same of `DEF`
   kinds.
7. **Check, push and release.** Run tools/check in full: this changes how
   every module is elaborated. Run the C fixed point. Then push and
   tools/release --publish.
8. **Cleanup**, after the release. A script removes, from every module in
   lib/, questlang/ and tests/, each type or kind binding that repeats its
   interface's manifest one. Each removal is verified by building. Then run
   tools/check and push.

   Removing the repeats from lib/ changes the library's sources, so the
   release order is lib, release, compiler, as in earlier plans. If a removed
   repeat leaves a module's own comment or export layout odd, the removal is
   fixed by hand.
9. **Repeats become an error.** A module's binding of a name its interface
   defines manifestly is rejected, in both compilers, with "'Foo' is defined
   by interface 'I'; the module need not define it". Update the error tests,
   run tools/check, push and release.

## 5. Settled points

- **Clients and kinds (the owner, 2026-11-28).** Code outside a module can't
  name its interface's kinds through the module. It uses the interface:
  `I_K`, or `K` after importing the interface. So the export scope gets no
  kinds.
- **The REPL (the owner).** Redefining an interface gets the REPL's default
  behaviour, as for the changed types of functions. A user who updates the
  interface then redefines the module, and the module's view is rebuilt
  then. Nothing special is needed.
- **Code generation (checked 2026-11-28).** Nothing depends on a module's own
  `Let Foo`, and nothing should (the owner).
  - Both compilers lower a type binding to nothing but the REPL's echo text
    (`letType` in questlang/ir/lower; `TypedLetType` in the bootstrap's
    ir/lower.py).
  - Both interpreters give it `ok`.
  - The C header comes from the interface's declaration and scope
    (build/interfaceheaders), not the module's.

  Step 1's tests still compile an omitting module through every backend, to
  confirm it.
