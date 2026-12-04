"""The abstract types that modules export, by global name, for serializing
dynamic values (docs/dynamic.md §2.3).

A module's abstract type is closed: it is named through the global name space of
modules, as the module's canonical path, a dot, and the type's name
("geo/coord.P"). Its opaque type has one symbol id per global name in the
process, so that every environment that elaborates or imports the module (the
interpreter evaluates modules in environments of their own) agrees on it.
Elaborating a module records each abstract type it exports with its
representation, so that dynamic.extern can write a value of the type at its
representation, and dynamic.intern can check a recorded representation against
the module's. dynamic.intern also records the types of modules the program does
not link, as opaque types with the representations they were written with.

The self-hosted counterpart is questlang/modules/abstracttypes.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Optional

from quest.types.env import allocate_symbol_id
from quest.types import QType, QTypeVar


@dataclass
class ModuleAbstractType:
    """An abstract type (or abstract type operator) exported by a module.

    `linked` is false for a type read from a module the program does not link.
    `rep` is the type that implements a linked module's type (a type operator
    for an abstract type operator), once the module has been elaborated from its
    source. An unlinked type's representations are in `instances`: each pair is
    the arguments of an application (empty for a type) and the representation it
    was written with.
    """

    global_name: str
    type_var: QTypeVar
    linked: bool
    rep: Optional[QType] = None
    instances: list[tuple[tuple[QType, ...], QType]] = field(default_factory=list)


_SYMBOL_IDS: dict[str, int] = {}
_GLOBAL_NAMES: dict[int, str] = {}
_ABSTRACT_SYMBOL_IDS: set[int] = set()
_BY_SYMBOL: dict[int, ModuleAbstractType] = {}
_BY_NAME: dict[str, ModuleAbstractType] = {}


def abstract_type_symbol_id(global_name: str) -> int:
    """The symbol id of the opaque type of the module abstract type with this
    global name."""
    symbol_id = _SYMBOL_IDS.get(global_name)
    if symbol_id is None:
        symbol_id = _SYMBOL_IDS[global_name] = allocate_symbol_id()
        _ABSTRACT_SYMBOL_IDS.add(symbol_id)
        _GLOBAL_NAMES[symbol_id] = global_name
    return symbol_id


def renew_abstract_type_symbol_id(global_name: str) -> None:
    """Allocates global_name a new symbol id, which abstract_type_symbol_id
    gives from now on, with a name of its own, global_name#id, for its
    descriptors and abstract_type_global_name. A module declared again at the
    REPL is a new module, whose abstract types are not the old one's: values
    made at the old ones keep the old ids and names."""
    symbol_id = allocate_symbol_id()
    # The runtime compares abstract types by name: the new one's is its own,
    # as a package's path type's is (repr/descriptors)
    name = f"{global_name}#{symbol_id}"
    _SYMBOL_IDS[global_name] = _SYMBOL_IDS[name] = symbol_id
    _ABSTRACT_SYMBOL_IDS.add(symbol_id)
    _GLOBAL_NAMES[symbol_id] = name


def abstract_type_global_name(symbol_id: int) -> Optional[str]:
    """The global name a module abstract type's opaque type has its symbol id
    for (abstract_type_symbol_id), or None for any other symbol."""
    return _GLOBAL_NAMES.get(symbol_id)


def is_abstract_type_symbol(symbol_id: int) -> bool:
    """Whether a symbol id is that of a module abstract type's opaque type
    (abstract_type_symbol_id)."""
    return symbol_id in _ABSTRACT_SYMBOL_IDS


def _record(global_name: str, type_var: QTypeVar, linked: bool) -> ModuleAbstractType:
    entry = _BY_NAME.get(global_name)
    if entry is None or entry.type_var is not type_var or entry.linked != linked:
        # Elaborating the module's interface again (for another importer)
        # keeps the representation its source gave the same symbol
        same = entry is not None and entry.linked == linked and entry.type_var.symbol_id == type_var.symbol_id
        # A renewed type's own name (renew_abstract_type_symbol_id), which its
        # descriptors have too
        own_name = _GLOBAL_NAMES.get(type_var.symbol_id, global_name)
        entry = ModuleAbstractType(own_name, type_var, linked, entry.rep if same else None)
        _BY_NAME[global_name] = entry
    _BY_SYMBOL[type_var.symbol_id] = entry
    return entry


def register_exported_abstract_type(global_name: str, type_var: QTypeVar) -> None:
    """Records an abstract type that a module the program links exports."""
    _record(global_name, type_var, linked=True)


def register_abstract_type_representation(global_name: str, type_var: QTypeVar, rep: QType) -> None:
    """Records the representation of an exported abstract type, from the
    module's source."""
    _record(global_name, type_var, linked=True).rep = rep


def register_unlinked_abstract_type(global_name: str, type_var: QTypeVar) -> ModuleAbstractType:
    """Records an abstract type read from a module the program does not link."""
    return _record(global_name, type_var, linked=False)


def abstract_type_by_symbol(symbol_id: int) -> Optional[ModuleAbstractType]:
    return _BY_SYMBOL.get(symbol_id)


def abstract_type_by_name(global_name: str) -> Optional[ModuleAbstractType]:
    return _BY_NAME.get(global_name)


def module_abstract_types(canon: str) -> list[ModuleAbstractType]:
    """The abstract types the module with canonical name canon exports, with
    their representations, by name."""
    prefix = canon + "."
    return sorted(
        (e for name, e in _BY_NAME.items() if e.linked and e.rep is not None and name.startswith(prefix)
         and "." not in name[len(prefix):]),
        key=lambda e: e.global_name,
    )
