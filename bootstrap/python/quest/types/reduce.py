"""Reduced types: type operator applications reduced and recursive types
unfolded at a type's head, a bounded type's bound followed, and the queries on
option types the backends make (an option's cases in order, how is compares its
values). The checker keeps types as written (docs/type-system.md §2.2) and
uses only collect_fun_quantifiers, in typechecker/bindings.py; canonical.py
builds canonical forms on them.

The self-hosted counterpart is questlang/types/reduce.
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import Optional

from quest.types import (
    QAbstractType,
    QAllKind,
    QAllType,
    QArrayType,
    QAutoType,
    QExceptionType,
    QFunType,
    QKind,
    QOptionType,
    QOutType,
    QPathType,
    QPowerKind,
    QQuantifier,
    QRecGroupType,
    QRecordType,
    QRecType,
    QTupleType,
    QType,
    QTypeApp,
    QTypeFun,
    QTypeVar,
    QVariantType,
    QVarType,
    apply_type_fun,
    strip_aliases,
    pruned,
    type_app,
)


MAX_BETA_STEPS = 1000


def beta_reduce_head(t: QType) -> QType:
    """Beta-reduces type operator applications at the head of t, without
    unfolding recursive types."""
    for _ in range(MAX_BETA_STEPS):
        t = pruned(t)
        if not isinstance(t, QTypeApp):
            return t
        ctor = beta_reduce_head(t.constructor)
        if isinstance(ctor, QTypeApp):
            # F(A)(B), with F(A) left as it is, is F(A B)
            t = type_app(ctor, t.arguments)
            continue
        if isinstance(ctor, QExceptionType) and len(t.arguments) == 1:
            return QExceptionType(payload_type=t.arguments[0])
        if not isinstance(ctor, QTypeFun):
            return t
        t = apply_type_fun(ctor, t.arguments)
    return t


# Values of a recursive type are represented like values of its unfolding (a
# tuple's values by a pointer to its struct, a function's by a closure pointer),
# so that the two, being equal, share a representation. Its tag is that of its
# unfolding too, except for unfoldings whose tags are built from their parts'
# tags: these would contain the tag being defined, so such a recursive type is
# named by its body instead (_recursive_tag).
_UNFOLDED_REPRESENTATION = (
    QTupleType, QRecordType, QVariantType, QOptionType, QArrayType, QVarType, QOutType, QAutoType,
    QFunType, QAllType, QExceptionType,
)


SELF_NAMED = (QTupleType, QRecordType, QVariantType, QOptionType, QArrayType, QVarType, QOutType, QAutoType)


def unfold_recursive(
    t: QType,
    kinds: Optional[tuple[type, ...]] = _UNFOLDED_REPRESENTATION,
) -> Optional[QType]:
    """Returns the unfolding of a recursive type (or an application reducing to
    one) if it is a constructed type (one of kinds), or None otherwise. With
    kinds None, any unfolding that is neither recursive nor an application is
    returned (a recursive type that does not use its variable, such as a member
    of a group that does not refer to the group, is the type it unfolds to)."""
    if isinstance(t, QTypeApp):
        t = beta_reduce_head(t)
    for _ in range(MAX_BETA_STEPS):
        if not isinstance(t, (QRecType, QRecGroupType)):
            break
        t = t.unfold_lazily()
        t = pruned(t)
        if isinstance(t, QTypeApp):
            t = beta_reduce_head(t)
    if kinds is None:
        return None if isinstance(t, (QRecType, QRecGroupType, QTypeApp)) else t
    return t if isinstance(t, kinds) else None


# Reduced forms by the id of the type node, kept with the node so that its id is
# not reused
_NORMALIZED: dict[int, tuple[QType, QType]] = {}


def normalize_type(t: QType) -> QType:
    """t with its outermost constructor exposed, which shapes are built from
    (repr/shapes.py): aliases stripped, a recursive type replaced by its
    unfolding, and an application of a type operator by its reduction. An
    application that reduces to a recursive type is replaced by the unfolding
    when that is a constructed type, and otherwise by the application's lazy
    evaluation when that is a tuple or record type; an application of an
    abstract type operator stays as it is."""
    t = pruned(t)
    if t._has_meta:
        return _normalize_uncached(t)
    entry = _NORMALIZED.get(id(t))
    if entry is None or entry[0] is not t:
        entry = (t, _normalize_uncached(t))
        _NORMALIZED[id(t)] = entry
    return entry[1]


def _normalize_uncached(t: QType) -> QType:
    t = strip_aliases(t)
    if isinstance(t, (QRecType, QRecGroupType)):
        unfolded = unfold_recursive(t, None)
        if unfolded is not None:
            return unfolded
    if isinstance(t, QTypeApp):
        unfolded = unfold_recursive(t)
        if unfolded is not None:
            return unfolded
        reduced = beta_reduce_head(t)
        if not isinstance(reduced, (QTypeApp, QRecType, QRecGroupType)):
            return reduced
        evaled = t.evaluate_lazily()
        if evaled is not t and isinstance(evaled, (QTupleType, QRecordType)):
            return evaled
    return t


def applied_power_bound(t: QType) -> Optional[QType]:
    """For an application of an abstract type operator whose result kind is
    POWER(B), B with the type arguments substituted; otherwise None."""
    curr = strip_aliases(pruned(t))
    if not isinstance(curr, QTypeApp):
        return None
    ctor = strip_aliases(pruned(curr.constructor))
    if not isinstance(ctor, (QTypeVar, QAbstractType, QPathType)) or ctor.bound is None:
        return None
    k: QKind = ctor.bound
    subst: dict[int, QType] = {}
    for arg in curr.arguments:
        if not isinstance(k, QAllKind):
            return None
        subst[k.param_id] = arg
        k = k.result_kind
    if isinstance(k, QPowerKind):
        return k.bound.substitute(subst) if subst else k.bound
    return None


def resolve_type_bound(t: QType) -> QType:
    """t, or for a type variable, abstract type, path type, or applied type
    operator bounded by POWER(T), the type its bounds resolve to."""
    curr = strip_aliases(pruned(t))
    visited: set[int] = set()
    while True:
        if isinstance(curr, (QTypeVar, QAbstractType, QPathType)) and isinstance(curr.bound, QPowerKind):
            # (A path type is told apart by itself, not by a symbol of its own)
            sym_id = id(curr) if isinstance(curr, QPathType) else curr.symbol_id
            if sym_id in visited:
                break
            visited.add(sym_id)
            curr = strip_aliases(pruned(curr.bound.bound))
            continue
        if isinstance(curr, QTypeApp):
            app_bound = applied_power_bound(curr)
            if app_bound is not None:
                key = id(curr)
                if key in visited:
                    break
                visited.add(key)
                curr = strip_aliases(pruned(app_bound))
                continue
        break
    return curr


def option_case_names(t: QType) -> tuple[str, ...]:
    """The names of the cases of an option type as written, in order (for a type
    parameter bounded by one, its bound's): the order an option's ordinal counts
    in at t (docs/type-system.md §6.6), whatever the order of the type its value
    was made at, or of t's shape (repr/shapes.py, which orders cases by name)."""
    curr = normalize_type(t)
    while not isinstance(curr, QOptionType):
        exposed = normalize_type(resolve_type_bound(curr))
        if exposed is curr:
            raise ValueError(f"{t} is not an option type")
        curr = exposed
    return tuple(o.name for o in curr.options)


@dataclass(frozen=True)
class OptionIdentity:
    """How `is` compares options of an option type (docs/extensions.md,
    Options as Values): its cases without components (`empty`) compare by
    case, and its other options by identity."""
    empty: frozenset[str]


def _exposed_type(t: QType, wanted: type) -> Optional[QType]:
    """t looked through until it is a wanted type, or None if it never is:
    each round looks through one layer, the module abstract types free in it
    replaced by their representations, or else its bound."""
    from quest.modules.abstract_types import abstract_type_by_symbol
    curr = normalize_type(t)
    while not isinstance(curr, wanted):
        reps = {}
        for symbol_id in curr._fv:
            entry = abstract_type_by_symbol(symbol_id)
            if entry is not None and entry.rep is not None:
                reps[symbol_id] = entry.rep
        exposed = normalize_type(curr.substitute(reps)) if reps else curr
        if exposed is curr:
            exposed = normalize_type(resolve_type_bound(curr))
        if exposed is curr:
            return None
        curr = exposed
    return curr


def option_identity(t: QType) -> Optional[OptionIdentity]:
    """t's option identity, or None if t is not an option type: for a module's
    abstract type, its representation's, since is compares an abstract type's
    values as their representation's; for a type parameter bounded by an option
    type, its bound's."""
    curr = _exposed_type(t, QOptionType)
    if curr is None:
        return None
    empty: set[str] = set()
    for o in curr.options:
        payload = normalize_type(o.payload_type) if o.payload_type is not None else None
        if not (payload.fields if isinstance(payload, QTupleType) else ()):
            empty.add(o.name)
    return OptionIdentity(frozenset(empty))


def variant_cases(t: QType) -> Optional[tuple]:
    """t's variant cases (QVariantFields), or None if t is not a variant type,
    looked through as option_identity looks: is compares two variants of a case
    by their values at the case's type (docs/extensions.md, Variants as
    Values)."""
    curr = _exposed_type(t, QVariantType)
    return None if curr is None else curr.variants


def collect_fun_quantifiers(fun_type: QType) -> tuple[tuple[QQuantifier, ...], QType]:
    """The universal quantifiers wrapping a function type (a recursive one,
    through its unfolding), and the type they quantify, as written: their
    symbols are those the type's own parts refer to, where a shape's are those
    of its canonical form (repr/shapes.py)."""
    quants: tuple[QQuantifier, ...] = ()
    curr = normalize_type(fun_type)
    while isinstance(curr, QAllType):
        quants = quants + curr.quantifiers
        curr = normalize_type(curr.body)
    return quants, curr
