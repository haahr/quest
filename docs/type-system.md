# Quest Type System: Semantics, Subtyping, and Term Elaboration

This document specifies the higher-order type system (System $F_{<:}^\omega$), semantic type representations,
subtyping algorithms, recursive contractiveness rules, iterated existential tuples (weak sums / packages),
path-dependent types, and bidirectional term typechecking for the Quest compiler.

---

## 1. Overview and Design Philosophy

Quest implements a higher-order type system with bounded quantification, structural subtyping, and iterated weak sums:
- **Level 2 (Kinds):** Classify types. `TYPE` classifies proper types; `POWER(B)` classifies subtypes of $B$;
  `ALL(X::K1) K2` classifies type operators.
- **Level 1 (Types and Type Operators):** Semantic types (`QType`) representing values, tuples, records, variants,
  options, functions, and path-dependent types (`QPathType`). Compile-time type functions (`Fun(X::K) T`) evaluate
  via typed $\lambda$-calculus reduction.
- **Level 0 (Values):** Runtime expressions evaluated against typing contexts.

The compiler avoids global ML-style constraint unification. Instead, it uses **local bidirectional typing**
(Dunfield & Krishnaswami) where types propagate from annotations downward (checking mode) or are computed from
constructs upward (synthesis mode).

---

## 2. Semantic Hierarchy (`bootstrap/python/quest/types/model.py`)

Semantic entities use a `Q` prefix to avoid name collisions with Python host primitives:

```
QKind (Level 2)
  ├── QTypeKind               TYPE (proper types)
  ├── QPowerKind              POWER(B) (subtypes of B)
  ├── QAllKind                ALL(X::K1) K2 (operator kinds)
  └── QKindVar                Named kind variable

QType (Level 1)
  ├── Base Types              QIntType, QRealType, QBoolType, QCharType, QStringType, QOkType
  ├── Dynamic & Exceptions    DYNAMIC_TYPE (a QAutoType), QExceptionType
  ├── Aggregates              QTupleType, QRecordType, QVariantType, QOptionType
  ├── Functions & References  QFunType, QVarType, QArrayType, QOutType
  ├── Polymorphic & Operators QAllType, QAutoType, QTypeFun, QTypeApp
  ├── Recursive Types         QRecType, QRecGroupType
  ├── Variables & Paths       QTypeVar, QPathType, QAbstractType
  ├── Alias References        QAliasType (transparent; prints the alias name as written)
  └── Metavariables           QTypeMeta (local bidirectional inference)

QTupleComponent (Tuple Components)
  ├── QTupleField             Value field: name (optional), type_val, is_var
  ├── QTupleTypeFormal        Existential type formal: name, symbol_id, bound
  └── QTupleTypeBinding       Manifest type binding: name, type_val, bound
```

### 2.1. Module Record Provenance and Type Compaction
During typechecking and AST serialization, module records track their originating module name or interface identity
via the `provenance: Optional[str]` field on `QRecordType`. When formatting types for diagnostics or typed AST dumps:
- Record types with `provenance` format compactly as `Module '<name>'` rather than listing every exported value,
  function, and type signature.
- Recursive types (`QRecType`, `QRecGroupType`) bound their unfolding depth, and references to type aliases print
  under the alias's name as written (§2.2), which keeps typed AST serializations from exploding in size.
- `format_type_compact(t, env=None)` and `QType.format(env=None)` provide context-sensitive alias compaction.

### 2.2. Type Representation: Immutability, Identity, and Sharing
Semantic types are immutable values (frozen dataclasses), except for metavariables (`QTypeMeta`), which are solved in
place during inference. Several parts of the type checker depend on how type objects are built and shared:

- **No Python equality.** `==` on a `QType` raises. Use `is_type_equal(t1, t2, env)` for semantic (equi-recursive)
  equivalence, or `is` for identity. `structurally_equal(a, b)` compares field by field, for cross-checking
  optimizations; it is not type equivalence.
- **Hash-consing.** Types, kinds, and their components (fields, parameters, quantifiers, type formals) are interned:
  constructing a node returns the canonical object for its structure (a metaclass on `QType`, `QKind`, and the
  component classes looks it up in a weak table), so for interned nodes `is` decides structural identity. The key is
  the class plus every field, including display-only ones (record `provenance`, binder and path names), so two nodes
  that would print differently are never merged. Child nodes enter keys by identity, since they are canonical already.
  Nodes containing a metavariable are not interned: a shared node must not change meaning when a metavariable inside
  it is solved.
- **Named binders.** Binders (`Rec`, `All`, `Fun`, `Auto`, tuple type formals, recursive groups) and type variables
  carry globally unique symbol ids (`allocate_symbol_id`), not de Bruijn indices. Substitution relies on that
  uniqueness rather than renaming, and alpha-equivalent types elaborated separately (two `All(X) X->X`) are distinct
  objects, so each prints with the names written in its source.
- **Alias references.** A reference to a type alias elaborates to a `QAliasType` node carrying the name as written at
  the reference (`Span` inside the interface that declares it, `location.Span` or `ast.Expr` from an importing
  module), the alias's symbol, and its target (the definition). The node is transparent: evaluation
  (`evaluate_lazily`), and so subtyping and kinding, looks straight through it, and an alias of a recursive type
  unfolds through the alias so that recursive occurrences keep the name. The printer and the `.qi` writer print the
  name, so alias names survive `.qi` round trips and copies; hash-consing keeps references to different aliases (or
  one alias spelled differently) apart, since the name is part of the key. A type that is merely structurally equal
  to an alias, without coming from a reference to it, prints structurally. References to the builtin primitive names
  (`Int`, `Ok`, ...) elaborate to the primitives themselves (`alias_reference`). A substitution that changes an
  alias's target drops the alias node.
- **Alias nodes never reach C code generation.** The IR's shapes are of canonical types (`repr/shapes.py`), and the
  represent pass, the codegen type functions, and the C printer decide from shapes ([ir.md §4.1](ir.md)). The lowering
  prints results from the typed AST's types (`let x:T = ...`), so they show alias names exactly as the interpreter does.
  Types serialized by `dynamic.extern` are written without alias names, so that they read back on their own.
- **Why front-end types keep written names while backend shapes canonicalize (`types/canonical.py`):**
  It can be tempting in an equi-recursive typechecker to canonicalize every recursive type to a minimal de Bruijn
  regular tree at construction time so that type equality is object identity (`is`). In Quest, front-end `QType` nodes
  deliberately do **not** do this:
  1. Front-end consumers (`.qi` interface files, diagnostic messages, `--echo` and `typecheck` dumps) must display the
     exact binder names, alias names (`QAliasType`), and record/variant declaration structure written in the source, and
     elaboration keys function type parameters by their `symbol_id`.
  2. Coinductive subtyping (`is_subtype`) already handles equi-recursive types and higher-order type operators directly
     via the trail $\Sigma$ in a few milliseconds; running partition-refinement canonicalization on every type
     constructed during elaboration would add substantial overhead on non-recursive code.
  Instead, `canonical_type` (`types/canonical.py`) and `shape` (`repr/shapes.py`) compute canonical minimal regular
  trees on demand (and cache them per type) when lowering to the IR and the backends, where equivalent recursive types
  must map to a single C struct and runtime type descriptor.
- **Substitution preserves sharing.** Every type node, component (fields, parameters, quantifiers), and kind records at
  construction (`__post_init__`) its free variables, `_fv`: the symbol ids a substitution could replace inside it,
  following exactly the binder rules of its `_substitute_full` method. It also records `_has_meta`, whether it contains
  a metavariable. `QType.substitute` returns the node itself, without traversal, when no free variable is substituted
  and it contains no metavariable (a metavariable could later be solved to anything). When it does traverse, a node
  whose parts all come back unchanged is still returned as itself. Free variables are purely syntactic: aliases are
  not expanded.
- **Recursive types unfold once.** `QRecType.unfold_lazily` and `QRecGroupType.unfold_lazily` cache their result on
  the node. The unfolding refers back to the node, and the members of a recursive group share one tuple of sibling
  nodes (`QRecGroupType.siblings`), so repeated unfolding stays within one finite object graph.
- **Kinds are synthesized once per check.** `synth_kind` memoizes results by node identity for the duration of the
  outermost kind check, since elaborated types are DAGs and a node's kind depends only on the node and the binders in
  scope.
- **Symbols resolve globally.** `Environment.lookup_type_by_id` and `Environment.lookup_kind_by_id` use process-wide
  indexes from symbol id to `TypeSymbol` and `KindSymbol`, so type and kind variables mean the same thing in every
  scope; like types, kinds are fully resolvable at compile time. A `TypeSymbol`'s `definition` may be supplied once
  after declaration (`None` to a type) but never replaced.
- **Metavariables stay inside one call.** They are created for a polymorphic call's implicit type arguments and are
  all resolved, in the result type and the elaborated arguments, before the outermost call returns (§6.9).

---

## 3. Subtyping and Kind Theory

### 3.1. Subkinding ($K_1 \le K_2$)
Subkinding allows type operators and power kinds to be used wherever broader kind bounds are expected:
- *Reflexivity:* $K \le K$.
- *Power to Type:* $\text{POWER}(T) \le \text{TYPE}$ for any valid type $T$.
- *Power to Power:* $\text{POWER}(S) \le \text{POWER}(T) \iff S \le T$ (delegates to equi-recursive `is_subtype`).
- *Operator Kinds:* $\text{ALL}(X::K_1) K_2 \le \text{ALL}(Y::K_1') K_2'$
  $\iff K_1' \le K_1 \land K_2 \le K_2'[Y \mapsto X]$
  (contravariant in parameter kind, covariant in result kind).

Kinds compared inside a subtyping proof (an auto type's bound, a quantifier's, a tuple's type component's) are
compared within that proof, sharing its coinductive trail and fuel (`_is_subkind_in` in `types/subtyping.py`,
`isSubkindIn` in `questlang/types/subtyping`), so that `Let Rec T1 = Auto A <: T1 with a: A end` and its copy `T2`
are subtypes of each other: the goal the bounds pose, `T1 <: T2`, is the one already assumed
(`tests/source/language/recursive_auto_bounds.quest`).

**Kind definitions are expanded where they are used.** A `DEF K = Kind` is an abbreviation, as Cardelli's manifest
kinds are (*Typeful Programming* §7.2): Quest has no abstract kinds and no recursive kinds. So `elaborate_kind`
(`elaborateKind` in the self-hosted compiler) returns `K`'s definition, already elaborated, for each use of `K` or
`I_K`, and no kind variable reaches the type system. A parameter `A::Named`, for `DEF Named = POWER(Tuple name:
String end)`, is bounded by `Tuple name: String end` everywhere, including in the passes that have no kind environment
(`repr`, `ir`) and in a `.qi` file, which records the expansion. Printed kinds show the expansion, not `K`
(`tests/source/language/kind_aliases.quest`, `tests/source/modules/kind_aliases_imported.quest`).

**Substitution reaches kind bounds.** Applying an operator or instantiating a quantifier substitutes into every kind
bound inside the type as well: an auto type's, a recursive type's, a type operator's parameters' (a telescope, as
an All type's quantifiers are), and a type variable's. So `Box(Int)`, for `Box(X::TYPE) = Auto A <: X with a: A end`,
is `Auto A <: Int with a: A end`, and no `Box(String)` (`tests/source/language/parameterized_auto_bounds.quest`).

**Arguments have their parameters' kinds.** Every application written in a type is kind-checked where it is
elaborated, in a value's annotation as in a type definition: each argument must have its parameter's kind, its bound
substituted with the arguments before it. So `P(String)`, for `P(Y <: Int)`, and `Pair(String Int)`, for
`Pair(X::TYPE Y <: X)`, are errors (`tests/errors/typecheck/operator_argument_bound.quest`,
`operator_argument_dependent_bound.quest`).

**A parameter is not in scope in its own bound.** A signature is a telescope: each parameter's kind may name the
parameters before it (`Pair(X::TYPE Y <: X)`), and is formed before the parameter itself is introduced, as in
Cardelli's bounded quantification. So `T <: Ord(T)` (F-bounded quantification, a later extension Quest does not have)
is an error, an undefined `T`; what such a bound would ask for is passed as a value instead, a view of `T`
(`ord: All(x: T) Ord(T)`). Nor is `Array` an operator by itself: `Array(T)` is a form of type (docs/grammar.txt), so
where an operator of kind `ALL(A::TYPE) TYPE` is wanted one writes `Fun(X::TYPE) Array(X)`.

**Applications of operators** are curried, as operator kinds are: `Fun(A::TYPE B::TYPE) T` has kind
`ALL(A::TYPE) ALL(B::TYPE) TYPE`, so it may be applied to fewer arguments than its parameters, and a curried
`Fun(A::TYPE) Fun(B::TYPE) T` to both at once. `type_app` (`types/model.py`; `model.typeApp` in the self-hosted
compiler) makes an application of an application, `F(A)(B)`, the one application `F(A B)`, through aliases of
`F(A)`, so that `hashMap.T(Int)(V)`, an abstract operator applied in two steps, is `hashMap.T(Int V)` to subtyping and
to the back ends. `apply_type_fun` (`model.applyOperator`) reduces an operator given fewer arguments than its
parameters to the operator of the rest, and one given more to its body applied to the rest; lazy evaluation and
`beta_reduce_head` (`types/reduce.py`) both use it, and merge an application whose constructor reduces to an
application left as it is (`tests/source/language/partial_operator_application.quest`).

**Universal types** follow Cardelli's [TIncl Π] (*A Semantic Basis for Quest* §2):
$\text{All}(X::K)\,B \le \text{All}(X::K')\,B' \iff K' \le K \land B \le B'$ under $X::K'$, contravariant in
each quantifier's bound and covariant in the body, so a polymorphic function whose type parameters have weaker bounds
is a subtype of one whose parameters have stronger bounds. `_prove_subtype` in `types/subtyping.py` renames both
sides' quantifiers to fresh variables with the supertype's bounds (renaming one side's to the other's could capture
binders when a type is compared with a bound that contains it). As in full F<:, this subtyping is undecidable (Pierce,
*Bounded quantification is undecidable*): each comparison of quantifiers costs a large share of the proof's fuel
(`_QUANTIFIER_FUEL`), and the supertype's bounds are compared within the same proof, so a search that diverges
through bounds stops after a few levels and fails as not a subtype (`tests/errors/typecheck/all_subtyping_diverges`).
A curried All type is compared as its uncurried one, `All(A::TYPE) All(B::TYPE) T` as `All(A::TYPE B::TYPE) T`
(§6.4; `_flattened_all`, `flattenAll`).
In C, values of a bounded type parameter are held at their own view, their type argument's, whatever the bound
([c-representation.md](c-representation.md) §5.1), so such a function's arguments and results need no conversion
(at most a cast between the C names of equal types).

### 3.2. Equi-Recursive Subtyping and the Coinductive Trail ($\Sigma$)
In Quest, recursive types are equi-recursive: $\text{Rec}(X::K) T \equiv T[\text{Rec}(X::K) T / X]$.
No explicit user `fold` or `unfold` operations are required.

To guarantee that subtyping checks are both terminating and fast ($\le O(N)$ for repeated references) when checking
recursive and structural types ($S \le T$):
1. **Identity & Reflexivity Fast Path:** If $S$ and $T$ are identical object references ($S \text{ is } T$),
   `is_subtype` immediately returns `True`. Similar identity fast paths are applied elementwise in `QTypeApp`,
   `QVarType`, `QArrayType`, `QOutType`, and `QExceptionType` to bypass exponential pairwise re-evaluations across
   invariant types.
2. **Lazy Evaluation:** Evaluates types lazily only as needed to expose outermost constructors.
3. **Active Assumption Trail ($\Sigma \vdash (S, T)$):** Pairs under proof are recorded in a coinductive trail
   (`SubtypeTrail`). If $(S, T)$ is encountered again under recursive unfolding, it is assumed valid by coinduction.
   Named type variables are keyed by symbol id, path types by root and field, and all other types by object identity;
   the trail keeps every keyed object alive for the duration of the proof, so a freed temporary's id can never be
   reused by an unrelated type and match its assumption.
4. Correctly handles polarity flips during function parameter contravariance.
5. **Subtype Cache:** Results are cached process-wide, keyed by the identities of hash-consed types and by whether an
   environment was given (without one, aliases are not expanded). `is_type_equal` proves both directions as one proof
   with one trail.

#### Why a proof's results are committed only when it finishes
During a top-level check, `is_subtype` records each pair it decides; at the end it commits them all if the answer is
`True`, or only the `False` ones if not.

After a check finishes, nothing about its result can change: types are immutable and hash-consed, symbols resolve
globally, and pairs involving a metavariable are never cached (`is_subtype` solves metavariables as a side effect). The
hazard lies inside a proof. Recursive types are compared coinductively: to prove $A \le B$, the pair is assumed while
the unfolding is checked, and a recurrence of the pair counts as proved. A nested goal decided while such an assumption
is open may hold only because of it:

```
A = Rec(X) Record f: X  g: Int    end
B = Rec(Y) Record f: Y  g: String end
```

Proving $A \le B$ assumes the pair, checks field `f` (the assumption gives `True`), then checks field `g`
(`Int <: String` is `False`); the result is `False`, and the `True` for `f` was conditional on a refuted assumption.
Caching it would be wrong. Hence:
- **A proof that returns `True`** leaves only true facts behind. A proof succeeds only if every nested goal succeeds
  (goals are combined with *and*; the one check that may fail and fall through, a type variable's bound, falls through
  only to `False`), so the pairs it decided or assumed form a consistent set of facts, and all are cached as `True`.
- **`False` results are always cached**, even when decided mid-proof: extra coinductive assumptions can only make more
  goals provable, so a goal that fails with them also fails without them.
- **The conditional `True` results of a proof that returns `False`** are discarded.

Symbol meanings only become more defined (a definition may arrive once, possibly after the symbol was first referenced),
so the environment remembers symbol ids that a lookup found undeclared or undefined and clears the cache when one of
them gains a meaning. The cache is also cleared when it exceeds its size limit.

### 3.3. Recursive Contractiveness ($C \succ X$)
To guarantee that recursive type definitions have unique solutions and do not produce infinite loops or degenerate
empty types, definitions must be **contractive** in their recursive variables (Cardelli & Longo 1991, Section 2.4/2.9,
rule `[T µ]`).

A type $C$ is contractive in $X$ ($C \succ X$) iff the recursive variable $X$ occurs exclusively behind a guarding
type constructor (`Record`, `Tuple`, `Option`, `Variant`, `Fun`, `Array`, `Var`, `Out`).
- **Bare occurrences are rejected:**
  ```quest
  Let Rec Bad::TYPE = Bad              (* REJECTED: bare self-recursion *)
  Let Rec A = B and B = A              (* REJECTED: mutual bare cycle *)
  Rec(X)X                               (* REJECTED: inline bare recursion *)
  ```
- **Guarded occurrences are accepted:**
  ```quest
  Let Rec List = Tuple head:Int tail:List end   (* ACCEPTED: guarded by Tuple *)
  Let Rec Tree = Option empty, node with t:Tree end (* ACCEPTED: guarded by Option *)
  ```
- **An abstract type operator guards nothing.** An application whose constructor is a type parameter or another
  operator known only by its kind, `F(T)` for `F::ALL(A::TYPE) TYPE`, is contractive only where its arguments are: `F`
  may be the identity, which would make `Rec(T::TYPE) F(T)` the bare `Rec(T::TYPE) T`, whose unfolding never ends
  (`tests/errors/typecheck/core/non_contractive_abstract_operator`). A known constructor, such as an external operator,
  guards its arguments.

### 3.4. Simultaneous and Mutually Recursive Type Declarations (`and`)
Type declarations joined by `and` (Cardelli's `TypeDecl "and" TypeDecl`) are declared together, as an
`ast.TypeBindingGroup` elaborated by `elaborate_type_binding_group` (`typechecker/elaborate_types.py`):
```quest
Let Rec Forest = Record trees: Array(Tree) end
and Tree = Variant leaf: Int node: Forest end   (* mutually recursive *)
Let Name = String and Size = Int                (* simultaneous *)
```
- **With `Rec`,** the members are mutually recursive. Every member is in scope in every body, each body must be
  contractive in all the members' variables (§3.3), and each member is defined as a `QRecGroupType`: the group's
  bindings `(name, symbol id, kind, body)`, shared by all members, and the index of its own. A member unfolds to its
  body with each member's variable replaced by that member (`unfold_lazily`), so the unfoldings of a group stay one
  finite graph, as a single `Rec(X) T` does. Equality and subtyping are equi-recursive (§3.2), so a member equals any
  type with the same infinite unfolding, such as a single recursive type that inlines the other members
  (`Let Rec Tree2 = Variant leaf: Int node: Record trees: Array(Tree2) end end` equals `Tree`).
- **Without `Rec`,** the members are simultaneous: each is elaborated in the enclosing scope, so it does not see the
  others (in `Let Size = Bool Let Size = Int and Flag = Size`, `Flag` is `Bool`), and all are declared once every
  member has been elaborated.
- **Printing:** A reference to a member is an alias node (`QAliasType`). Unfolding it replaces the other members
  with aliases named after them, qualified as the reference is (`m.Forest` unfolds with `m.Tree`), so types reached
  through a group print by name (`Array(Tree)`). A member's definition prints like a single recursive type,
  `Rec(Tree :: TYPE) Variant leaf: Int node: Forest end`.
- **Interfaces** may declare groups (`Def Rec A = ... and B = ...`). A compiled interface records each member's body
  and a group number, and the loader rebuilds the group ([modules.md](modules.md) §9.1).
- **Tuples and tuple types** may declare groups, with or without `Rec`, and single recursive types, as components
  (§4.1).
- **Recursive type operators** (`elaborate_rec_type_operators`): `Let Rec List(A::TYPE) = Option nil cons with
  head: A tail: List(A) end end` (or `Let Rec List = Fun(A::TYPE) ...`) means `Fun(A::TYPE) Rec(List::TYPE) Option
  nil cons with head: A tail: List end end`, so `List(Int)` equals the same type written that way, and has the same
  C representation. In its definition the operator may occur only applied to exactly its own parameters, as
  `List(A)`, which stands for the recursive variable (uniform recursion). Anything else, such as `Nest(Array(A))`
  or a bare `List`, would denote a non-regular type, which equi-recursive equality and C canonical forms do not
  handle, and is rejected. The members of a group must take the same parameters (names and kinds), which they
  share: `Let Rec Tree(A::TYPE) = Variant leaf: A node: Forest(A) end and Forest(A::TYPE) = Record trees:
  Array(Tree(A)) end` makes each member `Fun(A::TYPE)` over its own member of one `QRecGroupType`. Like other
  type operators, recursive ones cannot be type components of tuples.
- The members of a group share its keyword's `Rec` and `Def`.

Values have the same form: `let rec f(...) = ... and g(...) = ...` for mutually recursive ones, and `let x = ... and
y = ...` for simultaneous ones (§6.10).

---

## 4. Iterated Existential Tuples and Weak Sums

Quest represents abstract data types, packages, and modules through **iterated weak sums** (existential tuples),
following Cardelli (*The Quest Language and System* §4.4, §5.3, §7.1, §10, and *A Semantic Basis for Quest* §1.2, §2).

### 4.1. Dependent Signatures and Type Formals
Tuples in Quest can interleave type formals (`X::K`), value fields (`x: T`), and manifest type bindings (`Let X = T`):
```quest
Let PointPackage = Tuple
  Point::TYPE
  origin: Point
  distance(p1: Point p2: Point): Real
end
```
Signature elaboration (`bootstrap/python/quest/typechecker/elaborate_types.py`) proceeds sequentially in an ordered
dependent scope. Each type formal `X::K` introduces a `TypeSymbol` into the local scope so subsequent fields can refer
to `X`.
Anonymous type formals (`::TYPE`) are prohibited; type formals must specify an identifier.

Tuple values are sequential in the same way: each component's label is in scope in the components after it. Components
declared together follow the rules for declarations elsewhere. Type declarations joined by `and`, recursive or not, and
single recursive types (`Let Rec`, or `Def Rec` in a tuple type) are elaborated as in §3.4 and become one manifest
component each. A `let rec`, alone or joined by `and`, declares its members, typed by their annotations, before
their values are checked, so its functions may call one another; `let x = ... and y = ...` computes every member's
value before any of their labels is bound (§6.10). Each member is a component of its own, so a tuple checked against
a tuple type matches the members against the type's components one by one. A `TypedTuple` lists the components
declared together (`rec_groups`, `simultaneous_groups`), which the interpreters and the lowering evaluate as they do
the same declarations in a block.

### 4.2. Extended Subsignatures (`is_subtype`)
Subtyping between tuple types implements Cardelli's extended subsignature rules (§7.1, §10.2):
1. **Prefix Subtyping:** A tuple type with extra trailing fields is a subtype of any prefix signature:
   $$\text{len}(S.\text{fields}) \ge \text{len}(T.\text{fields})$$
   For example, `Tuple age:Int speed:Int end <: Tuple age:Int end`.
2. **Exact Component Name Matching (No $\alpha$-Conversion):**
   Components must match identically in name and position:
   - `Tuple A::TYPE a:A end` is **not** a subtype of `Tuple B::TYPE a:B end`.
   - Matching names keeps path-dependent dot notation unambiguous and avoids accidental structural matches
     across distinct interfaces.
3. **Type Formal Subkinding & Variable Remapping:**
   For matching type formals (`A::K` in $S$ vs `A::L` in $T$), subtyping requires $K <:: L$. The formal's internal
   symbol ID in $T$ is remapped to the corresponding symbol ID in $S$ for checking subsequent components in $T$.
4. **Manifest Type Binding Subsumption:**
   A tuple with a concrete manifest binding is a subtype of a tuple with an abstract type formal:
   `Tuple Def A::TYPE = Int a:A end <: Tuple A::TYPE a:A end`.
   The manifest type definition is substituted into remaining components of the supertype signature. The
   definition must have the formal's kind: against `A <: B` it must be a subtype of `B`, and against any other kind
   the binding's own kind (`TYPE` when it declares none) must be a subkind of it, so `Tuple Let F = Int end` is not a
   `Tuple F::ALL(A::TYPE) TYPE end`.
5. **Mutable Component Invariance and Covariance (Cardelli §4.8):**
   - If supertype component is mutable (`var`), subtype component must also be mutable and types must match
     invariantly ($S.f \le: T.f \land T.f \le: S.f$).
   - If supertype component is immutable, a mutable subtype component is allowed by forgetting mutability
     (`Tuple var a:A end <: Tuple a:A end`).
6. **Manifest Kinds Are Not Components:**
   A `DEF K = Kind` in a tuple type or a tuple value names a kind for the later components only. It is not a
   component itself, so it does not count toward arity or take part in component matching.

### 4.3. Existential Packing and Witness Checking
Existential packages are constructed using tuple expressions with type witness bindings:
```quest
let p: PointPackage = tuple
  Let Point::TYPE = Tuple x: Real y: Real end
  let origin: Point = tuple 0.0 0.0 end
  let distance(p1: Point p2: Point): Real = ...
end
```
- **Explicit Ascription Required:**
  Existential packages require explicit type ascription (e.g. `let p: PointPackage = tuple ... end`).
  Unannotated tuple constructors synthesize transparent tuples containing `QTupleTypeBinding`, which coerce
  to existential signatures via subtyping.
- **Witness Checking (`_elaborate_tuple_expr`):**
  When checking a tuple against an existential tuple type:
  1. Witness type bindings (`Let X::K = W`) are matched against expected type formals (`X::K`).
  2. Witness kinds are validated: $\Gamma \vdash W :: K$.
  3. Witnesses are substituted into subsequent component signatures before checking value fields.
  4. Mismatched witness bounds, names, or arities produce informative compile-time diagnostics.

### 4.4. Path-Dependent Types (`QPathType`)
When an existential tuple is bound to an immutable identifier $x$, its type components can be accessed via
**path-dependent types** ($x.A$):
```quest
let origin: p.Point = p.origin
```
- **Representation:** `QPathType(root_name, root_symbol_id, field_name, bound)`.
- **Immutable Path Roots Only:**
  Path-dependent types can only be rooted at **immutable value bindings** (`let` bindings or immutable function
  parameters). Projecting type components from mutable variables (`let var x: T`) is rejected with a compile-time
  error to prevent unsoundness under variable reassignment.
- **Path Subtyping Rules:**
  1. *Reflexivity:* $x.A \le x.A$ holds when both path types share the same `root_symbol_id` and `field_name`.
     Distinct packages $t_1$ and $t_2$ have incompatible abstract types ($t_1.A \not\le t_2.A$).
  2. *Bounded Subtyping:* When a type formal is bounded by a power kind ($A :: \text{POWER}(B)$), its path type
     inherits that bound: $x.A \le B$. This allows abstract types with bounds to participate in operations of their
     supertype (e.g., arithmetic on bounded integers).
- **Member Selection Restrictions (`_synth_select_expr`):**
  - Type components cannot be evaluated as values: `p.Point` in a value expression produces a type error.
  - Type-dependent value members (`x.a`) cannot be selected from anonymous or compound tuple expressions;
    the package must be bound to an immutable variable first.
  - A manifest type component (`Let K = Int`, or `Def K = Int` in a tuple type, which prints as
    `Let K::TYPE = Int`) is transparent: a member whose type refers to it is selected with the definition in its
    place (`tt.k : Int` for `tt: Tuple Def K = Int k: K end`), since the component's name means nothing outside the
    tuple. Naming it through the variable instead (`tt.K`) would print types that outlive the variable's scope.

### 4.5. Scope Escape Prevention (Scope Extrusion)
Abstract path types cannot escape the lexical scope of their root variable:
```quest
let getOrigin(pkg: PointPackage) = pkg.origin       (* REJECTED: pkg.Point escapes *)
let getOrigin(pkg: PointPackage): pkg.Point = ...   (* REJECTED: dependent return type *)
```
- **Checking Rule (`check_no_escaping_path_types`):**
  The typechecker inspects types exiting local scopes (function return types, block results, pattern-matching branches,
  and inspect expressions). If a synthesized type contains a `QPathType` rooted at a locally bound `symbol_id`,
  typechecking aborts with:
  `TypeError: Abstract type 'pkg.Point' cannot escape the scope of 'pkg'`.
  The type checked is a metavariable's solution when it was one, as the result type a function literal is checked
  against when that is an inferred type argument (`apply(fun(p: Pkg) p.v)` for `apply(R::TYPE f: All(p: Pkg) R)`):
  `find_path_types` (`model.findPathTypes`) looks through solved metavariables.
- Function return types in Quest cannot depend on value parameters (no value-dependent $\Pi$-types).

### 4.6. REPL Presentation
Following Cardelli §5.3:
- Existential packages print in the REPL with hidden representations:
  `p = tuple <Hidden>::TYPE origin=<hidden> distance=<fun> end : PointPackage`.
- Values whose static type is an abstract path type print as `<hidden>`:
  `origin = <hidden> : p.Point`.

---

## 5. Environment and Scoping (`bootstrap/python/quest/types/symbols.py` and `types/env.py`)

Compilation state is maintained across lexical scopes. Symbols and scopes are `types/symbols.py`'s, below subtyping
and the unit graph, which use them; the type-checking `Environment` (`types/env.py`) holds the scope stack, the
builtins, and the interfaces, modules, and units in scope:
- **`Scope`:** An ordered mapping of identifiers to `Symbol` instances. Ordered scope resolution ensures that
  dependent components (e.g. `Tuple X::TYPE init:X end`) are evaluated left-to-right.
- **`Symbol`:**
  - `ValueSymbol(name, symbol_id, type_val, is_var, is_out)`: Every value symbol has a unique auto-incrementing
    integer `symbol_id` used for path-dependent root identity and scope escape tracking.
  - `TypeSymbol(name, symbol_id, kind, definition)`: resolved by `symbol_id` through a process-wide index,
    independent of the current scope (§2.2).
  - `KindSymbol(name, symbol_id, kind)`
- **Stateless Manifest vs. Abstract Types:**
  Type transparency is controlled structurally without ambient mode flags:
  - Inside an implementing module, `definition` points to concrete `QType` (transparent).
  - Outside in client scopes, `definition` is `None` (abstract, bounded by `kind`).

### 5.1. Two-Tier Root Environment & Module Isolation (Cardelli §11.3)
The typechecking environment employs a two-tier root architecture:
- **`base_scope`:** Declares primitive language types (`Int`, `Real`, `Bool`, `Char`, `String`, `Array`), kinds
  (`TYPE`, `POWER`), built-in operators, and exception constants.
- **`global_scope`:** Inherits from `base_scope` and binds the pre-linked standard library module records
  (`arrayOp`, `ascii`, `conv`, `int`, `list`, `reader`, `real`, `string`, `system`, `word`, `writer`) and their
  interfaces (`ArrayOp`, `Ascii`, `Conv`, `IntOp`, `List`, `Reader`, `RealOp`, `StringOp`, `System`, `Word`,
  `Writer`), `STANDARD_LIBRARY_MODULES` in `modules/stdlib.py` (`questlang/modules/stdlib`). Every other library
  module, `dynamic` included, is imported.
- **Module Isolation:** Top-level expressions and REPL sessions execute in `global_scope`, allowing direct access to
  standard library modules without `import`. However, standalone module declarations (`module ... end`) have their
  internal elaboration scopes parented directly to `base_scope`. Consequently, modules cannot access pre-linked
  standard library modules without an explicit `import` statement (Cardelli §11.3).

---

## 6. Term Elaboration and Typechecking (`typechecker/elaborate_types.py` and `typechecker/typecheck.py`)

Term typechecking translates syntactic AST expressions into decorated `TypedExpr` nodes. `typechecker/typecheck.py`
holds `TypeElaborator`'s dispatch on expression forms (`check_expr`, `synth_expr`), phrase and program elaboration,
and the module-level entry points. The checker's state and shared helpers are `typechecker/checker.py`'s `Checker`,
the base of one construct family per module, which `TypeElaborator` combines: `bindings.py` (functions and bindings),
`application.py` (calls), `aggregates.py` (records, tuples, selection, options, variants, arrays), `control.py` (case,
infix operators and assignment, conditionals, for loops, blocks), `exceptions.py` (exceptions, raise, try), and
`auto_values.py` (auto values and `inspect`). A family reaches the dispatch through `Checker` and calls the families
below it directly, so the modules import one another acyclically. Module, interface, and import elaboration
(`modules/elaboration.py`) is below the checker and the loader: they register the functions it calls back
(`register_binding_elaborator`, `register_unit_loader`).

The type checker's input is the desugared AST ([syntax.md](syntax.md) §5): short-circuit operators are conditionals,
elsif chains are conditionals nested in else branches, user infix operators are calls, assignments to array
elements are `ExprIndexAssign`, and non-recursive `let` declarations with parameters bind function values. Errors in
those forms are reported as errors in their core forms, at the positions of the syntax they replace: an unbound user
infix operator is an undefined variable, and an elsif chain without an else branch checked against `Int` reports
that its implicit `ok` is not an `Int`. Short-circuit operators are the exception: their conditionals are marked, and
their operands are checked against Bool, so `true andif 3` reports that `3` is not a Bool.

### 6.1. Bidirectional Discipline
- **Checking Mode ($\Gamma \vdash e \Leftarrow T$):** Pushes expected type $T$ down into expression $e$. Enables
  local inference for numeric constants, record upcasts, existential tuple packing, and function bodies.
- **Synthesis Mode ($\Gamma \vdash e \Rightarrow T$):** Infers minimal type $T$ from $e$ upward.
- **One elaboration per construct:** checking is synthesis followed by subsumption (`_check_subsumption`), except
  for the constructs the expected type flows into. Each of those has one method, `_elaborate_X_expr(expr,
  expected_type, env, loop_depth)` with `expected_type: Optional[QType]`, which `check_expr` calls with the expected
  type and `synth_expr` with `None`: conditionals, blocks, functions, records, tuples, arrays and array
  repetitions, case, raise, exit, try, inspect, auto values (which cannot be synthesized), and applications (whose
  expected type only helps infer implicit type arguments, after which `check_expr` requires a subtype). Against an
  expected type, a construct passes it, or its components (a tuple's or record's fields, a function's parameter
  and result types, an array's element type), into its parts and has that type; a record, tuple, function, or
  array checked against a type of another form is synthesized and must be a subtype. Synthesized, the parts'
  types are joined or assembled. `check_expr` checks a conditional without an else branch (a statement, of type Ok)
  by synthesis; an elsif chain has an else branch once desugared, ending in `ok` if it was written without one, so
  its branches are checked against the expected type.
- **Annotations under an expected type:** what a construct writes is checked as synthesis followed by subsumption
  would check it; the expected type flows only into what is left unwritten. A function checked against a function
  type must give each parameter the expected parameter's mode, and a parameter's annotation must fit the expected
  parameter type as subtyping of function types requires (§3): a value parameter's must include it, a `var`
  parameter's must equal it, and an `out` parameter's must be included in it; a parameter without one would take
  the expected type. A result type annotation must be a subtype of the expected result type, and the body is
  checked against the annotation (against the expected result type when there is none); the function's type has
  the parameters' types and the expected result type. A function with type parameters checked against a function
  type is synthesized and must be a subtype. A tuple component's annotation must be a subtype of the expected
  field's type, and a phrase a tuple cannot hold is rejected either way. A raise is the exception: its `as` clause
  must be well formed, but checked against an expected type it has that type whatever the clause says, since it
  diverges. Errors are reported at the annotation (a mode mismatch at the parameter).
- **Divergent parts in joins:** a raise or an exit has the expected type, if there is one (synthesized, a raise has
  its `as` clause's type, or Ok, and an exit has Ok). An expression is *divergent* when its form shows it cannot
  finish: a raise or an exit, a block whose result is divergent, or a conditional with an else branch, case,
  inspect, or try whose branches (and a try's body) all are. A call is never divergent, whatever its function does,
  and neither is a loop. Synthesized, a conditional, case, inspect, try, or array joins only the types of its parts
  that are not divergent (`checks.join_branches`), so `if c then x else raise e end` has x's type; each divergent
  part is then retyped to the join (`checks.retype_divergent`), its raise or exit and each construct on the way to
  it, as checking it against the join would have typed it. When every part is divergent, all are joined, so
  `if c then raise e end else raise f end` has type Ok, and clashing `as` types are an error. This is a bottom type
  confined to joins: a divergent part's type never becomes a binding's, a result's, or a type argument's, and Quest
  has no type to name it. Cardelli gives `exit` no type of its own, "`raise exit as A end`, where A is inferred"
  (Typeful Programming §4.8), and a raise's `as` clause names the type where nothing else does.

### 6.2. Mutability, Assignment, and Reference Parameters
Mutable locations are declared with `var`:
```quest
let var x: Int = 10
x := x + 1
```
- In value positions, mutable locations automatically coerce to their underlying value type (`TypedDerefCell`).
- In assignment positions (`x := e`), the target must be an explicit mutable location (`is_var=True`).
- Path-dependent types cannot be rooted at mutable locations.

#### 6.2.1. Parameter Modes: `var` and `out`
Following Cardelli (*Typeful Programming* §4.8), function signatures support reference parameters:
- `var p: T`: Read-write reference parameter. Within the callee body, `p` can be both read and assigned (`p := e`).
- `out p: T`: Strict write-only parameter. Within the callee body, `p` can only be assigned to (`p := e`).
  Attempting to read from an `out` parameter triggers a compile-time `TypeError`.

#### 6.2.2. Callsite Reference Syntax (`@` and `var(...)`)
- Callsites for `var` and `out` parameters strictly require explicit `@` lvalue references or temporary cells `var(e)`.
  Bare identifiers are rejected with a `TypeError`.
- Supported `@` targets: mutable variables (`@x`), mutable record fields (`@r.f`), array elements (`@a[i]`),
  tuple elements (`@t.1`), and arbitrary chained paths ending in a mutable location (`@r.a.b`, `@a[i].f`).
- Forwarding an existing reference parameter `y` to another callee is written `g(@y)` and forwards the underlying
  pointer without re-referencing.
- **`Var` and `Out` values are not first-class,** as *Typeful Programming* says (§5.7.1: types like `Var(Var(A))`
  cannot be produced). `var(e)` is an error anywhere but as the argument of a `var` or `out` parameter, so `let x =
  var(10)`, `record c = var(10) end`, `array of var(1) end`, and `var(var(1))` are rejected. `Var(T)` and `Out(T)`
  are errors as written types: mutability is written with the `var` and `out` keywords on bindings, fields, and
  parameters (`let var x`, `Record var c: Int end`, `Tuple var :Int end`, `out o: Int`). The types stay internal:
  the checker gives an argument `@x` or `var(e)` the type `Var(T)` of the location it passes (`_check_lvalue_target`
  in `typechecker/application.py`, `checkLvalueTarget` in `questlang/typechecker/application`), and no value,
  variable, field, or element has one, so a location's type is always that of the variable or field itself. An
  anonymous component of a tuple type or an interface written `:Var(T)` or `:Out(T)`, as the report writes one (its
  grammar's `HasMutType`), is another spelling of `var :T` or `out :T`, a mode rather than a type, and stays.

#### 6.2.3. Closure Capture Restrictions
These are *Typeful Programming*'s rules (§4.8), with one for parameters, which the paper does not discuss:

- **Functions may not refer directly to global `var` variables**, those declared directly at a unit's or a module's
  top level: they must be passed as `var` parameters or held in data structures, as in the own-variable idiom
  (`let counter = tuple let var count = 0 end`, then `counter.count := counter.count + 1`). A use of one from inside
  a function, read, assignment, or `@`, is an error (`_is_global_var` in `typechecker/checker.py`). A `var` declared
  in a block, a loop's body, a branch, or a tuple is local, wherever it is.
- **A closure may capture a local `var` variable**, read it, and assign it. The function's frame and every closure
  that captures the variable share it: the lowering holds such a variable in a box, a tuple of one `var` component
  (`captured_mutables` in `ir/captures.py`, `capturedMutables` in `questlang/ir/captures`), and the variables no
  closure captures stay unboxed in their frames.
- **Capturing `var` or `out` parameters inside closures is prohibited:** such a parameter is the address of the
  caller's location, which may not outlive the call.

### 6.3. Strict Non-Overloaded Operators and Numeric Non-Coercion
Quest disallows implicit numeric coercions: `Int` and `Real` are disjoint types. Arithmetic between differing numeric
types requires explicit conversion operations (`real.int(n)`, `real.floor(r)`).

Quest does not overload operators across types; distinct operators exist for each primitive type (Cardelli §4.2):
- **Integer arithmetic:** `+`, `-`, `*`, `/`, `%`, `mod` : `Int, Int -> Int`
- **Integer relations:** `<`, `<=`, `>`, `>=` : `Int, Int -> Bool`
- **Real arithmetic:** `++`, `--`, `**`, `//`, `^^` : `Real, Real -> Real`
- **Real relations:** `<<`, `<<=`, `>>`, `>>=` : `Real, Real -> Bool`
- **String concatenation:** `<>` : `String, String -> String`
- **Boolean logic:** `/\`, `\/` : `Bool, Bool -> Bool`
- **Identity & Equality:** `is`, `isnot` : `All(A) A, A -> Bool`

#### 6.3.1. Int Values

`Int` is a 64-bit two's complement integer, from `-9223372036854775808` to `9223372036854775807` (`int.minInt` and
`int.maxInt`), and its arithmetic **wraps**: `+`, `-`, and `*` give the low 64 bits of the exact result, so
`int.maxInt + 1` is `int.minInt`. `/` rounds toward zero, and `%` and `mod` (the same operation) give the remainder
with the dividend's sign, `a - (a / b) * b`; a zero divisor raises `int.error`. The one quotient outside the range
wraps too: `int.minInt / ~1` is `int.minInt`, and `int.minInt % ~1` is 0. `int.abs(int.minInt)` is `int.minInt`.

Every implementation does this: compiled C is compiled with `-fwrapv`, under which C's signed overflow wraps, and the
runtime's division helpers handle a divisor of `-1` (`quest_int_div_at`); the bootstrap's interpreters reduce every
`Int` they make to 64 bits (`QInt`); the self-hosted interpreter is compiled code. arm64's `add`, `sub`, `mul`,
`sdiv`, and `msub` wrap the same way, so the native backend needs no checks but the zero divisor's.

#### 6.3.2. Real Values

Cardelli specifies `Real` as "the type of floating point numbers" and defines `is` on it as "ordinary equality"
(*Typeful Programming* §3.1). He does not mention NaN, infinities, or signed zeros. Quest represents a `Real` as an
IEEE-754 double and settles those cases as follows, identically in the interpreter and in C.

- **NaN is not a Quest value.** Under IEEE equality a NaN is not equal to itself, so `x is x` would be false and
  everything built on `is` would break: an identity hash map (`hash.identityEqual`, `hash.identityHash`) could
  insert a NaN key but never find it. An operation whose IEEE result would be NaN raises `real.error` instead, in
  keeping with `RealOp.error`, "raised when an operation cannot be carried out":
  - `++`, `--`, `**` (`inf -- inf`, `inf ++ ~inf`, `0.0 ** inf`);
  - `//` and `real.div` (`inf // inf`; a zero divisor also raises, below);
  - `^^` and `real.exp` (a negative base with a non-integral exponent).

  Values arriving from outside cannot be NaN either: `word.toReal` raises `word.error` for a NaN bit pattern, and
  `dynamic.intern` raises `dynamic.error` for the non-JSON tokens `NaN`, `Infinity`, and `-Infinity`. Real literals
  cannot denote NaN.
- **Infinities are ordinary values.** Overflow yields `inf` or `~inf` silently, as IEEE arithmetic does: `10.0 ^^
  400.0`, `1.0E300 ** 1.0E300`, and an overflowing literal such as `1.0E400` are all `inf`. Infinities obey `is`
  reflexively, compare as expected with `<<` and `>>`, and print as `inf` and `~inf` from `conv.real` (`inf` and
  `-inf` in REPL and `--stop-after` displays). Operations that cannot turn an infinity into a result raise
  `real.error`: `real.floor` and `real.round` of an infinity or of any value outside `Int`'s range. JSON has no
  infinities, so `dynamic.extern` of one raises `dynamic.error`; an overflowing number such as `1e999` interns as an
  infinity.
- **Division by zero and poles raise `real.error`.** `x // 0.0` and `real.div(x 0.0)` raise for every `x`, rather
  than producing an infinity, as do `0.0 ^^ y` and `real.exp(0.0 y)` for `y << 0.0`. (`0.0 ^^ 0.0` is `1.0`.)
- **`0.0 is ~0.0`.** Negative zero exists (`0.0 ** ~1.0`, printed `~0.0` by `conv.real`), and `is` is IEEE equality,
  so it is the same value as `0.0` everywhere: in monomorphic code, through a type parameter, and in
  `hash.identityEqual`, whose partner `hash.identityHash` hashes `~0.0` as `0.0`. With NaN excluded, ±0 is the only
  case where IEEE equality differs from equality of bit patterns. In C, `is` on a value represented as `QVal`
  therefore compares bits and, for a `Real` descriptor, also the doubles (`quest_val_is`;
  [c-representation.md](c-representation.md) §10.1). An abstract type with no runtime descriptor compares its
  representation's bits; Cardelli expects abstract types to define their own equality.
- **Printing.** `conv.real` writes the shortest decimal digits that read back as the same double, choosing the one
  nearest the value when several of that length do. It uses fixed notation for `1e-5 <= |r| < 1e16`, with `.0`
  appended when the value is integral (`2.0`, `0.30000000000000004`, `1000000000000000.0`), and an exponent otherwise
  (`1e+16`, `1.5e-07`, `5e-324`). This is Python's `repr`, which the interpreter uses; the C runtime implements the
  same rules (`quest_format_real`). Cardelli specifies only "a string representation of the real r (preceded by '~'
  if negative)", so negatives, including `~0.0` and `~inf`, start with `~`. REPL and `--stop-after` displays use the
  same digits with `-` for negatives.
- **Rounding.** `real.round` rounds half away from zero (`real.round(2.5)` is `3`, `real.round(~2.5)` is `~3`), as C's
  `round` does; `real.floor` rounds toward negative infinity.

### 6.4. Explicit Polymorphic Instantiation (`TypedTypeApp`)
Polymorphic functions can be explicitly instantiated at call sites using type arguments:
```quest
let id = fun(A::TYPE)(x: A): A x
let n = id(:Int)(42)
```
Type arguments prefixed with `:` (`:Type`) match leading type quantifiers in `QAllType`. The typechecker
validates that actual type arguments satisfy their corresponding kind bounds and emits `TypedTypeApp` nodes.

**Curried and uncurried types are one type.** `let f(A::TYPE)(x: A): Int` and `let g(A::TYPE x: A): Int` both have
the type `All(A :: TYPE) Fun(x: A): Int`, and either may be bound where the other's type is written. The C backend
calls a value of that type with its type and value arguments at once. Three rules follow, which both interpreters and
both compilers keep:

- **A type application computes only a function of type parameters only** (`fun(A::TYPE) e`, a polymorphic constant
  such as `list.nil`), and only once it has all of them. Applying `f` above to `:Int` yields a function, whose body
  runs when it is called.
- **A function of type parameters only whose result is a function or a polymorphic value is that function of all the
  parameters** (`TypedFun.type_only`; `_merge_type_only_fun` in `typechecker/bindings.py`, `mergeTypeOnlyFun` in
  `questlang/typechecker/bindings`). `let h(A::TYPE): All() Int = e` is checked as `let h(A::TYPE)(): Int = e()`, and
  `fun(A::TYPE) fun(B::TYPE x: B) e` as `fun(A::TYPE B::TYPE x: B) e`. So what `e` does before it yields its function
  happens at each call, not when `h` is applied to types: the paper evaluates a type application, but a type that
  cannot tell `h` from `f` cannot give them different conventions. The merged function passes its `var` and `out`
  parameters on as the locations they are, as `@p` would.
- **Subtyping and application see through the currying.** `All(A::TYPE) All(B::TYPE) T` and `All(A::TYPE B::TYPE) T`
  are compared by their quantifiers together (§3.1), so a value of either may be bound at the other, and a value of
  the curried type may be applied to both type arguments at once, `k2(:Int :String ...)`, as well as to one at a time
  (`tests/source/language/curried_all_types.quest`).
- **A partial type application is a polymorphic function of the rest.** `g(:Int)` for `let g(A::TYPE B::TYPE): Int`
  has type `All(B :: TYPE) Int`; the lowering makes it a closure that applies `g` to `:Int` and its own type argument
  (and passes on its value arguments, if it takes any) when it is applied (`type_app` in `ir/lower.py`).

### 6.5. Parameter Passing Modes, Out Types, and Lvalues
Quest supports three parameter passing modes in signatures:
- **Value (`val`, default):** Pass-by-value.
- **Reference (`var`):** Pass-by-reference. The argument is a location of type `Var(T)`, which is invariant.
- **Output (`out`):** Write-only parameter passing, of a location of type `Out(T)`. `Var(T)` and `Out(T)` are the
  checker's types for the locations an argument passes, never written in a program and never a value's (§6.2.2):
  - **Contravariance:** If $A <: B$, then $\text{Out}(B) <: \text{Out}(A)$ (Cardelli §7.7).
  - **Relation to Var:** If $B <: A$, then $\text{Var}(A) <: \text{Out}(B)$.
  - **Callee Semantics:** Inside the function body, `out` parameters (`sym.is_out=True`) can only be assigned to
    (`y := expr`); evaluating an `out` parameter in a value expression is rejected.
  - **Caller Coercion:** At call sites, arguments bound to `out` parameters must explicitly supply an lvalue reference
    via `@loc` (e.g. `@x` or `@r.field`, translated to `TypedSelectRef`) or an on-the-fly cell via `var(expr)`.

### 6.6. Monadic Operator Typing Rules
Monadic operators are typed with high precedence:
- `not e`: Requires $e \Leftarrow \text{Bool}$, synthesizes $\text{Bool}$.
- `extent e`: Requires $e \Leftarrow \text{Array}(T)$, synthesizes $\text{Int}$.
- `ordinal e`: Requires $e \Leftarrow \text{Option} \dots \text{end}$, synthesizes $\text{Int}$: the zero-based index
  of the option's case in the static type of `e` as written (for a type parameter bounded by an option type, in its
  bound), not in the type the option was made at (§6.8).

### 6.7. Array Typing and Explicit Element Types
Array constructors synthesize `QArrayType`:
- `array of a1 ... an end`: If all elements are homogeneous, synthesizes `Array(T)`.
- `array of :T a1 ... an end`: Explicitly checks each element against $T$ and synthesizes `Array(T)`. Checked
  against an expected `Array(S)`, $T$ must be a subtype of $S$, and the literal is an `Array(S)` whose elements are
  converted from $T$ to $S$: arrays are invariant, so an `Array(T)` is not an `Array(S)`.
- `array of(cnt init)`: Checks $cnt \Leftarrow \text{Int}$, synthesizes `Array(T)` where $\text{init} \Rightarrow T$.
- **Variant Subtyping in Aggregates:**
  When array elements or tuple components are checked against an expected variant supertype, subtyped variants
  are accepted and coerced via static tag remapping at the aggregate boundary.

### 6.8. Option Typing and Extraction Semantics
Option types provide ordered sum types with ordinal reflection and extraction (Cardelli §4.5):
- **Option Extraction (`!`):** When applied to an option `opt!tag`, the synthesized type is
  `Tuple :Int <fields> end`, where `:Int` is the anonymous ordinal component followed by the components of the
  branch's payload signature (e.g. `bOption!b` produces `Tuple :Int x:Bool end`). In contrast, variant extraction
  (`v!tag`) synthesizes the bare payload type directly.
- **Assigning Through an Extraction:** a selection through `opt!tag` used as a location, the target of `:=` or an
  `@` argument, is the option's own component, as a case binder's is: `o!made.x := v` means `case o when made with c
  then c.x := v end`, except that another case raises as `o!made` does, at its location. `o` is evaluated first, then
  its case checked, then `v`. `opt!tag` as a value is still a new tuple, whose first component is the ordinal, so a
  variable bound to it is a copy, and assigning through that variable changes the copy alone. A tuple component of
  the copy is the payload's own, so `o!made.inner.y := v` changes the option too. A variant's extraction is its
  payload, so `v!p.z := v` changes the variant (`language/option_extraction_assign`).
- **Case Order:** option (and variant) types are compared by their cases' names, unordered, so `Option a b end`
  and `Option b a end` are equal. An ordinal therefore counts in the type where it occurs: `ordinal e` in the static
  type of `e`, the ordinal component of `opt!tag` in the static type of `opt`, and construction by ordinal in
  `OptionType`. After `let p: Option b a end = option b of Option a b end end`, `ordinal(p)` is 0
  (`language/option_case_order`).
- **Several Tags:** a branch `when x, y with z then a` is `when x with z then a` and `when y with z then a`, with `z`
  of the same type in both (Cardelli §4.5). So a declared type `with z: T` must be a supertype of every tag's
  payload, and without one the payloads must be equal types; every tag must have a payload
  (`language/case_multi_tag_binder`).
- **Payload Sharing:** an option is a tag and a binding (the paper, §5.4), and a case's binder (`when tag with p`)
  is that binding itself: assigning a `var` component through `p` changes the option, seen by every later case and
  binding, however the option is reached (through an aggregate, an upcast, or a bounded type parameter). `opt!tag`
  is a new tuple, since its ordinal depends on the static type: assigning the `var` components of a variable bound to
  it changes only that copy, while a selection through it used as a location is the option's own, like a binder's
  (`language/option_payload_sharing`).
- **Option Construction by Ordinal:** `option ordinal(e) of OptionType [with Binding] end`:
  - Checks $e \Leftarrow \text{Int}$.
  - Requires that all branches of `OptionType` share identical signatures (component names and types). Mismatched
    branch signatures trigger a compile-time `TypeError`.
  - Checks the payload binding against the common branch signature.

### 6.9. Bounded Quantifiers and Type Variables
Universal quantifiers can be bounded by power kinds (`A <: Bound`, represented semantically as `QPowerKind(Bound)`):
- **Bounded Record Type Variables:** When $A <: \text{Record}$, selecting a field `p.x` where $p: A$ succeeds if the
  bound record type declares $x$, synthesizing $x$'s field type. Assigning to a mutable field `p.x := v` is permitted
  when $x$ is declared `var`.
- **Bounded Variant and Option Type Variables:** When $V <: \text{Variant}$ or $V <: \text{Option}$, checking
  `v?tag`, extracting `v!tag`, pattern matching `case v ... end`, and (for options) `ordinal(v)` inspect the bound to
  validate tags and payload types (`resolve_sum_bound` in `types/kinds.py`).
- **Bounded Tuple Type Variables:** When $A <: \text{Tuple}$, selecting a component `t.x` where $t: A$ succeeds if the
  bound tuple type declares $x$, synthesizing its type; assigning to it (`t.x := v`) or passing it by address
  (`@t.x`) is permitted when it is declared `var` (`resolve_tuple_bound`).
- **Subkinding and Type Argument Inference:** When instantiating a bounded quantifier implicitly or explicitly, type
  arguments are validated against the upper bound via `is_subkind(POWER(Actual), POWER(Bound)) <=> Actual <: Bound`.
- **Implicit Type Arguments (Cardelli, *The Quest Language and System* §4):** Type applications may be omitted when
  the context is sufficiently informative. A polymorphic call instantiates its quantifiers with metavariables, which
  are solved first from the types of the arguments (`cons(3 tail)`) and then from the type required of the call by
  its context (`cons(3 nil())`, where the argument position requires `List(Int)`). An empty application `nil()` of a
  polymorphic constant instantiates it the same way. A type argument that is still unknown is an error ("in
  isolation, `nil()` does not express enough information"), so `let x = nil()` is rejected; there is no defaulting.
  The one exception is a call whose expected type still depends on the enclosing call's unknown type arguments
  (`nil()` in `cons(nil() tail)`): it defers its own to the enclosing call, which reports any that remain unknown.
  Metavariables never escape the outermost call.
- **Reporting written type arguments that inference finds:** the self-hosted driver's `--report-inferable` tries,
  at each call whose type arguments are all written, inferring them as if they were omitted (`probeInference` in
  `questlang/typechecker/application`), discarding the trial's result and any errors it raises, and lists each call
  where inference finds the same types, on standard error: `FILE:LINE:COL: type arguments can be inferred from the
  arguments [FROM TO]`, or `with the expected type` when the trial needed the type the context expects of the call,
  `FROM` and `TO` the byte offsets of the type arguments' text. `=equal`, the default, takes equal types
  (`subtyping.isTypeEqual`); `=exact` only the same type nodes, so that an argument written as an alias (`:Entry`),
  which inference finds as the type the alias names, is not listed. A call is not tried in the arguments of a call
  whose own type arguments are inferred, nor where its expected type holds that call's metavariables, since the
  trial could solve them. A call that needs its expected type may lose it when the call around it loses its own
  type arguments, so such calls are best omitted after those inferable from their arguments, and the report run
  again. The modules a program run by the JIT loads are not checked by the build engine, and are not listed.
- **Checking Polymorphic Functions:** A function checked against an expected type `All(X::K ...) T` (a
  let-function's header, as in `let f(A::TYPE x: A): A = x`, or an annotation, as in `let f: All(B::TYPE x: B) B =
  fun(A::TYPE x: A): A x`) gets the expected quantifiers renamed by position (`_check_polymorphic_fun_expr`): fresh symbols,
  since the expected type's own may be in scope; the names the function writes (or the expected names, if it writes
  no type parameters); and the expected bounds, with earlier quantifiers renamed (`B <: A` refers to the function's
  `A`). The function's type is the renamed type, so its parameters and body refer to its own quantifiers. A bound
  the function writes may be weaker than the expected one, following Cardelli's [TIncl Π] (*A Semantic Basis for
  Quest* §2: $\Pi(X::K)B <: \Pi(X::K')B'$ when $K' <:: K$ and $B <: B'$ under $X::K'$), and the body is checked
  under the expected bound; a stronger bound, or a different number of type parameters, is an error. Subtyping
  between `All` types follows the same rule (§3.1).

### 6.10. Function Signatures and Recursive Bindings (`let rec`)
- **Explicit Parameter Types:** Function parameters are syntactically signatures ($S$). In Quest, every value
  parameter in a signature must provide an explicit type annotation (`x: Int` or `: Int`); parameter types are
  not inferred from usage (Cardelli, *The Quest Language and System* §4).
- **Explicit Return Types on Recursive Functions:**
  While non-recursive functions allow omitting return types (`let f(S) = b` or `fun(S) b`) by synthesizing the
  return type from the body, **recursive functions (`let rec`) require an explicit return type annotation**
  (`let rec f(S): Ret = ...`).
- **Typing Discipline & Context:**
  Quest uses local bidirectional typechecking rather than global Hindley-Milner type inference. In a recursive
  binding, the function identifier $f$ must be introduced into the typing context $\Gamma$ before typechecking
  recursive calls within the function body:
  $$\frac{\Gamma, f: \text{All}(S) \text{Ret} \vdash \text{fun}(S): \text{Ret } b \Leftarrow \text{All}(S) \text{Ret}}
  {\Gamma \vdash \text{let rec } f(S): \text{Ret} = b}$$
  Without an explicit return type annotation, $f$'s signature cannot be formed prior to checking the body.
  Omitting return types or parameter types on recursive definitions triggers a compilation error.
- **Mutually Recursive Bindings:** `let rec f(S): Ret = b and g(S'): Ret' = b' ...` introduces every member into
  $\Gamma$, with the type its annotations give, before any body is checked, so each body can call every member. The
  members follow the rules above, and a name may not be declared twice. They may also be tuple components (§4.1).
- **Simultaneous Bindings:** Without `rec`, `let x = e and y = e' ...` declares its members simultaneously, as type
  declarations without `Rec` are (§3.4): each member is elaborated in the enclosing scope, so it sees the bindings
  the other members shadow and not the members themselves (after `let x = 1`, `let x = 2 and y = x` binds `y` to
  1, and `let p = q and q = p` swaps), and all are declared once every member has been elaborated. At run time
  every value is computed, in order, before any member is bound, and a closure a member's value builds keeps the
  bindings the members shadow. They may also be tuple components (§4.1).
- **Interactive Redefinition:** A later binding of a name shadows it, everywhere but at an interactive top level (the
  REPL's inputs and the file `-i` runs), where a `let` of a name whose binding is a slot of an equal type (each a
  subtype of the other) and the same `var`-ness redefines it instead: its new symbol is bound to the earlier one's
  slot, so code that uses either sees the new value ([repl.md](repl.md) §6). Any other rebinding there shadows, with
  a warning.
- **Recursive Value Bindings:**
  Any recursive value binding without parameters (`let rec x: T = e`) similarly requires an explicit type
  annotation, and its right-hand side entity must syntactically be a constructor or abstraction (Cardelli,
  *Typeful Programming* §4.3).

### 6.11. Dynamic Typing and Narrowing (`dynamic: Dynamic`)
Dynamic values package a runtime value together with its type. Following Cardelli (*Typeful Programming* §9.1),
`Dynamic.T` is the auto type `Auto A::TYPE with a:A end` (§6.12), which the predefined type name `Dynamic` also
denotes (`DYNAMIC_TYPE`), and the `dynamic` module is an ordinary library module, `lib/dynamic.mod.quest`, that must
be imported (see [dynamic.md](dynamic.md), which also notes a discrepancy in Cardelli's appendix about the component's
name):
- **Creation (`dynamic.new`):** `new(A::TYPE a:A): T = auto :A with a end`.
  - Explicit: `dynamic.new(:Type val)`; inferred: `dynamic.new(val)` packages `val` at its static type.
  - There is no bare `dynamic(x)` form.
- **Narrowing (`dynamic.be`):** `be(A::TYPE d:T): A = inspect d when A with x then x.a else raise error as A end
  end`: the value, if `d`'s type component is a subtype of `TargetType`, and otherwise `dynamic.error`.
- **Dynamic Inspection:** `inspect d when T1 with v then e1 else e2 end` is an inspect on an auto value: `v` is the
  component tuple, so `v.a` is the packaged value.
- **Runtime operations:** `copy`, `extern`, and `intern` are declared `external` in the module; the interpreter
  implements them in Python (`interpreter/builtins.py`, `values/dynamic_json.py`) and compiled code in the C runtime.
- **Types at run time:** The run-time test uses the static subtyping rules, including function subtyping. Two kinds
  of type are restricted:
  - An abstract type of a package value (`t.A`) cannot be the type of a dynamic value (`dynamic.new`, `dynamic.be`,
    or any function shaped like them) or appear in the type of an `inspect` branch on a Dynamic: its identity is the
    package's hidden type, which is not known at run time. Types that mention type parameters of enclosing
    functions are allowed, with the restrictions of §6.12.
  - An abstract type exported by a module (`list.T(Int)`) is compared by name outside the module, but inside the
    module it is its representation type, so values given run-time types inside the module do not match the
    abstract type outside. This keeps the type opaque to clients while letting the module's own code inspect it.

#### 6.11.1. Intensional Type Analysis vs. Pure Type Erasure
In a pure type erasure model (such as standard System $F_{<:}$ or ML), type parameters are discarded at compile time,
leaving runtime code to operate exclusively on untyped representations. However, `Dynamic` requires **Intensional Type
Analysis (ITA)** (Harper & Morrisett 1995), because `dynamic.new` and `dynamic.be` inspect types at runtime:
- **Why Erasure Breaks Generic Wrappers:**
  Consider a polymorphic wrapper:
  ```quest
  let dynamicWrapper(A::TYPE a:A): dynamic.T = dynamic.new(:A a)
  ```
  If `A` were erased, `dynamicWrapper` would have no runtime knowledge of `A` and could not package `a` with its type descriptor.
- **Comparison with Java RTTI vs. Erasure:**
  In Java, generic methods are implemented via erasure (`<T> void foo(T x)` erases `T` to `Object`). Java's dynamic
  operations (`instanceof`, reflection, `getClass()`) do not inspect erased generic parameters; they rely on reified
  class metadata (`java.lang.Class<T>`) stored in every object's heap header. When Java code needs dynamic operations on
  an abstract type parameter, it cannot write `new T()` or `x instanceof T`; it forces the programmer to pass an
  explicit runtime type token (`Class<T> typeToken`). In Quest, `dynamic.new(A::TYPE a:A)` specifies `A` as a formal
  type parameter, so the compiler automatically passes runtime type descriptors (`const QTypeDescriptor *descriptor_A`)
  to all quantified functions.

### 6.12. Auto Types and Inspect (Cardelli §4.6, §6.7)
An auto type `Auto A::K with S end` (`QAutoType`) is the union of the signatures `S[T/A]` over all closed types `T` of
kind `K`. An auto value pairs such a type `T`, its *type component*, with components matching `S[T/A]`, so that the
value describes its own shape; `inspect` recovers the type at run time.

```quest
Let UniformPair = Auto A::TYPE with fst,snd:A end
let p: UniformPair = auto :Bool with false true end
inspect p
when Bool with arm then arm.fst \/ arm.snd
when Int with arm then {arm.fst * arm.snd} isnot 0
end
```

- **Construction (`_elaborate_auto_expr`):** `auto [let A [HasKind] =] :T with Binding end` is checked against an
  expected auto type; its type is never synthesized, since nothing in the value says which components vary with
  `T`. `T` must be closed and have the auto type's kind (`T <: Object` for `Auto A<:Object ...`), and the binding is
  checked as a tuple against `Tuple S[T/A] end`. A named type component (`auto let A<:Car = :Car with ... end`) is a
  transparent alias for `T` inside the binding, and `T` must also have its declared kind. The result is a
  `TypedAuto`.
- **Closed types, relaxed:** Cardelli requires the type component of an auto value and the types of `inspect`'s
  `when` clauses to be closed. Here such a type may mention type parameters of enclosing polymorphic functions
  (`let box(A::TYPE x:A):Boxed = auto :A with x end`, `auto :Tuple fst: A snd: Int end with ... end`,
  `inspect b when Tuple fst: A snd: Int end with t then ...`): they stand for the type arguments of the current
  call, which both backends know at run time (the C backend passes descriptors for type parameters, §6.11.1; the
  interpreter binds run-time type arguments, below). The same holds for the type argument of a function shaped like
  `dynamic.new` or `dynamic.be`. Inside generic code, a value of a type that mentions a type parameter is laid out
  generically (an `A` component is a `QVal`, a closure taking an `A` takes a `QVal`); the C backend describes such
  a type by a template instantiated at run time ([c-representation.md](c-representation.md) §6.4.5). Every
  aggregate slot holds one word, and generic code holds a bounded type parameter's (`A <: T`) values at their own
  view, so the generic layout agrees with the native one at any type argument: nothing is converted, and updates
  through either are shared, mutable data included (`language/auto_type_parameters_in_mutable_data`,
  `language/bounded_parameters_own_view`). `_check_closed_type` rejects only an abstract type projected from a
  package value (`t.A`, a `QPathType`), which has no run-time identity. Types exported abstractly by modules, such as
  `writer.T`, are fine: they denote the same type throughout a program.
- **Run-time type arguments (interpreter):** a closure records the symbol ids of its type parameters
  (`TypedFun.type_param_ids`); a type application returns the closure with them bound to its type arguments, which
  are first resolved through the bindings in scope (so generic code can pass its own type parameters on); a call
  binds them in the call's environment; and the operations that use types at run time (an auto value's type
  component, `inspect` branch types, and the type arguments of `dynamic.new` and `dynamic.be`) substitute the
  bindings in scope.
- **Subtyping (§6.7, `_prove_subtype_step`):** `Auto A::K1 with S1 end <: Auto B::K2 with S2 end` when `K1` is a
  subkind of `K2` and `S1` matches `S2[A/B]` as tuple signatures do (§4.2): a prefix, with the same component names
  in the same order, covariant immutable components, and invariant `var` components. Thus
  `Auto A<:Car with a:A end <: Auto A<:Object with a:A end`.
- **Inspect (`_elaborate_auto_inspect_branches`):** each branch `when T with x then e` binds `x` to the auto value's
  components with type `Tuple S[T/A] end`, so `x.fst` has type `T`. A binder may be declared with a supertype
  (`with x: Tuple fst:T end`). The first matching branch is taken; if none matches and there is no `else` branch,
  `inspect` raises `dynamic.error`. Branch results are joined, or checked against the expected type, as for `case`.
- **Matching rule (`auto_matches_subtypes`):** Cardelli selects the first branch whose type is a supertype of the
  type component. Viewing the components at a supertype is sound only when `A` occurs in `S` solely as the whole
  type of immutable components (`fst,snd:A`, `a:A`), and those are the auto types whose inspect matches by
  subtyping. For any other signature (such as `x:A show(:A):String`, `l:List(A)`, or one with `var` components) a
  branch matches only when its type *equals* the type component: if `S` is `f(x:A):Int` and the type component is
  `Car`, a branch `when Object` would let `f` be applied to an `Object` that is not a `Car`. A typed branch is
  marked `exact` in the typed AST when it matches by equality.

**Relationship with `Dynamic`.** As Cardelli defines it, `Dynamic_T` is `Auto A::TYPE with a:A end`, and so it is
here: dynamic values are auto values, and the `dynamic` module is written with `auto` and `inspect` (§6.11).

### 6.13. List Module and Type Operator (`list: List`)
The `list` module provides functional, immutable linked lists conforming to interface `List`:
- **Higher-Kinded Abstract Type:** `List.T :: ALL(A::TYPE) TYPE`.
- **Operations:**
  - `list.nil(:A) : list.T(A)`: Empty list.
  - `list.cons(:A)(x: A l: list.T(A)) : list.T(A)`: Prepends element `x`.
  - `list.null(:A)(l: list.T(A)) : Bool`: Emptiness test.
  - `list.head(:A)(l: list.T(A)) : A`: First element; raises `list.error` if empty.
  - `list.tail(:A)(l: list.T(A)) : list.T(A)`: Tail sublist; raises `list.error` if empty.
  - `list.length(:A)(l: list.T(A)) : Int`: Element count.
  - `list.enum(:A)(a: Array(A)) : list.T(A)`: The list of an array's elements, in order.
  - `list.error : Exception`: Raised on invalid operations (e.g. `head` or `tail` on an empty list).

### 6.14. String Substring Precedence (`StringOp.precedesSub`)
The `StringOp` interface and `string` module provide substring comparison:
- `string.precedesSub(s1: String, start1: Int, size1: Int, s2: String, start2: Int, size2: Int) : Bool`
- Compares slices `s1[start1 : start1 + size1]` and `s2[start2 : start2 + size2]` lexicographically. Raises
  `string.error` if any bounds are invalid.

### 6.15. Named Exceptions and Their Scope

`exception E [: T] end` generates a new exception each time it is evaluated (Cardelli §4.9). Only a phrase that *is*
one, a declaration in a program, module, or block, binds `E` for the rest of that scope, as `let E = exception E
end` would. Anywhere else, as in Cardelli's Quest, the identifier only labels the exception for its messages: `let
failed = exception error: Int end` binds `failed` alone, so `raise failed with 3 end` reports `error with 3:Int`,
and `error` is not a name in scope; nor does `let e = if c then exception I end else exception J end end` bind `I` or
`J`.

The typechecker gives the declared exception a symbol (`declares` in `synthException`), which the nested one lacks,
and `declared_exception` in `typechecker/typed_ast.py` (`declaredException` in the self-hosted typed AST) finds the
exception a phrase declares, which a module's record exports and an interactive input's record keeps for later
inputs.

Before 2026-11-22 every named exception bound its name in the enclosing scope, wherever it appeared, and was made
when the scope began so that it existed throughout. That surprised: `let failed = exception error: Int end` silently
rebound `error`.

### 6.16. Catching and Raising Again an Exception of Any Type (`else with`)

A `try`'s `else` branch may name the exception it caught, `else with e then ...`, whatever its type
([raised.md](raised.md)). The binder's type is `raised.T` (`RAISED_TYPE` in `types/model.py`), the external type
`QRaised *` that `lib/raised` defines and an importer of `raised` sees too, so `else with` needs no import; an
annotation, if written, must be that type. Its meaning is `Some(A::TYPE) Tuple exc: Exception(A) payload: A end`, the
caught exception with the payload its raise checked, which is why raising the two again together is sound without
knowing `A`; it is opaque, and `raise` does not take it: `raised.reraise(A::TYPE r: raised.T): A` raises it again, its
`A` only there to let a call that does not return stand wherever a value is expected. The binder is immutable, in a
`try_` scope (local for §6.2.3), and its value first-class. `_elaborate_try_expr` in `typechecker/exceptions.py`
declares it.

---

## 7. Summary Complexity Matrix

| Complexity Area | Key Difficulty | Architectural Solution |
| :--- | :--- | :--- |
| **Recursive Subtyping** | Infinite expansion loops & polarity flips | Lazy eval + coinductive trail $\Sigma$ |
| **Dependent Signatures** | Fields depend on earlier type parameters | Ordered `Scope` incremental elaboration |
| **Extended Subsignatures** | Prefix & name matching, manifest types | Subsignature rule in `is_subtype` |
| **Existential Packing** | Witness kind checking & field substitution | Bidirectional `_elaborate_tuple_expr` |
| **Auto Types** | Run-time type discrimination stays sound | Closed up to type params; covariant subtype matching |
| **Path-Dependent Types** | Abstract identity tied to bindings | `QPathType` with `root_symbol_id` |
| **Scope Extrusion** | Local package types escaping scope | Escape checker in `typechecker/escape.py` |
| **Type $\lambda$-Calculus** | $\beta$-reduction & variable capture | Lazy eval + `QTypeVar` symbol IDs |
| **Module Manifest Types** | Concrete inside, abstract outside | Structural `TypeSymbol(kind, definition)` |
| **Diamond Imports** | Disparate paths for same interface | Canonical symbol interning in `Environment` |
| **Contractiveness** | Non-terminating or degenerate recursion | Contractiveness validator ($C \succ X$) |

---

## See Also
- [README.md](../README.md): Project overview and quickstart.
- [syntax.md](syntax.md): Lexer, parser, untyped AST, and syntactic desugaring.
- [pipeline.md](pipeline.md): Compiler pipeline framework and CLI driver.
- [runtime-design.md](runtime-design.md): How $F_{<:}^\omega$ types, subtyping, and `Auto` map to runtime
  representations.
- [ir.md](ir.md): Intermediate representation, canonical `Shape`s, and representation passes.
- [testing.md](testing.md): Testing framework and golden outputs.
- [TheQuestLanguageAndSystem.md](TheQuestLanguageAndSystem.md): Cardelli (1990) language manual.
- [ASemanticBasisForQuest.md](ASemanticBasisForQuest.md): Cardelli & Longo (1991) formal semantics.
- [TypefulProgramming.md](TypefulProgramming.md): Cardelli (1989/1993) language specification.
