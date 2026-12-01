"""Elaboration of types and kinds: types and kinds as written (ast.Type,
ast.Kind) become the checker's semantic ones (QType, QKind, types/model.py),
with every name resolved to its symbol, and type and kind declarations become
symbols in the environment's current scope.

The sections, by their banners: kinds (elaborate_kind); types (elaborate_type,
whose docstring describes the walk); and declarations, among them simultaneous
and mutually recursive groups (elaborate_type_binding_group,
elaborate_mutual_rec_type_group, elaborate_rec_type_operators;
docs/type-system.md §3.4). An error raises QuestTypeError or KindError at the
syntax at fault.

The self-hosted counterpart is questlang/typechecker/elaboratetypes."""

from __future__ import annotations

from typing import Any, Optional, Union

import quest.syntax.ast as ast
from quest.common.diagnostics import QuestTypeError
from quest.typechecker.checks import check_binder
from quest.typechecker.near_miss import type_help
from quest.types import (
    TYPE_KIND,
    alias_reference,
    KindError,
    QKind,
    QTypeKind,
    QPowerKind,
    QAllKind,
    QType,
    QTupleComponent,
    QTupleField,
    QTupleTypeFormal,
    QTupleTypeBinding,
    QTupleType,
    QRecordField,
    QRecordType,
    QVariantField,
    QVariantType,
    QOptionField,
    QOptionType,
    QParam,
    QFunType,
    QArrayType,
    QQuantifier,
    QAllType,
    QAutoType,
    QTypeFormal,
    QTypeFun,
    QTypeApp,
    QExceptionType,
    QRecType,
    QRecGroupType,
    QTypeVar,
    QAbstractType,
    QPathType,
    QExternalType,
    check_kind,
    check_kind_well_formed,
    check_type_contractive,
    synth_kind,
    type_app,
)
from quest.types.env import (
    Environment,
    KindSymbol,
    Scope,
    TypeSymbol,
    ValueSymbol,
)


def require_unsound_module(env: Environment, offset: int) -> None:
    """Refuses 'external' outside an unsound module: it gives a C entity
    whatever type it is declared with, which nothing checks (docs/modules.md
    §4.4)."""
    if not env.in_unsound_module:
        raise QuestTypeError("'external' may be used only in an unsound module", offset=offset)


# ============================================================================
# 1. Kind Elaboration
# ============================================================================

def own_view(env: Environment, name: str):
    """The module's view of interface name's manifest types and kinds, while
    the bindings of a module that implements it are elaborated: there I_Foo is
    the module's Foo, with the module's own types for the interface's abstract
    ones (modules/elaboration)."""
    own = env.own_interface
    if own is None or own[0] != name:
        return None
    scope = env.current_scope
    while scope is not None:
        if scope is own[2]:
            return own[1]
        scope = scope.parent
    return None


def elaborate_kind(ast_kind: ast.Kind, env: Environment) -> QKind:
    """Elaborates a syntactic AST Kind into a semantic QKind."""
    match ast_kind:
        case ast.KindType():
            return TYPE_KIND

        case ast.KindPower(bound=bound):
            bound_type = elaborate_type(bound, env)
            check_kind(bound_type, TYPE_KIND, env)
            return QPowerKind(bound=bound_type)

        case ast.KindAll(param_name=pname, param_kind=pkind, body_kind=bkind):
            param_kind_val = elaborate_kind(pkind, env)
            symbol_id = env.fresh_symbol_id()
            with env.scoped(f"kind_{pname}"):
                env.current_scope.declare_type(
                    TypeSymbol(name=pname, symbol_id=symbol_id, kind=param_kind_val)
                )
                body_kind_val = elaborate_kind(bkind, env)
            return QAllKind(
                param_name=pname,
                param_id=symbol_id,
                param_kind=param_kind_val,
                result_kind=body_kind_val,
            )

        case ast.KindId(name=name, offset=offset):
            sym = env.lookup_kind(name)
            if sym is None:
                raise KindError(f"Undefined kind '{name}'", offset=offset)
            # A kind definition is an abbreviation: its use is the kind it
            # stands for, already elaborated, so that every pass sees a POWER
            # or ALL kind as it is, without a kind environment
            return sym.kind

        case ast.KindManifest(interface_name=iface_name, kind_name=kname, offset=offset):
            interface_scope = env.lookup_interface(iface_name)
            if interface_scope is None:
                raise KindError(
                    f"Undefined interface '{iface_name}' in manifest kind "
                    f"'{iface_name}_{kname}'",
                    offset=offset,
                )
            view = own_view(env, iface_name)
            sym = (view.lookup_kind_local(kname) if view is not None else None) or interface_scope.lookup_kind(kname)
            if sym is None:
                raise KindError(
                    f"Undefined kind '{kname}' in interface '{iface_name}'",
                    offset=offset,
                )
            return sym.kind

        case _:
            raise KindError(f"Unsupported AST kind node '{ast_kind}'", offset=ast_kind.offset)


# ============================================================================
# 2. Type Elaboration
# ============================================================================

def elaborate_type(ast_type: ast.Type, env: Environment) -> QType:
    """Elaborates a type as written (an ast.Type) into the checker's semantic
    type (a QType).

    Annotations and type declarations are syntax, but the checker reasons about
    QTypes, in which every name has been resolved to its symbol, so that a type
    means the same thing wherever it is carried, even out of the scope it was
    written in. Elaboration is a recursive walk that resolves names in env,
    opens a scope for each construct that binds type names (a tuple with type
    components, a type operator, All, Auto, Rec), and checks some of what
    constructs require of their parts: that a field's type is a type of values
    (kind TYPE, not a type operator), and that a recursive type is contractive
    (its recursion passes through a constructor, so that it is not defined as
    itself). The kind of a declared type as a whole is checked by its
    declaration (elaborate_type_binding). A name with a definition (a type
    alias) becomes a QAliasType, which the checker sees through to its
    definition but which keeps the name written, for printing; a name without
    one (a type parameter, or an interface's abstract type) becomes a QTypeVar
    referring to its symbol.

    Most cases translate directly. The two that do not, names with paths and
    All, are explained where they are handled.
    """
    match ast_type:
        # A name T is looked up in scope. A path A.B.T names a type inside
        # something else, tried in this order:
        #
        # 1. A module or interface: walk the nested modules to T, which is an
        #    alias or a variable as above, named by its whole path. Modules come
        #    first, so a value of the same name does not hide a module's types.
        # 2. An immutable value x (or a field of one, x.y) whose type is a tuple
        #    with type components, such as Tuple A::TYPE f: A end: x.A is a path
        #    type, standing for whatever type x's component A is, unknown here.
        #    Such a component is how Quest hides a type behind a signature, and
        #    x.A lets code use values of that type without knowing it. Two path
        #    types are the same type when they have the same root symbol and
        #    component, so the root must be immutable: were x reassigned, x.A
        #    could change under code that relied on it. What x.A's bound (what
        #    is known of it) says of other components B is restated in terms of
        #    x.B, since outside the tuple only x.B names them. A component
        #    defined in the tuple's type (A = Int) is known, and its definition
        #    is returned instead.
        # 3. Otherwise the path is undefined.
        case ast.TypePath(path=path, offset=offset):
            if len(path) == 1:
                name = path[0]
                sym = env.lookup_type(name)
                if sym is None:
                    raise KindError(f"Undefined type '{name}'", offset=offset, help_text=type_help(env, name))
                if isinstance(sym, _RecOperatorSymbol):
                    raise sym.non_uniform_error(offset)
                if sym.definition is not None:
                    return alias_reference(name, sym.symbol_id, sym.definition)
                return QTypeVar(name=sym.name, symbol_id=sym.symbol_id, bound=sym.kind)

            if len(path) >= 2:
                # 1. Module or interface scope lookup
                mod_scope = env.lookup_module(path[0]) or env.lookup_interface(path[0])
                if mod_scope is not None:
                    # A scope holds only what its module or interface exports,
                    # and imports are not exported, so a longer path, such as
                    # hash.word.T for a word that util/hash imports, names
                    # nothing (as questlang/typechecker/elaboratetypes says)
                    if len(path) > 2:
                        raise KindError(
                            f"Undefined module/interface '{path[1]}' in type path '{'.'.join(path)}'",
                            offset=offset,
                        )
                    curr_scope = mod_scope
                    type_name = path[-1]
                    sym = curr_scope.lookup_type(type_name)
                    if sym is None:
                        raise KindError(
                            f"Undefined type '{type_name}' in module/interface '{path[-2]}'",
                            offset=offset,
                        )
                    if sym.definition is not None:
                        return alias_reference(".".join(path), sym.symbol_id, sym.definition)
                    var_name = (
                        f"{curr_scope.module_name}.{type_name}"
                        if curr_scope.module_name
                        else ".".join(path)
                    )
                    return QTypeVar(name=var_name, symbol_id=sym.symbol_id, bound=sym.kind)

                # 2. Value binding lookup for path-dependent types (e.g. x.A or
                #    x.y.A)
                val_sym = env.lookup_value(path[0])
                if val_sym is not None:
                    if val_sym.is_var:
                        raise KindError(
                            f"Cannot project type from mutable variable '{path[0]}'",
                            offset=offset,
                        )
                    curr_type = val_sym.type_val.evaluate_lazily(env)
                    curr_root_name = path[0]
                    curr_root_sym_id = val_sym.symbol_id
                    for seg in path[1:-1]:
                        if not isinstance(curr_type, QTupleType):
                            raise KindError(
                                f"Cannot project field '{seg}' from non-tuple type '{curr_type}'",
                                offset=offset,
                            )
                        field_comp = curr_type.get_field(seg)
                        if field_comp is None or not isinstance(field_comp, QTupleField):
                            raise KindError(
                                f"Tuple '{curr_root_name}' has no field named '{seg}'",
                                offset=offset,
                            )
                        curr_type = field_comp.type_val.evaluate_lazily(env)
                        curr_root_name = f"{curr_root_name}.{seg}"

                    type_name = path[-1]
                    if not isinstance(curr_type, QTupleType):
                        raise KindError(
                            f"Cannot project type from non-tuple type '{curr_type}'",
                            offset=offset,
                        )
                    comp = curr_type.get_field(type_name)
                    if comp is None:
                        raise KindError(
                            f"Tuple '{curr_root_name}' has no component named '{type_name}'",
                            offset=offset,
                        )
                    if isinstance(comp, QTupleTypeFormal):
                        subst = {
                            f.symbol_id: QPathType(
                                root_name=curr_root_name,
                                root_symbol_id=curr_root_sym_id,
                                field_name=f.name,
                                bound=f.bound,
                            )
                            for f in curr_type.type_formals
                            if f.symbol_id != comp.symbol_id
                        }
                        bound = comp.bound.substitute_types(subst)
                        return QPathType(
                            root_name=curr_root_name,
                            root_symbol_id=curr_root_sym_id,
                            field_name=type_name,
                            bound=bound,
                        )
                    elif isinstance(comp, QTupleTypeBinding):
                        subst = {
                            f.symbol_id: QPathType(
                                root_name=curr_root_name,
                                root_symbol_id=curr_root_sym_id,
                                field_name=f.name,
                                bound=f.bound,
                            )
                            for f in curr_type.type_formals
                        }
                        return comp.type_val.substitute(subst)
                    else:
                        raise KindError(
                            f"Component '{type_name}' of tuple '{curr_root_name}' is a value field, "
                            f"not a type component",
                            offset=offset,
                        )

                raise KindError(
                    f"Undefined identifier '{path[0]}' in type path '{'.'.join(path)}'",
                    offset=offset,
                )

        case ast.TypeInfix(left=left, op=op, right=right, offset=offset):
            left_type = elaborate_type(left, env)
            right_type = elaborate_type(right, env)
            if op == "->":
                return QFunType(params=(QParam("", left_type),), result_type=right_type)
            raise KindError(f"Unsupported infix type operator '{op}'", offset=offset)

        case ast.TypeTuple(fields=tup_fields):
            components: list[QTupleComponent] = []
            seen_values: set[str] = set()
            seen_types: set[str] = set()
            with env.scoped("tuple_sig"):
                for f in tup_fields:
                    match f:
                        case ast.TypeFormal(name=name, bound=bound):
                            if not name or name == "_":
                                raise KindError(
                                    "Type formal in tuple signature must have an identifier",
                                    offset=f.offset,
                                )
                            if name in seen_types:
                                raise KindError(f"Duplicate tuple type component '{name}'", offset=f.offset)
                            seen_types.add(name)
                            bound_kind = elaborate_kind(bound, env)
                            symbol_id = env.fresh_symbol_id()
                            env.current_scope.declare_type(
                                TypeSymbol(name=name, symbol_id=symbol_id, kind=bound_kind)
                            )
                            components.append(
                                QTupleTypeFormal(name=name, symbol_id=symbol_id, bound=bound_kind)
                            )

                        case ast.FieldSig(name=name, type_sig=type_sig, mode=mode):
                            check_binder(name, f.offset)
                            if name:
                                if name in seen_values:
                                    raise KindError(f"Duplicate tuple label '{name}'", offset=f.offset)
                                seen_values.add(name)
                            field_type = elaborate_type(type_sig, env)
                            check_kind(field_type, TYPE_KIND, env)
                            components.append(
                                QTupleField(
                                    name=name if name else None,
                                    type_val=field_type,
                                    is_var=(mode == ast.ParamMode.VAR),
                                )
                            )
                            if name:
                                env.current_scope.declare_value(
                                    ValueSymbol(
                                        name=name,
                                        type_val=field_type,
                                        is_var=(mode == ast.ParamMode.VAR),
                                        is_out=(mode == ast.ParamMode.OUT),
                                    )
                                )

                        case ast.TypeBinding() | ast.TypeBindingGroup():
                            # The members of a group are elaborated together,
                            # then declared together
                            for member, symbol, bound_kind in elaborate_tuple_type_bindings(f, env):
                                if member.name in seen_types:
                                    raise KindError(
                                        f"Duplicate tuple type component '{member.name}'", offset=member.offset
                                    )
                                seen_types.add(member.name)
                                env.current_scope.declare_type(symbol)
                                # Without a bound, a component is a type
                                # (checked), as a tuple value's says
                                components.append(
                                    QTupleTypeBinding(
                                        name=member.name, type_val=symbol.definition, bound=bound_kind or TYPE_KIND
                                    )
                                )

                        case ast.DefKindBinding(name=name, kind_val=kind_val):
                            k_val = elaborate_kind(kind_val, env)
                            env.current_scope.declare_kind(
                                KindSymbol(name=name, symbol_id=env.fresh_symbol_id(), kind=k_val)
                            )

                        case _:
                            raise KindError(f"Unexpected item in tuple signature: {f}")
            return QTupleType(tuple(components))

        case ast.TypeRecord(fields=rec_fields):
            seen_fields: set[str] = set()
            rec_list: list[QRecordField] = []
            for f in rec_fields:
                if f.name in seen_fields:
                    raise KindError(f"Duplicate record field '{f.name}'", offset=f.offset)
                seen_fields.add(f.name)
                rec_list.append(
                    QRecordField(
                        name=f.name,
                        type_val=elaborate_type(f.type_sig, env),
                        is_var=f.is_var,
                    )
                )
            return QRecordType(tuple(rec_list))

        case ast.TypeVariant(fields=var_fields):
            variants: list[QVariantField] = []
            seen_tags: set[str] = set()
            for v in var_fields:
                tag = v.tag
                if tag in seen_tags:
                    raise KindError(f"Duplicate variant tag '{tag}'", offset=v.offset)
                seen_tags.add(tag)
                variants.append(
                    QVariantField(
                        name=tag,
                        type_val=elaborate_type(v.type_sig, env) if v.type_sig else None,
                        is_var=v.is_var,
                    )
                )
            return QVariantType(tuple(variants))

        case ast.TypeOption(variants=opt_variants):
            options: list[QOptionField] = []
            seen_opts: set[str] = set()
            for opt in opt_variants:
                if opt.tag in seen_opts:
                    raise KindError(f"Duplicate option case '{opt.tag}'", offset=opt.offset)
                seen_opts.add(opt.tag)
                if not opt.payload_sig:
                    options.append(QOptionField(name=opt.tag, payload_type=None))
                else:
                    # A case's payload is a tuple type: it may have type
                    # components and var fields
                    payload = elaborate_type(ast.TypeTuple(fields=opt.payload_sig, offset=opt.offset), env)
                    options.append(QOptionField(name=opt.tag, payload_type=payload))
            return QOptionType(tuple(options))

        case ast.TypeFun(params=params, body=body):
            with env.scoped("type_fun"):
                formals: list[QTypeFormal] = []
                seen_formals: set[str] = set()
                for p in params:
                    if p.name in seen_formals:
                        raise KindError(f"Duplicate type parameter '{p.name}'", offset=p.offset)
                    seen_formals.add(p.name)
                    bound_kind = elaborate_kind(p.bound, env)
                    symbol_id = env.fresh_symbol_id()
                    env.current_scope.declare_type(
                        TypeSymbol(name=p.name, symbol_id=symbol_id, kind=bound_kind)
                    )
                    formals.append(QTypeFormal(name=p.name, symbol_id=symbol_id, bound=bound_kind))
                body_type = elaborate_type(body, env)
                return QTypeFun(params=tuple(formals), body=body_type)

        case ast.TypeApp(constructor=ctor, arguments=arguments):
            rec_operator = _rec_operator_named(ctor, env)
            if rec_operator is not None:
                return rec_operator.apply(tuple(elaborate_type(arg, env) for arg in arguments), ctor.offset)
            ctor_type = elaborate_type(ctor, env)
            args = tuple(elaborate_type(arg, env) for arg in arguments)
            if isinstance(ctor_type, QExceptionType):
                if len(args) != 1:
                    raise KindError(
                        f"Exception type constructor expects 1 argument, got {len(args)}",
                        offset=ctor.offset,
                    )
                check_kind(args[0], TYPE_KIND, env)
                return QExceptionType(payload_type=args[0])
            applied = type_app(ctor_type, args)
            # Synthesizing its kind checks each argument against its
            # parameter's kind (a bound's, substituted with the arguments
            # before it), which a type written for a value is otherwise never
            # checked for. A kind error is raised unlocated: it is the
            # application's
            try:
                synth_kind(applied, env)
            except KindError as error:
                if error.offset:
                    raise
                error.offset = ast_type.offset
                raise
            return applied

        # All(...) R lists type parameters (A::K or A <: B) and value parameters
        # (x: T) together, as a function's signature does. The parser makes each
        # a quantifier: a type parameter marked is_type, and a value parameter
        # with the kind POWER(T), the kind whose members are T's subtypes. Here
        # they part again: the type parameters become the quantifiers of an All
        # type and the value parameters the parameters of a function type,
        # giving All(A::K) Fun(x: T): R; with no type parameters, just the
        # function type, and with no value parameters (but some type
        # parameters), All(A::K) R.
        case ast.TypeAll(quantifiers=quants_ast, result_type=res_type):
            with env.scoped("all_type"):
                quants: list[QQuantifier] = []
                val_params: list[QParam] = []
                seen_tparams: set[str] = set()
                seen_vparams: set[str] = set()
                for q in quants_ast:
                    bound_kind = elaborate_kind(q.bound, env)
                    if q.is_type:
                        if q.name in seen_tparams:
                            raise KindError(f"Duplicate type parameter '{q.name}'", offset=q.offset)
                        seen_tparams.add(q.name)
                        symbol_id = env.fresh_symbol_id()
                        env.current_scope.declare_type(
                            TypeSymbol(name=q.name, symbol_id=symbol_id, kind=bound_kind)
                        )
                        quants.append(QQuantifier(name=q.name, symbol_id=symbol_id, bound=bound_kind))
                    elif isinstance(bound_kind, QPowerKind):
                        check_binder(q.name, q.offset)
                        if q.name:
                            if q.name in seen_vparams:
                                raise KindError(f"Duplicate parameter '{q.name}'", offset=q.offset)
                            seen_vparams.add(q.name)
                        # Value formal parameter: x : T (represented via
                        # Power(T))
                        val_type = bound_kind.bound
                        is_var = q.mode == ast.ParamMode.VAR
                        is_out = q.mode == ast.ParamMode.OUT
                        val_params.append(
                            QParam(name=q.name, type_val=val_type, is_var=is_var, is_out=is_out)
                        )
                        env.current_scope.declare_value(
                            ValueSymbol(name=q.name, type_val=val_type, is_var=is_var)
                        )
                    else:
                        if q.name in seen_tparams:
                            raise KindError(f"Duplicate type parameter '{q.name}'", offset=q.offset)
                        seen_tparams.add(q.name)
                        symbol_id = env.fresh_symbol_id()
                        env.current_scope.declare_type(
                            TypeSymbol(name=q.name, symbol_id=symbol_id, kind=bound_kind)
                        )
                        quants.append(QQuantifier(name=q.name, symbol_id=symbol_id, bound=bound_kind))
                body = elaborate_type(res_type, env)
                fn_body: QType = (
                    QFunType(params=tuple(val_params), result_type=body)
                    if (val_params or not quants_ast)
                    else body
                )
                if quants:
                    return QAllType(quantifiers=tuple(quants), body=fn_body)
                return fn_body

        case ast.TypeAuto(type_param=tparam, kind_bound=kbound, signature=signature):
            with env.scoped("auto_type"):
                kind_bound_val = elaborate_kind(kbound, env)
                param_name = tparam or "T"
                symbol_id = env.fresh_symbol_id()
                env.current_scope.declare_type(
                    TypeSymbol(name=param_name, symbol_id=symbol_id, kind=kind_bound_val)
                )
                seen_auto: set[str] = set()
                auto_fields: list[QRecordField] = []
                for f in signature:
                    if f.name:
                        if f.name in seen_auto:
                            raise KindError(f"Duplicate auto component '{f.name}'", offset=f.offset)
                        seen_auto.add(f.name)
                    auto_fields.append(
                        QRecordField(
                            name=f.name,
                            type_val=elaborate_type(f.type_sig, env),
                            is_var=(f.mode == ast.ParamMode.VAR),
                        )
                    )
                fields = tuple(auto_fields)
                return QAutoType(
                    type_param=param_name,
                    symbol_id=symbol_id,
                    kind_bound=kind_bound_val,
                    signature=fields,
                )

        case ast.TypeRec(var_name=vname, bound=bound_ast, body=body_ast):
            with env.scoped(f"rec_{vname}"):
                bound = elaborate_kind(bound_ast, env)
                symbol_id = env.fresh_symbol_id()
                env.current_scope.declare_type(
                    TypeSymbol(name=vname, symbol_id=symbol_id, kind=bound)
                )
                body = elaborate_type(body_ast, env)
                check_type_contractive(
                    body,
                    {symbol_id},
                    var_name=vname,
                    offset=body_ast.offset,
                    env=env,
                )
                return QRecType(
                    var_name=vname,
                    symbol_id=symbol_id,
                    bound=bound,
                    body=body,
                )

        case ast.TypeArray(element_type=elem):
            return QArrayType(elaborate_type(elem, env))

        # Var(T) and Out(T) are the types of locations passed to var and out
        # parameters, which only the checker makes; no value has one, so none
        # may be written (type-system.md §6.2.2). Mutability is written with
        # the var and out keywords of bindings, fields, and parameters.
        case ast.TypeVar(offset=offset):
            raise QuestTypeError(
                "A type may not be written 'Var(...)': declare the binding, field, or parameter 'var' instead",
                offset=offset,
            )

        case ast.TypeOut(offset=offset):
            raise QuestTypeError(
                "A type may not be written 'Out(...)': declare the parameter 'out' instead", offset=offset
            )

        case ast.TypeManifest(module_name=mname, type_name=tname, offset=offset):
            mod_scope = env.lookup_module(mname) or env.lookup_interface(mname)
            if mod_scope is None:
                raise KindError(
                    f"Undefined module/interface '{mname}' in manifest type "
                    f"'{mname}_{tname}'",
                    offset=offset,
                )
            view = own_view(env, mname)
            sym = (view.lookup_type_local(tname) if view is not None else None) or mod_scope.lookup_type(tname)
            if sym is None:
                raise KindError(
                    f"Undefined type '{tname}' in module/interface '{mname}'",
                    offset=offset,
                )
            if sym.definition is not None:
                return alias_reference(f"{mname}_{tname}", sym.symbol_id, sym.definition)
            return QTypeVar(
                name=f"{mname}_{tname}",
                symbol_id=sym.symbol_id,
                bound=sym.kind,
            )

        case ast.TypeExternal(c_type=c_type):
            require_unsound_module(env, ast_type.offset)
            return QExternalType(name="", c_type=c_type)

        case _:
            raise KindError(f"Unsupported AST type node '{ast_type}'", offset=ast_type.offset)


# ============================================================================
# 3. Type and Kind Declarations Elaboration
# ============================================================================

def elaborate_kind_binding(binding: ast.DefKindBinding, env: Environment) -> KindSymbol:
    """Elaborates a DEF K = Kind declaration and registers it in the current
    scope."""
    kind_val = elaborate_kind(binding.kind_val, env)
    check_kind_well_formed(kind_val, env)
    symbol = KindSymbol(name=binding.name, symbol_id=env.fresh_symbol_id(), kind=kind_val)
    return env.current_scope.declare_kind(symbol)


def _check_distinct_member_names(group: ast.TypeBindingGroup) -> None:
    """Rejects a simultaneous declaration that declares one name twice."""
    seen: set[str] = set()
    for member in group.bindings:
        if member.name in seen:
            raise KindError(
                f"Type '{member.name}' is declared more than once in one simultaneous declaration",
                offset=member.offset,
            )
        seen.add(member.name)


def tuple_type_binding_members(binding: ast.TypeBinding | ast.TypeBindingGroup) -> tuple[ast.TypeBinding, ...]:
    """Returns the type bindings declared by one component of a tuple or tuple
    type: the binding itself, or the members of a group."""
    if isinstance(binding, ast.TypeBindingGroup):
        _check_distinct_member_names(binding)
        return binding.bindings
    return (binding,)


def elaborate_tuple_type_bindings(
    binding: ast.TypeBinding | ast.TypeBindingGroup,
    env: Environment,
) -> list[tuple[ast.TypeBinding, TypeSymbol, Optional[QKind]]]:
    """Elaborates the type bindings one component of a tuple or tuple type
    declares, without declaring them in the tuple's scope: each member with its
    symbol and its declared bound, if any.

    The members of a group without Rec are elaborated simultaneously. Recursive
    ones, alone or in a group, are elaborated as anywhere else, in a scope of
    their own.
    """
    members = tuple_type_binding_members(binding)
    if members[0].is_rec:
        with env.scoped("tuple_rec_types"):
            if isinstance(binding, ast.TypeBindingGroup):
                symbols = elaborate_type_binding_group(binding, env)
            else:
                symbols = [elaborate_type_binding(binding, env)]
        for member, symbol in zip(members, symbols):
            # Like any type component, a recursive one must be a type unless it
            # declares a bound
            check_kind(symbol.definition, symbol.kind if member.bound is not None else TYPE_KIND, env)
        return [
            (member, symbol, symbol.kind if member.bound is not None else None)
            for member, symbol in zip(members, symbols)
        ]
    result: list[tuple[ast.TypeBinding, TypeSymbol, Optional[QKind]]] = []
    for member in members:
        m_type, bound_kind = _elaborate_tuple_type_binding(member, env)
        symbol = TypeSymbol(
            name=member.name,
            symbol_id=env.fresh_symbol_id(),
            kind=bound_kind or TYPE_KIND,
            definition=m_type,
        )
        result.append((member, symbol, bound_kind))
    return result


def _elaborate_tuple_type_binding(
    binding: ast.TypeBinding,
    env: Environment,
) -> tuple[QType, Optional[QKind]]:
    """Elaborates the definition of a type binding in a tuple type and its
    declared bound, if any."""
    bound_kind = elaborate_kind(binding.bound, env) if binding.bound else None
    m_type = elaborate_type(binding.type_val, env)
    check_kind(m_type, bound_kind or TYPE_KIND, env)
    return m_type, bound_kind


class _RecOperatorSymbol(TypeSymbol):
    """A recursive type operator (Let Rec T(A::K) = ...) while its definition is
    elaborated. There it may occur only applied to exactly its own parameters,
    as T(A), which stands for the variable of the recursive type the operator
    returns (uniform recursion)."""

    def __init__(self, name: str, symbol_id: int, kind: QKind, formals: tuple[QTypeFormal, ...], rec_var: QTypeVar):
        super().__init__(name=name, symbol_id=symbol_id, kind=kind)
        self.formals = formals
        self.rec_var = rec_var

    def apply(self, args: tuple[QType, ...], offset: int) -> QTypeVar:
        """The recursive variable, for an application of the operator to exactly
        its parameters."""
        if len(args) != len(self.formals) or not all(
            isinstance(arg, QTypeVar) and arg.symbol_id == formal.symbol_id for arg, formal in zip(args, self.formals)
        ):
            raise self.non_uniform_error(offset)
        return self.rec_var

    def non_uniform_error(self, offset: int) -> KindError:
        params = " ".join(formal.name for formal in self.formals)
        return KindError(
            f"Recursive type '{self.name}' must be applied to exactly its parameters, as {self.name}({params}), in "
            f"its definition; non-uniform recursion is not supported",
            offset=offset,
        )


def _rec_operator_named(ctor: ast.Type, env: Environment) -> Optional[_RecOperatorSymbol]:
    """The recursive type operator a type application applies, if it is one
    being defined."""
    if isinstance(ctor, ast.TypePath) and len(ctor.path) == 1:
        sym = env.lookup_type(ctor.path[0])
        if isinstance(sym, _RecOperatorSymbol):
            return sym
    return None


def _operator_kind(formals: list[QTypeFormal] | tuple[QTypeFormal, ...], result_kind: QKind) -> QKind:
    """The kind of a type operator with the given parameters and result kind:
    ALL(X::K) ... result_kind."""
    kind = result_kind
    for formal in reversed(formals):
        kind = QAllKind(param_name=formal.name, param_id=formal.symbol_id, param_kind=formal.bound, result_kind=kind)
    return kind


def _is_rec_type_operator(binding: ast.TypeBinding) -> bool:
    """Whether a recursive type declaration declares a type operator: Let Rec
    T(A::K) = ..., which the parser makes Let Rec T = Fun(A::K) ...."""
    return isinstance(binding.type_val, ast.TypeFun)


def elaborate_rec_type_operators(members: list[ast.TypeBinding], env: Environment) -> list[TypeSymbol]:
    """Elaborates recursive type operators, alone or as a group, into their
    symbols, without declaring them.

    Let Rec T(A::K) = Body means Fun(A::K) Rec(T) Body, with T(A) in Body
    standing for the recursive variable. The members of a group must take the
    same parameters, which they share: Let Rec T(A::K) = B1 and U(A::K) = B2
    makes T Fun(A::K) Rec(T) B1 and U Fun(A::K) Rec(U) B2, as one group of the
    two recursive types.
    """
    shapes: list[tuple[tuple[ast.TypeFormal, ...], Optional[ast.Kind], ast.Type]] = []
    for member in members:
        if not isinstance(member.type_val, ast.TypeFun):
            raise _different_params_error(members[0], member)
        if member.bound is not None:
            raise KindError(
                f"Recursive type operator '{member.name}' must be declared with its parameters, as "
                f"{member.name}(A::K) :: K' = ..., not with a bound and Fun",
                offset=member.offset,
            )
        fun = member.type_val
        shapes.append((fun.params, fun.result_kind, fun.body))
    first_params = shapes[0][0]
    for member, (params, _, _) in zip(members, shapes):
        if [p.name for p in params] != [p.name for p in first_params]:
            raise _different_params_error(members[0], member)

    with env.scoped(f"rec_operator_{members[0].name}"):
        formals: list[QTypeFormal] = []
        for idx, param in enumerate(first_params):
            bound = elaborate_kind(param.bound, env)
            for member, (params, _, _) in zip(members[1:], shapes[1:]):
                if elaborate_kind(params[idx].bound, env) != bound:
                    raise _different_params_error(members[0], member)
            symbol_id = env.fresh_symbol_id()
            env.current_scope.declare_type(TypeSymbol(name=param.name, symbol_id=symbol_id, kind=bound))
            formals.append(QTypeFormal(name=param.name, symbol_id=symbol_id, bound=bound))
        params = tuple(formals)

        operators: list[_RecOperatorSymbol] = []
        for member, (_, result_kind_ast, _) in zip(members, shapes):
            result_kind = elaborate_kind(result_kind_ast, env) if result_kind_ast is not None else TYPE_KIND
            check_kind_well_formed(result_kind, env)
            rec_var = QTypeVar(name=member.name, symbol_id=env.fresh_symbol_id(), bound=result_kind)
            operator = _RecOperatorSymbol(
                name=member.name,
                symbol_id=env.fresh_symbol_id(),
                kind=_operator_kind(params, result_kind),
                formals=params,
                rec_var=rec_var,
            )
            operators.append(env.current_scope.declare_type(operator))

        rec_ids = {operator.rec_var.symbol_id for operator in operators}
        entries: list[tuple[str, int, QKind, QType]] = []
        for member, operator, (_, _, body_ast) in zip(members, operators, shapes):
            body = elaborate_type(body_ast, env)
            check_kind(body, operator.rec_var.bound, env)
            check_type_contractive(body, rec_ids, var_name=member.name, offset=member.offset, env=env)
            entries.append((member.name, operator.rec_var.symbol_id, operator.rec_var.bound, body))

    if len(entries) == 1:
        name, rec_id, bound, body = entries[0]
        recursive_types: list[QType] = [QRecType(var_name=name, symbol_id=rec_id, bound=bound, body=body)]
    else:
        recursive_types = list(QRecGroupType(bindings=tuple(entries), active_index=0).siblings())
    return [
        TypeSymbol(
            name=operator.name,
            symbol_id=operator.symbol_id,
            kind=operator.kind,
            definition=QTypeFun(params=params, body=recursive_type),
        )
        for operator, recursive_type in zip(operators, recursive_types)
    ]


def _different_params_error(first: ast.TypeBinding, member: ast.TypeBinding) -> KindError:
    return KindError(
        f"The members of a recursive group must all have the same type parameters, as '{first.name}' and "
        f"'{member.name}' do not",
        offset=member.offset,
    )


def elaborate_type_binding_group(
    group: ast.TypeBindingGroup,
    env: Environment,
) -> list[TypeSymbol]:
    """Elaborates simultaneous type declarations: Let [Rec] T1 = ... and T2 =
    ..., or the same with Def.

    Without Rec, each member is elaborated in the enclosing scope, so members do
    not see one another, and all are declared once every member has been
    elaborated. With Rec, the members are mutually recursive.
    """
    _check_distinct_member_names(group)
    if group.bindings[0].is_rec:
        if any(_is_rec_type_operator(member) for member in group.bindings):
            symbols = elaborate_rec_type_operators(list(group.bindings), env)
            return [env.current_scope.declare_type(symbol) for symbol in symbols]
        return elaborate_mutual_rec_type_group(list(group.bindings), env)
    symbols = [_elaborate_type_binding_symbol(member, env) for member in group.bindings]
    return [env.current_scope.declare_type(symbol) for symbol in symbols]


def elaborate_type_binding(
    binding: ast.TypeBinding,
    env: Environment,
) -> TypeSymbol:
    """Elaborates a single Let T = Type or Def T = Type declaration."""
    return env.current_scope.declare_type(_elaborate_type_binding_symbol(binding, env))


def _elaborate_type_binding_symbol(
    binding: ast.TypeBinding,
    env: Environment,
) -> TypeSymbol:
    """Elaborates a single type declaration into its symbol, without declaring
    it."""
    if binding.is_rec and _is_rec_type_operator(binding):
        return elaborate_rec_type_operators([binding], env)[0]
    symbol_id = env.fresh_symbol_id()
    if binding.bound:
        declared_bound: Optional[QKind] = elaborate_kind(binding.bound, env)
        check_kind_well_formed(declared_bound, env)
    else:
        declared_bound = None

    if binding.params:
        # Desugar parameterized type definition Let T(X::K): ResultKind = Body
        # into TypeFun
        target_bound = declared_bound if declared_bound is not None else TYPE_KIND
        with env.scoped(f"type_fun_{binding.name}"):
            formals: list[QTypeFormal] = []
            for p in binding.params:
                p_bound = elaborate_kind(p.bound, env)
                p_id = env.fresh_symbol_id()
                env.current_scope.declare_type(TypeSymbol(name=p.name, symbol_id=p_id, kind=p_bound))
                formals.append(QTypeFormal(name=p.name, symbol_id=p_id, bound=p_bound))
            body_type = elaborate_type(binding.type_val, env)
            check_kind(body_type, target_bound, env)
            qtype_val = QTypeFun(params=tuple(formals), body=body_type)

        bound_kind = _operator_kind(formals, target_bound)
    elif binding.is_rec:
        # Single recursive type definition Let Rec T = Body
        target_bound = declared_bound if declared_bound is not None else TYPE_KIND
        with env.scoped(f"rec_{binding.name}"):
            env.current_scope.declare_type(TypeSymbol(name=binding.name, symbol_id=symbol_id, kind=target_bound))
            body_type = elaborate_type(binding.type_val, env)
            check_kind(body_type, target_bound, env)
            check_type_contractive(
                body_type,
                {symbol_id},
                var_name=binding.name,
                offset=binding.offset,
                env=env,
            )
            qtype_val = QRecType(var_name=binding.name, symbol_id=symbol_id, bound=target_bound, body=body_type)
        bound_kind = target_bound
    else:
        qtype_val = elaborate_type(binding.type_val, env)
        if isinstance(qtype_val, QExternalType) and not qtype_val.name:
            qtype_val = QExternalType(name=binding.name, c_type=qtype_val.c_type)
        if declared_bound is not None:
            check_kind(qtype_val, declared_bound, env)
            bound_kind = declared_bound
        else:
            bound_kind = synth_kind(qtype_val, env)

    # Validate overall kind conformance
    check_kind(qtype_val, bound_kind, env)
    return TypeSymbol(name=binding.name, symbol_id=symbol_id, kind=bound_kind, definition=qtype_val)


def elaborate_mutual_rec_type_group(
    bindings: list[ast.TypeBinding],
    env: Environment,
) -> list[TypeSymbol]:
    """Elaborates a group of mutually recursive type declarations, whose bodies
    may refer to any member of the group, each member a type (a group with type
    operators goes to elaborate_rec_type_operators):

        Let Rec Tree = Variant leaf: Int node: Forest end
        and Forest = Option nil cons with head: Tree tail: Forest end end;

    Each member is declared as a QRecGroupType, which holds the whole group,
    every member's body, with active_index saying which member it stands for:
    Tree is the group with index 0, Forest the group with index 1. A single
    Let Rec T = ... is the special case, a Rec(T) whose body names itself. In
    the bodies, a member's name is a variable that the group binds, as T is in
    Rec(T); and a group type is equal to its unfolding, the active member's body
    with each name standing for its member's group type.

    1. Each member gets a symbol id and its kind: the one it is declared with
       (Let Rec A::K = ...) or TYPE.
    2. In a scope of their own, the members are declared with those kinds and
       no definitions, so that each body can refer to every member, before or
       after it.
    3. Each body is elaborated in that scope, and checked to have its member's
       kind and to be contractive: every reference to a member is guarded by a
       constructor (a tuple, option, function type, and so on), so that
       Let Rec A = B and B = A, which defines nothing, is rejected.
    4. The group types are declared in the enclosing scope, under the members'
       symbol ids."""
    # 1. Allocate symbol IDs and declared bounds for all bindings
    pre_symbols: list[tuple[str, int, QKind, ast.TypeBinding]] = []
    for b in bindings:
        sym_id = env.fresh_symbol_id()
        bound = elaborate_kind(b.bound, env) if b.bound else TYPE_KIND
        check_kind_well_formed(bound, env)
        pre_symbols.append((b.name, sym_id, bound, b))

    # 2. Push temporary scope and register all abstract type symbols
    with env.scoped("mutual_rec_group"):
        for name, sym_id, bound, _ in pre_symbols:
            env.current_scope.declare_type(TypeSymbol(name=name, symbol_id=sym_id, kind=bound))

        # 3. Elaborate each body in the mutually recursive scope
        all_group_ids = {sym_id for _, sym_id, _, _ in pre_symbols}
        group_entries: list[tuple[str, int, QKind, QType]] = []
        for name, sym_id, bound, b in pre_symbols:
            body_type = elaborate_type(b.type_val, env)
            check_kind(body_type, bound, env)
            check_type_contractive(
                body_type,
                all_group_ids,
                var_name=name,
                offset=b.offset,
                env=env,
            )
            group_entries.append((name, sym_id, bound, body_type))

    # 4. Construct QRecGroupType for each binding and declare in the enclosing
    #    scope
    group_tuple = tuple(group_entries)
    declared_symbols: list[TypeSymbol] = []
    for idx, (name, sym_id, bound, _) in enumerate(group_entries):
        rec_group_type = QRecGroupType(bindings=group_tuple, active_index=idx)
        sym = TypeSymbol(name=name, symbol_id=sym_id, kind=bound, definition=rec_group_type)
        declared_symbols.append(env.current_scope.declare_type(sym))

    return declared_symbols
