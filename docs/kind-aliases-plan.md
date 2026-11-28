# Kind aliases plan

A kind definition, `DEF K = Kind`, should be a transparent abbreviation:
TypefulProgramming.md says manifest kinds "could be expanded at all their
points of use". Both compilers instead elaborate a use of `K` to a kind
variable (`kindVar` in questlang, `QKindVar` in the bootstrap). Only a few
places look through it. This plan makes `elaborateKind` expand the
definition, so that a kind variable never leaves elaboration.

## 1. The bugs

Two confirmed failures, each the same in `./quest` and `./questboot`.

**A power alias is treated as `TYPE`.** For example:

```
DEF Named = POWER(Tuple name: String end)
let getName(A::Named x: A): String = x.name
```

This fails with "Cannot select field 'name' from non-record/tuple type 'A'".
`let f(A::Named x: A): Tuple name: String end = x` fails too, with "synthesized
type 'A' is not a subtype". Writing `A::POWER(Tuple name: String end)` instead
works.

The sites that test a kind for `kindPower` look at the form directly. Among
them are `kinds.boundedVariable`, `model.powerBoundOf`, `reduce`,
`subtyping.prove` and `checks`. The passes that run without a kind
environment do the same: `repr/shapes`, `repr/staticdata`, `repr/digests`,
`ir/lower`, `ir/thunks`, `ir/describe` and `modules/abstracttypes`. Only
`subtyping.isSubkindIn`, `checks` and `kinds.evaluateKind` call
`evaluateKindLazily` first.

**An alias in an interface is written to the `.qi` file as `TYPE`.** This one
is live today, for `ALL` aliases too. The test interface is:

```
interface Ops
export
    DEF KOp = ALL(A::TYPE) TYPE
    Pair::KOp
    pair(F::KOp x: F(Int)): F(Int)
    ...
end
```

The resulting `.qi` records `Pair` with kind `"TYPE"` and `pair` as `All(F::TYPE
x: F(Int)) F(Int)`. A client then fails with "constructor 'F' has non-operator
kind 'TYPE'". The cause is the `else "TYPE"` arm of `formatKindForQi`
(questlang/modules/artifacts/interfacecompiler.mod.quest). The bootstrap's
`format_kind_for_qi` does the same with `QKindVar`.

The reproducers are in the scratchpad: `kinds/a.quest`, `kinds/b.quest` and
`kinds/sep/`.

## 2. The fix: expand at elaboration

There are no abstract kinds and no recursive kinds. Every `KindSymbol`
carries its elaborated definition (`kind`). A definition's own uses of other
aliases were already expanded when it was elaborated, so expanding is a
single lookup.

The alternative was to keep `kindVar` and expand it lazily at every site. That
would mean threading a kind lookup into the env-free `repr/` and `ir/` passes,
or storing the target inside `kindVar`, and auditing every `case k.form`. It
fixes nothing the expansion doesn't, and it leaves a form that can bring the
bug back.

The cost is that printed kinds show the expansion rather than the alias name.
This affects typed-AST dumps, diagnostics and REPL echoes. For example, the
typecheck golden for kind_operator_signatures changes `:kind BOOL` to `:kind
ALL(Then :: TYPE) ALL(Else :: TYPE) TYPE`. That matches the language's
definition of manifest kinds, and type printing already works this way for a
`Def` type. If names in diagnostics turn out to matter, a name could later be
carried for printing only.

## 3. Steps

1. **Tests first.** These should fail before the fix.
   - Add `tests/source/language/kind_aliases.quest`, with power aliases used
     for:
     - field selection, from a tuple bound and from a record bound;
     - `case`, `?` and `!` on option and variant bounds;
     - subtyping to the bound;
     - `All(A::Named ...)` and `Auto A::Named with ... end`;
     - an alias of an alias (`DEF N2 = Named`);
     - an `ALL` alias whose parameter kind is a power alias;
     - a `DEF` inside a block whose kind escapes it, as `KEscaping` does in
       kind_definitions.quest.
   - Add a modules test: an interface that exports a `DEF` of each form, an
     abstract type of that kind, and a function bounded by it, used by a
     client compiled separately (through the `.qi`).
   - Both tests get shared run goldens, checked in every mode: interpreter,
     JIT, c, ssac, arm64, wasm and the bootstrap.
2. **questlang.** In `elaborateKind`
   (typechecker/elaboratetypes.mod.quest), the `kindId` and `kindManifest`
   arms return the symbol's `kind`. `checkPoisoned` stays. A poisoned
   placeholder's kind is `typeKind`, as now.
3. **Bootstrap.** Make the same change in `elaborate_kind`
   (bootstrap/python/quest/typechecker/elaborate_types.py). It is the fix in
   both compilers, per the two-compilers policy.
4. **Remove the kind variable.** Once nothing makes one, remove `kindVar` and
   `QKindVar` and their arms in both compilers:
   - `evaluateKindLazily`, `substituteKinds` and `checkKindWellFormed`;
   - the dump, `showKind` and the hashing in `model`;
   - the `kindSubst` in the `ALL` case of `isSubkindIn`, which maps a type
     parameter's id to a kind variable;
   - the types_model unit test and its golden.

   With the form gone, a site cannot forget to expand. If something still
   needs it, keep the form and record why in the plan.
5. **Goldens and ABI.** Update the typecheck goldens that print alias names,
   and any diagnostics goldens. Both compilers' IR goldens should not change.
   Bump the ABI, because the `.qi` text for an interface with a kind alias
   changes and a cached `.qi` would keep the wrong `TYPE`. lib/ has no `DEF`
   kinds, so no library interface changes.
6. **Checks.** Run the arm64 fixed point after the questlang change. Then run
   the C fixed point, with bootstrap stage 1, once at the end. Then run
   tools/check.

## 4. Open question

Under `./quest --whole-program`, the module `ops.mod.quest` in `kinds/sep/`
fails with "Undefined kind 'KOp'". So a module doesn't see its interface's
`DEF`, unlike the client, which reads the `.qi`. This should be checked
against how a module sees its interface's `Def` types. It is not part of this
fix unless the two turn out to be the same bug.
