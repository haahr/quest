"""Writing dynamic values (dynamic.extern): a dynamic value's type table,
canonical (dynamic_json.py), and its value; an object reached more than once is
written once, with @id, and then as {"@ref": n} (docs/dynamic.md §2). A value
the format cannot hold raises dynamic.error.

The self-hosted counterpart is questlang/values/dynamicwriter.
"""

from __future__ import annotations

import json
import math
from typing import Any, Optional
from quest.values.model import (
    QArray,
    QAutoVal,
    QBool,
    QChar,
    QInt,
    QOption,
    QReal,
    QRecord,
    QString,
    QTuple,
    QValue,
    QVariant,
    QWord,
    unwrap_refs,
)
from quest.values.dynamic_json import (
    FORMAT_VERSION,
    TypeRef,
    _fail,
    _shallow,
    _TypeGraph,
    _canonical_table,
    _field_name,
    _is_var_label,
)
from quest.types import is_subtype


class _Writer:
    """Writes a value as the document's value, by its type, in two passes.

    scan walks the value first and finds the objects reached more than once:
    records, arrays, and nonempty tuples, which have identity, and the two
    things a program can store to besides, an option value of a case with a
    var component and an auto value with one (_entered). encode then
    writes it as JSON, following its type: a record as an object, a tuple as
    an array, an option as {case: payload} or the case's name alone, and a
    shared object with an @id where it is first written and as {"@ref": n}
    where it is met again. So a pair of one point twice,

        tuple let a = p let b = p end

    is written

        [{"@id": 1, "x": 10, "y": 20}, {"@ref": 1}]

    and a cycle of objects ends in a @ref.

    A shared object is written at one type, and a reader asks that it be a
    subtype of the type at each @ref. So where scan finds an object at a
    type that the type it was first reached at is no subtype of (mixed), the
    value is walked again (regroup): every type each object is reached at is
    collected, the least of them is the type it is written at, which "@as"
    names where the place it is first written has another, and the objects
    reached more than once are found again by a walk of each at that type.
    An object whose types have no least is written once for each of the
    least among them (_Groups), which no program can tell from one where no
    var component is in two of those, and is not written where one is.

    Writing adds the types it meets to
    the graph; an abstract type's value is written at its representation's
    type, and an auto value's components at their types with the auto value's
    witness, the type it hides, for its type parameter (witnesses)."""

    def __init__(self) -> None:
        self.graph = _TypeGraph()
        self.roots: list[TypeRef] = []
        # The objects written with a type's reference under a key ("@type",
        # "@as"), which is known once the table is canonical
        self.nested: list[tuple[dict[str, Any], str, TypeRef]] = []
        # Objects by id(), and an entered option or auto value by its
        # components' tuple, with "option" or "auto": a case's binder is that
        # tuple, which a program may hold as a tuple too, and the two are
        # written apart
        self.seen: set[Any] = set()
        self.shared: set[Any] = set()
        self.ids: dict[Any, int] = {}
        # The type each object was first reached at, and whether one was
        # reached again at a type that is no supertype of it
        self.first: dict[Any, TypeRef] = {}
        self.mixed = False
        # After regroup: the types each object is reached at, in the order
        # they are met, the witnesses each was first met under, and the type
        # each is written at. seen, shared and ids are then by an object's
        # key and that type
        self.reached: dict[Any, list[TypeRef]] = {}
        self.stacks: dict[tuple[Any, TypeRef], tuple[TypeRef, ...]] = {}
        self.least: dict[tuple[Any, TypeRef], TypeRef] = {}
        # The witnesses of the auto values being written, innermost last, which
        # param nodes refer to
        self.witnesses: list[TypeRef] = []

    @staticmethod
    def _has_identity(val: QValue) -> bool:
        """Whether val may be shared: records, arrays, and nonempty tuples
        (compiled code has one empty tuple)."""
        return isinstance(val, (QRecord, QArray)) or (isinstance(val, QTuple) and len(val.elements) > 0)

    def _entered(self, val: QValue, ref: TypeRef) -> Optional[tuple[str, int]]:
        """The key by which val, written at the concrete type ref, is entered
        among the objects met, if it is an option value of a case with a var
        component or an auto value with one: what a program can store to, and
        so what can be seen to be shared, and can hold itself (docs/dynamic.md
        section 2.5). None for any other value."""
        if isinstance(ref, str):
            return None
        shape, children = self.graph.nodes[ref]
        if shape[0] == "auto":
            if not any(_is_var_label(label) for label in shape[1]) or not isinstance(val, QAutoVal):
                return None
            return ("auto", id(val.value))
        if shape[0] != "option" or not isinstance(val, QOption):
            return None
        payload_ref = self._case_payload(val, shape, children)
        if payload_ref is None or not any(_is_var_label(label) for label in self.graph.nodes[payload_ref][0][1]):
            return None
        return ("option", id(unwrap_refs(val.payload)))

    def _key(self, val: QValue, ref: TypeRef) -> Any:
        """The key of val, written at the concrete type ref, among the objects
        met, or None if it is not one that may be shared."""
        if self._has_identity(val):
            return id(val)
        return self._entered(val, ref)

    def _sub(self, a: TypeRef, b: TypeRef) -> bool:
        """Whether the type a is a subtype of the type b, as a reader asks of
        the type an object was read at and the type of an @ref to it."""
        if a == b:
            return True
        if isinstance(a, str) or isinstance(b, str):
            return False
        return is_subtype(self.graph.type_at(a), self.graph.type_at(b))

    def _open(self, ref: TypeRef) -> bool:
        """Whether the type reaches a parameter of an auto type, and so means
        what the witnesses around it make it mean."""
        seen: set[int] = set()
        pending = [ref]
        while pending:
            r = pending.pop()
            if isinstance(r, str) or r in seen:
                continue
            seen.add(r)
            shape, children = self.graph.nodes[r]
            if shape[0] == "param":
                return True
            pending.extend(children)
        return False

    def _var_in_both(self, a: TypeRef, b: TypeRef) -> bool:
        """Whether a store through an object at the type a can be seen through
        the same object at the type b: a component of both that is a var of
        either. An array's elements always are."""
        if isinstance(a, str) or isinstance(b, str):
            return False
        (shape_a, children_a), (shape_b, children_b) = self.graph.nodes[a], self.graph.nodes[b]
        kind = shape_a[0]
        if kind != shape_b[0]:
            return False
        if kind == "array":
            return True
        if kind == "record":
            names_b = {_field_name(label): _is_var_label(label) for label in shape_b[1]}
            return any(_field_name(label) in names_b and (_is_var_label(label) or names_b[_field_name(label)])
                       for label in shape_a[1])
        if kind in ("tuple", "auto"):
            return any(_is_var_label(x) or _is_var_label(y) for x, y in zip(shape_a[1], shape_b[1]))
        if kind == "option":
            payloads_b = dict(self._payloads(shape_b, children_b))
            return any(name in payloads_b and self._var_in_both(payload, payloads_b[name])
                       for name, payload in self._payloads(shape_a, children_a))
        return False

    @staticmethod
    def _payloads(shape: tuple[Any, ...], children: tuple[TypeRef, ...]) -> list[tuple[str, TypeRef]]:
        """An option type's cases that have components, each with its tuple."""
        remaining = iter(children)
        return [(_field_name(label), next(remaining)) for label, has in zip(shape[1], shape[2]) if has]

    def _group(self, key: Any, ref: TypeRef) -> tuple[Any, TypeRef]:
        """What an object reached at the concrete type ref is known by among
        seen, shared and ids, and the type it is written at."""
        if not self.mixed:
            return key, ref
        least = self.least.get((key, ref), ref)
        return (key, least), least

    def _concrete(self, ref: TypeRef) -> TypeRef:
        """The type a value of type ref is written at: an abstract type's value
        is written at its representation, and a value of an auto type's
        parameter at the auto value's witness."""
        while not isinstance(ref, str):
            shape, children = self.graph.nodes[ref]
            if shape[0] == "abstract":
                ref = children[-1]
            elif shape[0] == "param":
                if shape[1] >= len(self.witnesses):
                    raise _fail()
                ref = self.witnesses[-1 - shape[1]]
            else:
                break
        return ref

    def _auto(self, val: QValue, ref: int) -> tuple[TypeRef, list[tuple[QValue, TypeRef]]]:
        """An auto value's witness, and its components with their types (which
        refer to the witness by param)."""
        shape, children = self.graph.nodes[ref]
        components = children[1:] if shape[2] else children
        if not isinstance(val, QAutoVal) or not isinstance(val.value, QTuple):
            raise _fail()
        if len(val.value.elements) != len(components):
            raise _fail()
        return self.graph.ref(val.type_val), list(zip(val.value.elements, components))

    def _children(self, val: QValue, ref: TypeRef) -> list[tuple[QValue, TypeRef]]:
        """The component values of val with their type refs, in the order they
        are written."""
        ref = self._concrete(ref)
        if isinstance(ref, str):
            if ref == "Dynamic":
                if not isinstance(val, QAutoVal) or len(val.value.elements) != 1:
                    raise _fail()
                return [(val.value.elements[0], self.graph.ref(val.type_val))]
            return []
        shape, children = self.graph.nodes[ref]
        kind = shape[0]
        if kind == "record":
            if not isinstance(val, QRecord):
                raise _fail()
            out = []
            for label, child in zip(shape[1], children):
                name = _field_name(label)
                if name not in val.fields:
                    raise _fail()
                out.append((val.fields[name], child))
            return out
        if kind == "tuple":
            if not isinstance(val, QTuple) or len(val.elements) < len(children):
                raise _fail()
            return list(zip(val.elements, children))
        if kind == "array":
            if not isinstance(val, QArray):
                raise _fail()
            return [(e, children[0]) for e in val.elements]
        if kind in ("variant", "option"):
            payload_ref = self._case_payload(val, shape, children)
            if payload_ref is None:
                return []
            if kind == "variant":
                return [(val.payload, payload_ref)]
            # An option's components are stored in the option value itself (as
            # in compiled code), so they are written in place and never shared
            payload = unwrap_refs(val.payload)
            components = self.graph.nodes[payload_ref][1]
            if not isinstance(payload, QTuple) or len(payload.elements) < len(components):
                raise _fail()
            return list(zip(payload.elements, components))
        if kind == "external":
            return []
        if kind == "auto":
            return self._auto(val, ref)[1]
        raise _fail()  # functions and exceptions cannot be externed

    def _case_payload(self, val: QValue, shape: tuple[Any, ...], children: tuple[TypeRef, ...]) -> Optional[TypeRef]:
        """The type ref of a variant or option value's payload, or None if it is
        written as its bare tag."""
        if not isinstance(val, (QVariant, QOption)):
            raise _fail()
        remaining = iter(children)
        for label, has in zip(shape[1], shape[2]):
            payload_ref = next(remaining) if has else None
            if _field_name(label) == val.tag:
                if payload_ref in (None, "Ok"):
                    return None
                if shape[0] == "option" and (isinstance(payload_ref, str) or self.graph.nodes[payload_ref][0][0] != "tuple"):
                    raise _fail()
                return payload_ref
        raise _fail()

    def scan(self, val: QValue, ref: TypeRef) -> None:
        """Finds the records, tuples, and arrays reached more than once, and
        the entered option and auto values; and whether one is reached at a
        type that the type it was first reached at is no subtype of."""
        val = unwrap_refs(val)
        concrete = self._concrete(ref)
        key = self._key(val, concrete)
        if key is not None:
            if key in self.seen:
                self.shared.add(key)
                if not self._sub(self.first[key], concrete):
                    self.mixed = True
                return
            self.seen.add(key)
            self.first[key] = concrete
        self._parts(val, ref, concrete, self.scan)

    def _parts(self, val: QValue, ref: TypeRef, concrete: TypeRef, visit: Any) -> None:
        """Visits the components of val, of the type ref, with their types."""
        if not isinstance(concrete, str) and self.graph.nodes[concrete][0][0] == "auto":
            witness, components = self._auto(val, concrete)
            self.witnesses.append(witness)
            for child, child_ref in components:
                visit(child, child_ref)
            self.witnesses.pop()
            return
        for child, child_ref in self._children(val, ref):
            visit(child, child_ref)

    def regroup(self, val: QValue, ref: TypeRef) -> None:
        """Does scan's work again for a value in which an object is reached at
        types of which the first is not the least (mixed)."""
        self._collect(val, ref)
        for key, types in self.reached.items():
            if len(types) > 1:
                self._choose(key, types)
        self.seen.clear()
        self.shared.clear()
        self._rescan(val, ref)

    def _collect(self, val: QValue, ref: TypeRef) -> None:
        """Every type each object is reached at, the object walked at each."""
        val = unwrap_refs(val)
        concrete = self._concrete(ref)
        key = self._key(val, concrete)
        if key is not None:
            types = self.reached.setdefault(key, [])
            if concrete in types:
                return
            types.append(concrete)
            self.stacks[(key, concrete)] = tuple(self.witnesses)
        self._parts(val, ref, concrete, self._collect)

    def _choose(self, key: Any, types: list[TypeRef]) -> None:
        """The type an object is written at for each of the types it is
        reached at: the first of the least types that is a subtype of it. A
        type is least if no other is under it; of types that are each
        other's subtypes, the one met first."""
        def under(i: int, j: int) -> bool:
            if not self._sub(types[i], types[j]):
                return False
            return i < j or not self._sub(types[j], types[i])

        least = [types[j] for j in range(len(types)) if not any(under(i, j) for i in range(len(types)) if i != j)]
        for i, a in enumerate(least):
            if any(self._var_in_both(a, b) for b in least[i + 1:]):
                raise _fail()  # written twice, a store through one would not be seen through the other
        for t in types:
            self.least[(key, t)] = next(a for a in least if self._sub(a, t))

    def _rescan(self, val: QValue, ref: TypeRef) -> None:
        """As scan, each object walked at the type it is written at, and known
        by its key and that type."""
        val = unwrap_refs(val)
        concrete = self._concrete(ref)
        key = self._key(val, concrete)
        if key is not None:
            group, least = self._group(key, concrete)
            if group in self.seen:
                self.shared.add(group)
                return
            self.seen.add(group)
            if not self._sub(concrete, least):
                # Written here with "@as", and so with an "@id". The type's
                # parameters must mean here what they did where it was met
                self.shared.add(group)
                here = tuple(self.witnesses)
                there = self.stacks[(key, least)]
                if self._open(least) and not (len(here) == len(there) and all(
                        self._sub(a, b) and self._sub(b, a) for a, b in zip(here, there))):
                    raise _fail()
                ref = concrete = least
        self._parts(val, ref, concrete, self._rescan)

    def encode(self, val: QValue, ref: TypeRef) -> Any:
        """The JSON (a Python value for json.dumps) of val written at the type
        ref, a built-in type's name or a node of the graph; scan must have
        walked the whole document's value first, so that shared objects are
        known. Raises dynamic.error (_fail) for a value that cannot be written,
        such as a function, or one that does not match its type.

        - A record is an object of its fields, and a tuple or array an array;
          a shared one has an "@id" where it is first written ({"@id": n,
          "@items": [...]} for a tuple or array) and is {"@ref": n} after.
        - A variant or option is its case's name when the case has no
          payload, and otherwise {case: payload}: an option's payload an
          array of its components, written in place.
        - An auto value or a Dynamic is {"@type": witness, "@value": ...}, its
          components at their types with the witness for the type parameter.
          The witness is a root of the type table.
        - An entered option or auto value that is shared has an "@id" before
          its case or its "@type", and is {"@ref": n} after.
        - A shared object first written at a place whose type is not the
          least it is reached at is written at that least type, which "@as"
          names, after the "@id".
        - An external type's value is its word, and a built-in type's value as
          _encode_builtin writes it (a Real's infinities as strings)."""
        val = unwrap_refs(val)
        ref = self._concrete(ref)
        if isinstance(ref, str):
            return self._encode_builtin(val, ref)
        kind = self.graph.nodes[ref][0][0]
        if kind == "external":
            if not isinstance(val, QWord):
                raise _fail()
            return val.value
        obj_id: Optional[int] = None
        named: dict[str, Any] = {}
        key = self._key(val, ref)
        if key is not None:
            group, least = self._group(key, ref)
            if group in self.shared:
                if group in self.ids:
                    return {"@ref": self.ids[group]}
                obj_id = len(self.ids) + 1
                self.ids[group] = obj_id
                named["@id"] = obj_id
                if not self._sub(ref, least):
                    # Written at the least of its types, which is not this
                    # place's
                    named["@as"] = None
                    self.roots.append(least)
                    self.nested.append((named, "@as", least))
                    ref = least
                    kind = self.graph.nodes[ref][0][0]
        if kind == "auto":
            # As a dynamic value is: its witness, then its components at their
            # types, which refer to the witness
            witness, components = self._auto(val, ref)
            out_auto = named
            out_auto.update({"@type": witness, "@value": None})
            self.roots.append(witness)
            self.nested.append((out_auto, "@type", witness))
            self.witnesses.append(witness)
            out_auto["@value"] = [self.encode(child, child_ref) for child, child_ref in components]
            self.witnesses.pop()
            return out_auto
        if kind == "record":
            out = named
            shape = self.graph.nodes[ref][0]
            for label, (child, child_ref) in zip(shape[1], self._children(val, ref)):
                out[_field_name(label)] = self.encode(child, child_ref)
            return out
        if kind in ("tuple", "array"):
            items = [self.encode(child, child_ref) for child, child_ref in self._children(val, ref)]
            if obj_id is None:
                return items
            named["@items"] = items
            return named
        if kind in ("variant", "option"):
            shape, children = self.graph.nodes[ref]
            payload_ref = self._case_payload(val, shape, children)
            if payload_ref is None:
                return val.tag
            if kind == "option":
                named[val.tag] = [self.encode(child, child_ref) for child, child_ref in self._children(val, ref)]
                return named
            return {val.tag: self.encode(val.payload, payload_ref)}
        raise _fail()

    def _encode_builtin(self, val: QValue, ref: str) -> Any:
        if ref == "Int" and isinstance(val, QInt):
            return val.value
        if ref == "Real" and isinstance(val, (QReal, QInt)):
            r = float(val.value)
            if math.isnan(r):  # not a Real value (docs/type-system.md §6.3.2)
                raise _fail()
            if math.isinf(r):
                return "Infinity" if r > 0 else "-Infinity"
            return r
        if ref == "Bool" and isinstance(val, QBool):
            return val.value
        if ref == "Char" and isinstance(val, QChar):
            return val.value
        if ref == "String" and isinstance(val, QString):
            return val.value
        if ref == "Ok":
            return None
        if ref == "Dynamic":
            ((component, witness),) = self._children(val, ref)
            out = {"@type": witness, "@value": None}
            self.roots.append(witness)
            self.nested.append((out, "@type", witness))
            out["@value"] = self.encode(component, witness)
            return out
        raise _fail()


@_shallow
def jsog_encode(dyn: QAutoVal) -> str:
    """Serializes a dynamic value as a version 1 document."""
    w = _Writer()
    w.scan(dyn, "Dynamic")
    if w.mixed:
        w.regroup(dyn, "Dynamic")
    if not isinstance(dyn, QAutoVal) or len(dyn.value.elements) != 1:
        raise _fail()
    root = w.graph.ref(dyn.type_val)
    w.roots.append(root)
    value = w.encode(dyn.value.elements[0], root)
    table, index = _canonical_table(w.graph.nodes, w.roots)

    def mapped(ref: TypeRef) -> TypeRef:
        return ref if isinstance(ref, str) else index[ref]

    for out, name, ref in w.nested:
        out[name] = mapped(ref)
    document = {"quest": FORMAT_VERSION, "types": table, "type": mapped(root), "value": value}
    # ASCII, with a \u escape for each byte above 127, as C writes it
    return json.dumps(document, separators=(",", ":"), allow_nan=False)
