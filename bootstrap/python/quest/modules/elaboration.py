"""The elaboration of interfaces, modules, and imports: Cardelli's module
system (docs/modules.md).

- Interface declarations with type formals, manifest types, and value
  signatures.
- Module definitions with conformance checking (type equality, subkinding,
  subtyping).
- Information hiding via opaque type variables for abstract interface types.
- Top-level and module-level import resolution.

The self-hosted counterpart is questlang/modules/elaboration.
"""

from __future__ import annotations

from pathlib import Path
from typing import Callable, Optional

import quest.syntax.ast as ast
from quest.common.diagnostics import (
    Diagnostic,
    DiagnosticLabel,
    QuestCompilerError,
    QuestTypeError,
    at_import,
    diagnostic_of,
)
from quest.common.location import read_source
from quest.typechecker.checks import check_binder
from quest.typechecker.elaborate_types import (
    elaborate_kind,
    elaborate_kind_binding,
    elaborate_type,
    elaborate_type_binding,
    elaborate_type_binding_group,
)
from quest.types.env import (
    Environment,
    Scope,
    TypeSymbol,
    ValueSymbol,
)
from quest.types.model import alias_reference
from quest.types.symbols import KindSymbol
from quest.modules.units import UnitKind
from quest.modules.resolution import resolve_module
from quest.modules.paths import (
    declared_module_name,
    is_c_compilation_mode,
    resolve_object_file,
)
from quest.typechecker.typed_ast import (
    TypedBinding,
    TypedDefKind,
    TypedLetType,
    TypedLetTypeGroup,
    TypedImport,
    TypedImportItem,
    TypedInterface,
    TypedModule,
)
from quest.types import (
    TYPE_KIND,
    KindError,
    QExternalType,
    QRecordField,
    QRecordType,
    QType,
    QTypeVar,
    check_kind,
    is_subkind,
    is_subtype,
    is_type_equal,
)


# The loader and the checker are above this module: they load and check units by
# elaborating them here, and it calls back to them to load the units that
# imports name and to check a module's bindings. Each registers its functions
# when it is imported (register_unit_loader, register_binding_elaborator).
class _Hooks:
    load_interface: Optional[Callable[[str, Environment], Scope]] = None
    load_module: Optional[Callable[[str, str, Environment], TypedModule]] = None
    elaborate_binding: Optional[Callable[[ast.BindingNode, Environment, int], TypedBinding]] = None


_hooks = _Hooks()


def register_unit_loader(
    load_interface_fn: Callable[[str, Environment], Scope],
    load_module_fn: Callable[[str, str, Environment], TypedModule],
) -> None:
    """Registers the loader's functions (quest.modules.loader), which
    load_interface and load_module call."""
    _hooks.load_interface = load_interface_fn
    _hooks.load_module = load_module_fn


def register_binding_elaborator(
    elaborate_binding_fn: Callable[[ast.BindingNode, Environment, int], TypedBinding],
) -> None:
    """Registers the checker's elaboration of a binding
    (quest.typechecker.typecheck), which checks modules' bodies."""
    _hooks.elaborate_binding = elaborate_binding_fn


def load_interface(name: str, env: Environment) -> Scope:
    """Loads interface `name`, as imported from env.current_dir, with the
    registered loader."""
    assert _hooks.load_interface is not None, "no unit loader is registered (import quest.modules.loader)"
    return _hooks.load_interface(name, env)


def load_module(name: str, expected_interface: str, env: Environment) -> TypedModule:
    """Loads module `name`, as imported from env.current_dir, with the
    registered loader."""
    assert _hooks.load_module is not None, "no unit loader is registered (import quest.modules.loader)"
    return _hooks.load_module(name, expected_interface, env)


def build_record_type_from_scope(scope: Scope, provenance: Optional[str] = None) -> QRecordType:
    """Constructs a QRecordType matching the values exposed by a module or
    interface scope."""
    fields = [
        QRecordField(name=name, type_val=sym.type_val, is_var=sym.is_var)
        for name, sym in scope.values.items()
    ]
    return QRecordType(tuple(fields), provenance=provenance)


def require_sound_import(scope: Scope, iface_path: str, importer_is_unsound: bool) -> None:
    """Refuses an import of an unsound interface by a sound module or by a
    program, which is implicitly sound (docs/modules.md §4.4). An interface may
    import one, since only operations, not types, can compromise soundness."""
    if scope.is_unsound and not importer_is_unsound:
        raise QuestTypeError(f"The unsound interface '{iface_path}' may be imported only by an unsound module")


def import_interface(iface_path: str, local_name: str, env: Environment) -> Scope:
    """Returns the interface an import names by iface_path, binding it to
    local_name (and iface_path) in env.

    The path is resolved from env.current_dir, so an earlier import's binding of
    the same local name (`Counter` for both `counter.int.quest` and
    `util/counter.int.quest`) does not stand in for it (docs/modules.md §2.3).
    """
    scope = load_interface(iface_path, env)
    env.register_interface(local_name, scope)
    if iface_path != local_name:
        env.register_interface(iface_path, scope)
    return scope


def elaborate_interface(decl: ast.InterfaceDecl, env: Environment) -> TypedInterface:
    """Elaborates an interface declaration into a specification scope and
    TypedInterface."""
    import_scope = Scope(name=f"interface_imports_{decl.name}", parent=env.current_scope)
    interface_scope = Scope(name=f"interface_{decl.name}", parent=import_scope)
    interface_scope.module_name = decl.name
    interface_scope.is_unsound = decl.is_unsound

    # 1. Resolve imports into import_scope (available for signatures, not
    #    exported by interface)
    for imp in decl.imports:
        with at_import(imp.offset, env.source_map):
            iface_path = imp.effective_interface_path
            source_interface_scope = import_interface(iface_path, imp.interface_name, env)

            if not imp.names:
                # Unaliased interface import / interface inheritance
                is_alias = imp.interface_path is not None and imp.interface_name != imp.effective_interface_path
                target_scope = import_scope if is_alias else interface_scope
                for type_name, type_sym in source_interface_scope.types.items():
                    target_scope.declare_type(type_sym)
                for kind_name, kind_sym in source_interface_scope.kinds.items():
                    target_scope.declare_kind(kind_sym)
            else:
                for name, mod_path in zip(imp.names, imp.effective_module_paths):
                    type_symbol = source_interface_scope.lookup_type_local(name)
                    if type_symbol is not None:
                        interface_scope.declare_type(type_symbol)
                        continue
                    value_symbol = source_interface_scope.lookup_value_local(name)
                    if value_symbol is not None:
                        interface_scope.declare_value(value_symbol)
                        continue
                    kind_symbol = source_interface_scope.lookup_kind_local(name)
                    if kind_symbol is not None:
                        interface_scope.declare_kind(kind_symbol)
                        continue

                    mod_scope = None
                    if (
                        env.units.typed_module(mod_path) is not None
                        or env.units.is_precompiled(mod_path)
                        or resolve_module(mod_path, env).source is not None
                        or resolve_object_file(mod_path, env.current_dir, env.include_paths) is not None
                    ):
                        try:
                            typed_mod = load_module(mod_path, iface_path, env)
                            mod_scope = typed_mod.scope
                        except (QuestCompilerError, OSError) as err:
                            if env.sink is not None:
                                if isinstance(err, QuestCompilerError):
                                    env.sink.emit(diagnostic_of(err))
                                else:
                                    env.sink.emit(Diagnostic.make_from_exception(err, 0))
                            mod_scope = None

                    registered_scope = (
                        mod_scope if mod_scope is not None
                        else separately_compiled_module_scope(mod_path, source_interface_scope, env)
                    )
                    env.register_module(name, registered_scope)
                    if mod_path != name:
                        env.register_module(mod_path, registered_scope)
                    mod_type = build_record_type_from_scope(
                        registered_scope, provenance=name
                    )
                    import_scope.declare_value(ValueSymbol(name=name, type_val=mod_type))

    # 2. Elaborate signatures in a child scope of the interface, where
    #    'external' is refused, as it is everywhere but in an unsound module.
    #    A name may be declared once in each of the interface's namespaces
    #    (values, types, kinds); a module could not implement both of two
    #    members of one name, and C could not declare both
    declared: dict[str, set[str]] = {"Value": set(), "Type": set(), "Kind": set()}

    def declare_once(space: str, name: str, offset: int) -> None:
        if name in declared[space]:
            what = f"'{name}'" if space == "Value" else f"{space} '{name}'"
            raise QuestTypeError(f"{what} is declared more than once in interface '{decl.name}'", offset=offset)
        declared[space].add(name)

    saved_scope = env.current_scope
    saved_unsound = env.in_unsound_module
    env.current_scope = interface_scope
    env.in_unsound_module = False
    try:
        for sig in decl.signatures:
            match sig:
                case ast.TypeFormal(name=name, bound=bound):
                    declare_once("Type", name, sig.offset)
                    bound_kind = elaborate_kind(bound, env) if bound else TYPE_KIND
                    symbol_id = env.fresh_symbol_id()
                    type_symbol = TypeSymbol(name=name, symbol_id=symbol_id, kind=bound_kind, definition=None)
                    interface_scope.declare_type(type_symbol)

                case ast.TypeBinding():
                    declare_once("Type", sig.name, sig.offset)
                    type_symbol = elaborate_type_binding(sig, env)
                    interface_scope.declare_type(type_symbol)

                case ast.TypeBindingGroup():
                    for member in sig.bindings:
                        declare_once("Type", member.name, member.offset)
                    for type_symbol in elaborate_type_binding_group(sig, env):
                        interface_scope.declare_type(type_symbol)

                case ast.FieldSig(name=field_name, type_sig=type_sig, mode=mode):
                    if field_name:
                        declare_once("Value", field_name, sig.offset)
                        check_binder(field_name, sig.offset)
                        val_type = elaborate_type(type_sig, env)
                        val_symbol = ValueSymbol(
                            name=field_name,
                            type_val=val_type,
                            is_var=(mode == ast.ParamMode.VAR),
                            is_out=(mode == ast.ParamMode.OUT),
                        )
                        interface_scope.declare_value(val_symbol)

                case ast.DefKindBinding():
                    declare_once("Kind", sig.name, sig.offset)
                    kind_symbol = elaborate_kind_binding(sig, env)
                    interface_scope.declare_kind(kind_symbol)
    finally:
        env.current_scope = saved_scope
        env.in_unsound_module = saved_unsound

    env.register_interface(decl.name, interface_scope)
    return TypedInterface(name=decl.name, signatures=(), scope=interface_scope, offset=decl.offset)


def extract_module_external_types(src: Optional[Path]) -> dict[str, QType]:
    """Extracts external type declarations (Let T = external "...") from a
    module source file."""
    if src is None or not src.is_file():
        return {}
    try:
        source_text = read_source(src)
        from quest.syntax.grammar import parse_quest_program
        from quest.common.location import SourceMap
        from quest.syntax.tokenizer import Tokenizer

        source_map = SourceMap(source_text, src.name)
        tokens = Tokenizer(source_text, str(src)).tokenize_all()
        prog = parse_quest_program(tokens, source_map)
        if isinstance(prog, ast.Program) and len(prog.phrases) == 1:
            decl = prog.phrases[0]
            if isinstance(decl, ast.ModuleDecl):
                defs: dict[str, QType] = {}
                for b in decl.bindings:
                    if isinstance(b, ast.TypeBinding) and isinstance(b.type_val, ast.TypeExternal):
                        defs[b.name] = QExternalType(name=f"{decl.name}.{b.name}", c_type=b.type_val.c_type)
                return defs
    except Exception:
        pass
    return {}


def separately_compiled_module_scope(mod_path: str, interface_scope: Scope, env: Environment) -> Scope:
    """Returns the export scope of a module known only through its interface
    (separate compilation).

    Each module gets its own opaque copies of the interface's abstract types,
    exactly as elaborating its source would, so that two modules implementing
    one interface never share an abstract type.
    """
    resolved = resolve_module(mod_path, env)
    src = resolved.source
    canon = resolved.canonical_name
    unit = env.units.unit(UnitKind.MODULE, canon)
    mod_scope = unit.typed_module.scope if unit.typed_module is not None else unit.export_scope
    if mod_scope is None:
        concrete_defs = extract_module_external_types(src)
        mod_scope = create_module_export_scope(
            declared_module_name(src, mod_path), canon, interface_scope, env, concrete_defs=concrete_defs
        )
        unit.export_scope = mod_scope
    env.register_module(mod_path, mod_scope)
    return mod_scope


def create_module_export_scope(
    module_name: str,
    canon: str,
    target_interface_scope: Scope,
    env: Environment,
    concrete_defs: Optional[dict[str, QType]] = None,
) -> Scope:
    """Creates the exported scope for a module conforming to an interface scope.

    canon is the module's canonical name. Each abstract type's opaque type has
    the symbol id of its global name, canon.T, in every environment
    (docs/dynamic.md §2.3).
    """
    from quest.modules.abstract_types import abstract_type_symbol_id, register_exported_abstract_type

    module_export_scope = Scope(name=f"module_export_{module_name}")
    module_export_scope.module_name = module_name
    export_type_subst: dict[int, QType] = {}

    # The abstract types first, since a manifest type or a later abstract
    # type's POWER bound may mention one
    abstract_symbols: dict[str, TypeSymbol] = {}
    for type_name, interface_type_symbol in target_interface_scope.types.items():
        if interface_type_symbol.definition is None:
            export_sym_id = abstract_type_symbol_id(f"{canon}.{type_name}")
            if (
                concrete_defs is not None
                and type_name in concrete_defs
                and isinstance(concrete_defs[type_name], QExternalType)
            ):
                ext_def: Optional[QType] = concrete_defs[type_name]
            else:
                ext_def = None
            exported_kind = (
                interface_type_symbol.kind.substitute(export_type_subst)
                if interface_type_symbol.kind is not None
                else None
            )
            opaque_type_symbol = TypeSymbol(
                name=type_name,
                symbol_id=export_sym_id,
                kind=exported_kind,
                definition=ext_def,
            )
            abstract_symbols[type_name] = opaque_type_symbol
            opaque_type = QTypeVar(
                name=f"{module_name}.{type_name}",
                symbol_id=export_sym_id,
                bound=exported_kind,
            )
            export_type_subst[interface_type_symbol.symbol_id] = opaque_type
            if ext_def is None:
                register_exported_abstract_type(f"{canon}.{type_name}", opaque_type)
    # Then every type, in the interface's order: a manifest one with the opaque
    # types in its definition, as the values' types have them
    for type_name, interface_type_symbol in target_interface_scope.types.items():
        if interface_type_symbol.definition is None:
            module_export_scope.declare_type(abstract_symbols[type_name])
        else:
            manifest_type_symbol = TypeSymbol(
                name=type_name,
                symbol_id=env.fresh_symbol_id(),
                kind=interface_type_symbol.kind.substitute(export_type_subst),
                definition=interface_type_symbol.definition.substitute(export_type_subst),
            )
            module_export_scope.declare_type(manifest_type_symbol)

    for val_name, interface_val_symbol in target_interface_scope.values.items():
        exported_val_type = interface_val_symbol.type_val.substitute(export_type_subst)
        module_export_scope.declare_value(
            ValueSymbol(
                name=val_name,
                type_val=exported_val_type,
                is_var=interface_val_symbol.is_var,
                is_out=interface_val_symbol.is_out,
            )
        )

    return module_export_scope


def _register_abstract_types(canon: str, export_scope: Scope, internal_scope: Scope) -> None:
    """Records the abstract types a module exports with their representations
    (docs/dynamic.md §2.3)."""
    from quest.modules.abstract_types import register_abstract_type_representation

    for type_name, export_sym in export_scope.types.items():
        internal_sym = internal_scope.types.get(type_name)
        if export_sym.definition is not None or internal_sym is None or internal_sym.definition is None:
            continue
        type_var = QTypeVar(name=f"{export_scope.module_name}.{type_name}", symbol_id=export_sym.symbol_id,
                            bound=export_sym.kind)
        register_abstract_type_representation(f"{canon}.{type_name}", type_var, internal_sym.definition)


class _ModuleView:
    """A module's view of its interface's manifest types and kinds, which it
    need not repeat (Typeful Programming section 7.2): a scope, the parent of
    the module's own, with a copy of each. A copy that mentions some of the
    interface's abstract types has the module's definitions of them in their
    place, and is declared once the module has defined them all
    (declare_defined), so that in the module, after Let T = Int, the
    interface's Def Pair = Tuple a: T b: T end is Tuple a: Int b: Int end;
    before it, Pair is undefined there."""

    def __init__(self, name: str, target_interface_scope: Scope, env: Environment):
        self.env = env
        self.view = Scope(name=f"module_view_{name}", parent=env.base_scope)
        self.abstract = {
            type_name: sym.symbol_id
            for type_name, sym in target_interface_scope.types.items()
            if sym.definition is None
        }
        self.waiting: list[TypeSymbol | KindSymbol] = [
            sym for sym in target_interface_scope.types.values() if sym.definition is not None
        ]
        self.waiting += list(target_interface_scope.kinds.values())

    def declare_defined(self, internal_scope: Scope) -> None:
        """Declares in the view each waiting copy whose interface's abstract
        types the module has defined: at once, for one that mentions none, and
        after each of the module's bindings for the rest."""
        if not self.waiting:
            return
        subst: dict[int, QType] = {}
        undefined: set[int] = set()
        for type_name, symbol_id in self.abstract.items():
            found = internal_scope.lookup_type_local(type_name)
            if found is None:
                undefined.add(symbol_id)
            elif found.definition is not None:
                # As the module's own T refers to its definition: by name,
                # which is how its representation is matched with the
                # exported, opaque m.T
                subst[symbol_id] = alias_reference(found.name, found.symbol_id, found.definition)
            else:
                subst[symbol_id] = QTypeVar(name=found.name, symbol_id=found.symbol_id, bound=found.kind)
        still: list[TypeSymbol | KindSymbol] = []
        for sym in self.waiting:
            if isinstance(sym, TypeSymbol):
                if not undefined.isdisjoint(sym.definition._fv) or not undefined.isdisjoint(sym.kind._fv):
                    still.append(sym)
                else:
                    self.view.declare_type(TypeSymbol(
                        name=sym.name,
                        symbol_id=self.env.fresh_symbol_id(),
                        kind=sym.kind.substitute(subst),
                        definition=sym.definition.substitute(subst),
                    ))
            elif not undefined.isdisjoint(sym.kind._fv):
                still.append(sym)
            else:
                self.view.declare_kind(KindSymbol(
                    name=sym.name, symbol_id=self.env.fresh_symbol_id(), kind=sym.kind.substitute(subst)
                ))
        self.waiting = still


def _declare_module_once(decl: ast.ModuleDecl, canon: str, env: Environment) -> bool:
    """Records that the module canon is declared at decl, or fails if it was
    declared already in this session: the two would be one unit, with one
    export scope and one record, so the second is reported, with a label at
    the first. Returns whether an earlier session declared it, which a REPL
    input that declares it again replaces."""
    redeclared = env.units.ever_declared(canon)
    first = env.units.declaration(canon)
    if first is not None:
        source_map, offset = first
        error = QuestTypeError(f"Module '{decl.name}' is declared more than once", offset=decl.offset)
        label = DiagnosticLabel(offset, 6, "first declared here", is_primary=False, source_map=source_map)
        error.import_labels = (label,)
        raise error
    env.units.declare(canon, env.source_map, decl.offset)
    return redeclared


def elaborate_module(
    decl: ast.ModuleDecl,
    env: Environment,
    binding_elaborator: Optional[Callable[[ast.BindingNode, Environment, int], TypedBinding]] = None,
) -> TypedModule:
    """Elaborates a module declaration, module m: I import ... bindings end,
    checks it against its interface I, and declares m.

    A module is a set of bindings that the code outside sees only through the
    module's interface. Its elaboration has four steps, numbered in the code:

    1. A module sees only what it imports. Its scope's parent is env.base_scope,
       which holds the built-in types and operators, rather than the scope it is
       declared in or the standard library's modules (Cardelli §11.3), and its
       imports are declared into that scope.
    2. Its bindings are elaborated there, as any bindings are, by
       binding_elaborator (the type checker's, passed in or registered, since
       this module is below the checker).
    3. The module must conform to its interface. It must define every type the
       interface leaves abstract, with a kind that fits its bound, and none that
       the interface defines (Def T = ...), which the module has from its view
       of the interface (_ModuleView). It must define every value, with a type that is a subtype of the
       interface's, in which the interface's abstract types are replaced by the
       module's definitions, since inside the module they are known.
    4. What the outside sees is built from the interface, not from the module.
       The export scope holds the interface's values and types, with each
       abstract type replaced by a new opaque type, m.T, whose definition is
       withheld (except for an external C type, which code generation needs).
       This is where information hiding happens: code outside cannot tell m.T
       from any other type, so it can use m.T's values only through m's
       operations. The opaque type's symbol is derived from m's canonical name
       (its name however an importer spells its path), so it is the same type in
       every unit that imports m, and the export scope is kept with m's unit, so
       that they all share it.

    Finally m is declared as a value, a record of its exported values, from
    which m.f selects.
    """
    redeclared = _declare_module_once(decl, resolve_module(decl.name, env).canonical_name, env)
    target_interface_scope = env.lookup_interface(decl.interface_name)
    if target_interface_scope is None:
        target_interface_scope = load_interface(decl.interface_name, env)
    if target_interface_scope.is_unsound and not decl.is_unsound:
        raise QuestTypeError(
            f"The unsound interface '{decl.interface_name}' may be implemented only by an unsound module",
            offset=decl.offset,
        )

    own = _ModuleView(decl.name, target_interface_scope, env)
    module_internal_scope = Scope(name=f"module_internal_{decl.name}", parent=own.view)
    own.declare_defined(module_internal_scope)

    # 1. Resolve imports into module_internal_scope
    import_symbols: list[list[Optional[ValueSymbol]]] = []
    for imp in decl.imports:
        symbols: list[Optional[ValueSymbol]] = []
        import_symbols.append(symbols)
        with at_import(imp.offset, env.source_map):
            iface_path = imp.effective_interface_path
            source_interface_scope = import_interface(iface_path, imp.interface_name, env)
            require_sound_import(source_interface_scope, iface_path, decl.is_unsound)

            if not imp.names:
                for type_name, type_sym in source_interface_scope.types.items():
                    module_internal_scope.declare_type(type_sym)
                for kind_name, kind_sym in source_interface_scope.kinds.items():
                    module_internal_scope.declare_kind(kind_sym)
            else:
                for local_name, mod_path in zip(imp.names, imp.effective_module_paths):
                    symbols.append(None)
                    if local_name == mod_path:
                        type_symbol = source_interface_scope.lookup_type_local(local_name)
                        if type_symbol is not None:
                            module_internal_scope.declare_type(type_symbol)
                            continue
                        value_symbol = source_interface_scope.lookup_value_local(local_name)
                        if value_symbol is not None:
                            module_internal_scope.declare_value(value_symbol)
                            continue
                        kind_symbol = source_interface_scope.lookup_kind_local(local_name)
                        if kind_symbol is not None:
                            module_internal_scope.declare_kind(kind_symbol)
                            continue
                    if is_c_compilation_mode(env):
                        mod_scope = separately_compiled_module_scope(mod_path, source_interface_scope, env)
                        mod_type = build_record_type_from_scope(
                            mod_scope, provenance=local_name
                        )
                        registered_scope = mod_scope
                    else:
                        if env.units.typed_module(mod_path) is None:
                            load_module(mod_path, iface_path, env)
                        mod_scope = separately_compiled_module_scope(mod_path, source_interface_scope, env)
                        mod_type = build_record_type_from_scope(
                            mod_scope, provenance=local_name
                        )
                        registered_scope = mod_scope
                    env.register_module(mod_path, registered_scope)
                    if local_name != mod_path:
                        env.register_module(local_name, registered_scope)
                    symbols[-1] = ValueSymbol(name=local_name, type_val=mod_type)
                    module_internal_scope.declare_value(symbols[-1])

    # 2. Elaborate module internal bindings
    if binding_elaborator is None:
        binding_elaborator = _hooks.elaborate_binding

    saved_scope = env.current_scope
    saved_unsound = env.in_unsound_module
    saved_own = env.own_interface
    env.current_scope = module_internal_scope
    env.in_unsound_module = decl.is_unsound
    env.own_interface = (decl.interface_name, own.view, module_internal_scope)
    typed_bindings: list[TypedBinding] = []
    if decl.imports:
        from quest.typechecker.typed_ast import TypedImportItem
        typed_items = tuple(
            TypedImportItem(
                names=imp.names,
                interface_name=imp.interface_name,
                module_paths=imp.module_paths,
                interface_path=imp.interface_path,
                canonical_module_paths=tuple(
                    resolve_module(mod_path, env).canonical_name for mod_path in imp.effective_module_paths
                ),
                symbol_ids=tuple(s.symbol_id if s is not None else None for s in symbols),
            )
            for imp, symbols in zip(decl.imports, import_symbols)
        )
        typed_bindings.append(TypedImport(items=typed_items, offset=decl.offset))
    try:
        for b in decl.bindings:
            typed_b = binding_elaborator(b, env, 0)
            typed_bindings.append(typed_b)
            own.declare_defined(module_internal_scope)

        # 3. Conformance checking against interface. The interface's abstract
        # types, as the module defines them: the module must define each. Its
        # manifest types and kinds, which may mention them, are compared under
        # this substitution
        def satisfies_kind(type_name: str, mod_type_symbol: TypeSymbol, kind) -> None:
            if kind is None or mod_type_symbol.kind is None:
                return
            # A defined type has the interface's kind if it is a member of it
            # (for POWER(B), a subtype of B), whatever kind it was declared
            # with; an undefined one must have been declared with a subkind
            if mod_type_symbol.definition is not None:
                try:
                    check_kind(mod_type_symbol.definition, kind, env)
                    satisfies = True
                except KindError:
                    satisfies = False
            else:
                satisfies = is_subkind(mod_type_symbol.kind, kind, env)
            if not satisfies:
                raise QuestTypeError(
                    f"Type '{type_name}' in module '{decl.name}' does not satisfy "
                    f"kind bound from interface '{decl.interface_name}'",
                    offset=decl.offset,
                )

        type_subst: dict[int, QType] = {}
        for type_name, interface_type_symbol in target_interface_scope.types.items():
            if interface_type_symbol.definition is not None:
                continue
            mod_type_symbol = module_internal_scope.lookup_type_local(type_name)
            if mod_type_symbol is None:
                raise QuestTypeError(
                    f"Module '{decl.name}' does not implement required type '{type_name}' "
                    f"from interface '{decl.interface_name}'",
                    offset=decl.offset,
                )
            expected_kind = (
                interface_type_symbol.kind.substitute(type_subst)
                if interface_type_symbol.kind is not None
                else None
            )
            satisfies_kind(type_name, mod_type_symbol, expected_kind)
            type_subst[interface_type_symbol.symbol_id] = (
                mod_type_symbol.definition
                if mod_type_symbol.definition is not None
                else mod_type_symbol.type_val
            )
        # The interface's manifest types and kinds are the module's (Typeful
        # Programming section 7.2, _ModuleView), which therefore does not
        # define them again
        def repeated(name: str, what: str, offset: int) -> None:
            raise QuestTypeError(
                f"Module '{decl.name}' defines {what} '{name}', which its interface "
                f"'{decl.interface_name}' defines; a module does not repeat its interface's "
                "manifest definitions",
                offset=offset,
            )

        def check_type(member: TypedLetType) -> None:
            iface_sym = target_interface_scope.lookup_type_local(member.name)
            if iface_sym is not None and iface_sym.definition is not None:
                repeated(member.name, "type", member.offset)

        for typed_b in typed_bindings:
            if isinstance(typed_b, TypedLetType):
                check_type(typed_b)
            elif isinstance(typed_b, TypedLetTypeGroup):
                for member in typed_b.members:
                    check_type(member)
            elif isinstance(typed_b, TypedDefKind):
                if target_interface_scope.lookup_kind_local(typed_b.name) is not None:
                    repeated(typed_b.name, "kind", typed_b.offset)

        for val_name, interface_val_symbol in target_interface_scope.values.items():
            mod_val_symbol = module_internal_scope.lookup_value_local(val_name)
            if mod_val_symbol is None:
                raise QuestTypeError(
                    f"Module '{decl.name}' does not implement required value '{val_name}' "
                    f"from interface '{decl.interface_name}'",
                    offset=decl.offset,
                )
            expected_type = interface_val_symbol.type_val.substitute(type_subst)
            if not is_subtype(mod_val_symbol.type_val, expected_type, env):
                raise QuestTypeError(
                    f"Value '{val_name}' in module '{decl.name}' has type '{mod_val_symbol.type_val}', "
                    f"which is not a subtype of interface signature '{expected_type}'",
                    offset=decl.offset,
                )
            # A var member is written through the interface as well as read, so
            # it must be a var of the very type.
            if interface_val_symbol.is_var and not mod_val_symbol.is_var:
                raise QuestTypeError(
                    f"Value '{val_name}' in module '{decl.name}' is not a var, "
                    f"as interface '{decl.interface_name}' declares it",
                    offset=decl.offset,
                )
            if interface_val_symbol.is_var and not is_type_equal(mod_val_symbol.type_val, expected_type, env):
                raise QuestTypeError(
                    f"Var '{val_name}' in module '{decl.name}' has type '{mod_val_symbol.type_val}', "
                    f"not its interface's type '{expected_type}'",
                    offset=decl.offset,
                )
    finally:
        env.current_scope = saved_scope
        env.in_unsound_module = saved_unsound
        env.own_interface = saved_own

    # 4. Create exported module scope (strictly opaque for abstract interface
    #    types)
    canon = resolve_module(decl.name, env).canonical_name
    unit = env.units.unit(UnitKind.MODULE, canon)
    # A module declared again (in a later REPL input) gets an export scope of
    # its own, for its own interface
    module_export_scope = None if redeclared else unit.export_scope
    if module_export_scope is None:
        # Its abstract types are new too: what was made at the old ones keeps
        # their ids, and is not taken for the new ones' values
        if redeclared:
            from quest.modules.abstract_types import renew_abstract_type_symbol_id

            for type_name, interface_type_symbol in target_interface_scope.types.items():
                if interface_type_symbol.definition is None:
                    renew_abstract_type_symbol_id(f"{canon}.{type_name}")
        # An external type is named as extract_module_external_types names it,
        # and as runs that type modules through their interfaces have it
        # (module.T); in a unit file's compile, as its binding names it
        concrete_defs = {
            name: (
                QExternalType(name=f"{decl.name}.{name}", c_type=sym.definition.c_type)
                if isinstance(sym.definition, QExternalType) and not env.compiling_unit
                else sym.definition
            )
            for name, sym in module_internal_scope.types.items()
            if sym.definition is not None
        }
        module_export_scope = create_module_export_scope(
            decl.name, canon, target_interface_scope, env, concrete_defs=concrete_defs
        )
        unit.export_scope = module_export_scope
    else:
        for t_name, mod_type_sym in module_internal_scope.types.items():
            if t_name in module_export_scope.types and module_export_scope.types[t_name].definition is None:
                if isinstance(mod_type_sym.definition, QExternalType):
                    module_export_scope.types[t_name].definition = mod_type_sym.definition
    _register_abstract_types(canon, module_export_scope, module_internal_scope)

    env.register_module(decl.name, module_export_scope)

    rec_fields = tuple(
        QRecordField(name=v.name, type_val=v.type_val, is_var=v.is_var)
        for v in module_export_scope.values.values()
    )
    module_symbol = ValueSymbol(name=decl.name, type_val=QRecordType(fields=rec_fields, provenance=decl.name))
    env.current_scope.declare_value(module_symbol)

    return TypedModule(
        name=decl.name,
        interface_name=decl.interface_name,
        bindings=tuple(typed_bindings),
        scope=module_export_scope,
        offset=decl.offset,
        symbol_id=module_symbol.symbol_id,
    )


def elaborate_import(phrase: ast.ImportPhrase, env: Environment) -> TypedImport:
    """Elaborates a top-level import statement, loading interfaces/modules from
    BuiltinModuleRegistry or files."""
    typed_items: list[TypedImportItem] = []
    for item in phrase.items:
        with at_import(item.offset, env.source_map):
            iface_path = item.effective_interface_path
            local_iface_name = item.interface_name
            iface_scope = import_interface(iface_path, local_iface_name, env)
            require_sound_import(iface_scope, iface_path, False)

            if not item.names:
                # import : Interface
                # Direct interface import: bind interface types and kinds into
                # current scope
                for type_name, type_sym in iface_scope.types.items():
                    env.current_scope.declare_type(type_sym)
                for kind_name, kind_sym in iface_scope.kinds.items():
                    env.current_scope.declare_kind(kind_sym)
                typed_items.append(
                    TypedImportItem(
                        names=(),
                        interface_name=local_iface_name,
                        module_paths=(),
                        interface_path=item.interface_path,
                    )
                )
            else:
                # import mod1, mod2: Interface
                symbols: list[ValueSymbol] = []
                for local_mod_name, mod_path in zip(item.names, item.effective_module_paths):
                    if is_c_compilation_mode(env):
                        # In separate compilation mode, type the module via its
                        # interface without loading source
                        mod_scope = separately_compiled_module_scope(mod_path, iface_scope, env)
                        mod_type = build_record_type_from_scope(
                            mod_scope, provenance=local_mod_name
                        )
                        registered_scope = mod_scope
                    else:
                        if env.units.typed_module(mod_path) is None:
                            load_module(mod_path, iface_path, env)
                        mod_scope = separately_compiled_module_scope(mod_path, iface_scope, env)
                        mod_type = build_record_type_from_scope(
                            mod_scope, provenance=local_mod_name
                        )
                        registered_scope = mod_scope
                    env.register_module(mod_path, registered_scope)
                    if local_mod_name != mod_path:
                        env.register_module(local_mod_name, registered_scope)
                    symbols.append(ValueSymbol(name=local_mod_name, type_val=mod_type))
                    env.current_scope.declare_value(symbols[-1])
                typed_items.append(
                    TypedImportItem(
                        names=item.names,
                        interface_name=local_iface_name,
                        module_paths=item.module_paths,
                        interface_path=item.interface_path,
                        canonical_module_paths=tuple(
                            resolve_module(mod_path, env).canonical_name for mod_path in item.effective_module_paths
                        ),
                        symbol_ids=tuple(s.symbol_id for s in symbols),
                    )
                )

    return TypedImport(items=tuple(typed_items), offset=phrase.offset)
