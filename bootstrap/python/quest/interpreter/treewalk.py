"""The tree-walking interpreter of the typed AST: the `interpret` phase and the
REPL.

Evaluates typed expressions, bindings, and programs in lexically scoped runtime
environments (RuntimeEnvironment), loading and evaluating the modules a program
imports (load_module_for_interpreter). Primitive operations and the standard
library's runtime errors are quest.interpreter.primitives', and printing values
by their types quest.interpreter.formatting's; the IR interpreter
(quest.interpreter.ir_interp) shares them.

The self-hosted counterpart is questlang/interpreter/treewalk.
"""

from __future__ import annotations

import sys
from pathlib import Path
from typing import Any, Callable, Optional

from quest.common.diagnostics import (
    MAIN_FRAME,
    QuestCompilerError,
    frame_name,
    init_frame,
)
from quest.interpreter.primitives import (
    ARRAY_OP_ERROR_EXC,
    MAX_CALL_DEPTH,
    OPTION_ORDINAL_ERROR_EXC,
    QuestRuntimeError,
    STACK_OVERFLOW_EXC,
    VARIANT_ERROR_EXC,
    check_index,
    inspect_matches,
    int_arithmetic,
    int_relational,
    real_arithmetic,
    real_relational,
)
from quest.modules.resolution import Roots
from quest.modules.graph import UnitGraph
from quest.modules.units import UnitKind
from quest.common.location import SourceMap, display_file_name, read_source
from quest.types.model import STRING_TYPE
from quest.values.model import (
    DYNAMIC_ERROR_EXC,
    QuestException,
    FALSE_VALUE,
    OK_VALUE,
    TRUE_VALUE,
    QArray,
    QBool,
    QBuiltinFun,
    QChar,
    QAutoVal,
    QClosure,
    QExceptionVal,
    QInt,
    QOk,
    QOption,
    QRaised,
    QReal,
    QRecord,
    QRef,
    QArrayElementRef,
    QTupleElementRef,
    QString,
    literal_string,
    QTuple,
    QTypeValue,
    QValue,
    QVariant,
    qvalue_is,
    unwrap_refs,
)
from quest.types.reduce import option_case_names
from quest.types import (
    QOptionType,
    QTupleType,
    QType,
)
from quest.typechecker.typed_ast import (
    binding_members,
    declared_name,
    TypedApp,
    TypedArray,
    TypedArrayRep,
    TypedAssign,
    TypedAuto,
    TypedBinding,
    TypedBlock,
    TypedBool,
    TypedCase,
    TypedChar,
    TypedDefKind,
    TypedDerefCell,
    TypedException,
    TypedExit,
    TypedExpr,
    TypedExprStmt,
    TypedExternal,
    TypedFor,
    TypedFun,
    TypedIf,
    TypedImport,
    TypedIndex,
    TypedIndexAssign,
    TypedIndexRef,
    TypedInfix,
    TypedInspect,
    TypedInt,
    TypedInterface,
    TypedLetType,
    TypedLetTypeGroup,
    TypedLetValue,
    TypedLetValueGroup,
    TypedLoop,
    TypedModule,
    TypedNode,
    TypedOk,
    TypedOption,
    TypedProgram,
    TypedRaise,
    TypedReal,
    TypedRecord,
    TypedSelect,
    TypedSelectRef,
    TypedString,
    TypedTry,
    TypedTuple,
    TypedTupleSelectRef,
    TypedTypeApp,
    TypedTypeWitness,
    TypedVar,
    TypedVarCell,
    TypedVariant,
    TypedVariantAssert,
    TypedVariantCheck,
    TypedWhile,
)

# Python frames enough for MAX_CALL_DEPTH Quest calls, each of which takes
# several (more in a body of nested blocks), so that the interpreter raises
# stack.overflow at the same depth as the self-hosted one
PYTHON_FRAMES_PER_CALL = 50
sys.setrecursionlimit(max(sys.getrecursionlimit(), MAX_CALL_DEPTH * PYTHON_FRAMES_PER_CALL))


# ============================================================================
# 1. Control Signals
# ============================================================================


class _LoopExit(Exception):
    """Internal control-flow signal raised by TypedExit to break out of
    loops."""
    pass


class TailCallable(QBuiltinFun):
    """A function of another interpreter (the IR interpreter's closures) that
    run_call can run: activate runs one call of it, returning its value or the
    TailCall its body ended with, in a frame named trace_name (None for none)
    on call_stack."""

    trace_name: Optional[str]

    def activate(self, args: list[QValue]) -> Any:
        raise NotImplementedError

    def call_stack(self) -> list[str]:
        raise NotImplementedError


class TailCall:
    """A call in tail position, which the call running (run_call) makes in its
    place, so that it adds no active call (docs/interpreter.md §3.3)."""

    __slots__ = ("callee", "args", "offset")

    def __init__(self, callee: QValue, args: list[QValue], offset: Optional[int]) -> None:
        self.callee = callee
        self.args = args
        self.offset = offset


# ============================================================================
# 2. Scoped Runtime Environment
# ============================================================================


def _not(b: QValue) -> QValue:
    """The builtin not, which a value other than a Bool reaches only through a
    bug in the interpreter or the type checker."""
    if not isinstance(b, QBool):
        raise QuestRuntimeError(f"Operator 'not' requires a Bool operand, got {b.type_name}")
    return FALSE_VALUE if b.value else TRUE_VALUE


class RuntimeEnvironment:
    """Lexically scoped symbol table mapping variable names to QValue
    instances."""

    def __init__(self, parent: Optional[RuntimeEnvironment] = None):
        self.parent = parent
        self.bindings: dict[str, QValue] = {}
        # Run-time type arguments: the types bound to the type parameters (by
        # symbol id) of the polymorphic functions being executed, for the
        # operations that use types at run time
        self.type_bindings: dict[int, QType] = {}
        if parent is not None:
            self.include_paths: list[Path] = parent.include_paths
            self.current_dir: Optional[Path] = parent.current_dir
            self.program_dir: Optional[Path] = parent.program_dir
            self.units: UnitGraph = parent.units
            self.module_values: dict[str, QValue] = parent.module_values
            self.source_map: Optional[Any] = parent.source_map
            self.call_stack: list[str] = parent.call_stack
        else:
            self.include_paths: list[Path] = []
            self.current_dir: Optional[Path] = None
            self.program_dir: Optional[Path] = None
            # The program's units (docs/build-process.md §2.1), whose typed
            # modules the interpreter evaluates; the type checker's graph
            # itself, when the program was type checked by a pipeline
            # (CompilerContext.runtime_env)
            self.units: UnitGraph = UnitGraph()
            # The values of the modules run so far, the records of their
            # members, by canonical name, shared by every scope: each module is
            # run once per program (load_module_for_interpreter)
            self.module_values: dict[str, QValue] = {}
            # The source map of the file whose code runs in this scope (the
            # program's, or a module file's), where the offsets of the errors
            # that code raises are (docs/exceptions.md §3.2)
            self.source_map: Optional[Any] = None
            # The frames running, outermost first, shared by every scope
            # (docs/exceptions.md §4)
            self.call_stack: list[str] = []

    def push_scope(self) -> RuntimeEnvironment:
        """Pushes a new child scope inheriting from this environment."""
        return RuntimeEnvironment(parent=self)

    def pop_scope(self) -> RuntimeEnvironment:
        """Pops the current child scope, returning its parent."""
        if self.parent is None:
            raise QuestRuntimeError("Cannot pop root runtime scope")
        return self.parent

    def define(self, name: str, value: QValue) -> None:
        """Binds a variable in the current innermost scope frame."""
        self.bindings[name] = value

    def bind_types(self, bindings: dict[int, QType]) -> None:
        """Binds type parameters (by symbol id) to their run-time type arguments
        in the current scope frame."""
        self.type_bindings.update(bindings)

    def lookup_type(self, symbol_id: int) -> Optional[QType]:
        """The run-time type argument bound to a type parameter, if any."""
        env: Optional[RuntimeEnvironment] = self
        while env is not None:
            if symbol_id in env.type_bindings:
                return env.type_bindings[symbol_id]
            env = env.parent
        return None

    def resolve_type(self, t: QType) -> QType:
        """t with the run-time type arguments of the type parameters it mentions
        substituted."""
        subst = {}
        for symbol_id in t._fv:
            bound = self.lookup_type(symbol_id)
            if bound is not None:
                subst[symbol_id] = bound
        return t.substitute(subst) if subst else t

    def lookup(self, name: str, offset: Optional[int] = None) -> QValue:
        """Resolves a variable recursively outward from innermost to outermost
        scope."""
        if name in self.bindings:
            return self.bindings[name]
        if self.parent is not None:
            return self.parent.lookup(name, offset)
        from quest.modules.stdlib import STANDARD_LIBRARY_MODULES
        norm_mod = name if name in STANDARD_LIBRARY_MODULES else next(
            (m for m in STANDARD_LIBRARY_MODULES if m.lower() == name.lower()),
            None,
        )
        if norm_mod is not None:
            mod_val = load_module_for_interpreter(norm_mod, STANDARD_LIBRARY_MODULES[norm_mod], self)
            if mod_val is not None:
                self.define(norm_mod, mod_val)
                if name != norm_mod:
                    self.define(name, mod_val)
                return mod_val
        raise QuestRuntimeError(f"Undefined runtime symbol '{name}'", offset=offset)

    def assign(self, name: str, new_value: QValue, offset: Optional[int] = None) -> None:
        """Mutates an existing binding or updates its mutable QRef cell in
        place."""
        if name in self.bindings:
            curr = self.bindings[name]
            if isinstance(curr, QRef):
                curr.assign(new_value)
            else:
                self.bindings[name] = new_value
            return
        if self.parent is not None:
            self.parent.assign(name, new_value, offset)
            return
        raise QuestRuntimeError(f"Cannot assign to undefined symbol '{name}'", offset=offset)

    def snapshot(self) -> dict[str, Any]:
        """Captures a shallow copy of the current bindings, parent pointer, and
        module values."""
        return {
            "bindings": dict(self.bindings),
            "parent": self.parent,
            "module_values": dict(self.module_values),
        }

    def restore(self, snap: dict[str, Any]) -> None:
        """Restores bindings, parent, and module values from a previous
        snapshot. The module values are restored in place, since every scope
        shares them: the modules run since are forgotten, and run again when
        imported again, as the unit graph's restore forgets their typed
        forms."""
        self.bindings = dict(snap["bindings"])
        self.parent = snap["parent"]
        self.module_values.clear()
        self.module_values.update(snap["module_values"])

    _cached_base_bindings: Optional[dict[str, QValue]] = None

    @classmethod
    def create_root_env(cls) -> RuntimeEnvironment:
        """Creates the global root environment with standard constants
        pre-populated."""
        env = cls()
        if cls._cached_base_bindings is not None:
            env.bindings = dict(cls._cached_base_bindings)
            return env

        env.define("true", TRUE_VALUE)
        env.define("false", FALSE_VALUE)
        env.define("ok", OK_VALUE)

        # Built-in operators as callable functions (Cardelli §4.2)
        for op in ("+", "-", "*", "/", "mod", "%"):
            env.define(
                op,
                QBuiltinFun(
                    op,
                    lambda a, b, op=op: QInt(
                        int_arithmetic(op, a.value, b.value, offset=0)
                    ),
                ),
            )
        for op in ("<", "<=", ">", ">="):
            env.define(
                op,
                QBuiltinFun(
                    op,
                    lambda a, b, op=op: (
                        TRUE_VALUE
                        if int_relational(op, a.value, b.value, offset=0)
                        else FALSE_VALUE
                    ),
                ),
            )
        for op in ("++", "--", "**", "//", "^^"):
            env.define(
                op,
                QBuiltinFun(
                    op,
                    lambda a, b, op=op: QReal(
                        real_arithmetic(op, a.value, b.value, offset=0)
                    ),
                ),
            )
        for op in ("<<", "<<=", ">>", ">>="):
            env.define(
                op,
                QBuiltinFun(
                    op,
                    lambda a, b, op=op: (
                        TRUE_VALUE
                        if real_relational(op, a.value, b.value, offset=0)
                        else FALSE_VALUE
                    ),
                ),
            )
        env.define("<>", QBuiltinFun("<>", lambda a, b: QString(a.value + b.value)))
        env.define(
            "/\\",
            QBuiltinFun("/\\", lambda a, b: TRUE_VALUE if (a.value and b.value) else FALSE_VALUE),
        )
        env.define(
            "\\/",
            QBuiltinFun("\\/", lambda a, b: TRUE_VALUE if (a.value or b.value) else FALSE_VALUE),
        )

        # Monadic Operators: not, extent, ordinal (Cardelli §4.2, §4.3, §4.5)
        env.define(
            "not",
            QBuiltinFun("not", _not),
        )
        env.define(
            "extent",
            QBuiltinFun("extent", lambda a: QInt(len(a.elements))),
        )
        # ordinal counts in its operand's static type, so its applications are
        # evaluated as such (TypedApp)
        env.define(
            "ordinal",
            QBuiltinFun(
                "ordinal",
                lambda o: (_ for _ in ()).throw(QuestRuntimeError("ordinal needs its operand's static type")),
            ),
        )

        cls._cached_base_bindings = dict(env.bindings)
        return env


# ============================================================================
# 3. Expression Evaluator
# ============================================================================

def eval_expr(expr: TypedExpr, env: RuntimeEnvironment, tail: bool = False) -> QValue:
    """Evaluates a typed expression in env and returns its value; in tail
    position (tail), a call of a closure returns the TailCall that the call
    running makes instead (run_call).

    This interpreter is the most direct reading of the typed AST: each node is
    evaluated by the case for its class, recursively, with Python's stack
    serving as the program's. Values are QValues (values/model.py): an Int is a
    QInt, a record a QRecord of named fields, and a function a QClosure holding
    its parameters' names, its body, and the environment it was made in. A
    RuntimeEnvironment is a chain of frames mapping names to values. Names
    suffice, without symbols, because the checker has already resolved every
    name, and a binding that rebinds a name of its frame gets a frame of its own
    (eval_scoped_binding), so that closures made before it keep what they
    captured. A mutable variable is bound to a QRef, a cell, which an explicit
    dereference (TypedDerefCell) reads, and which a var argument passes in place
    of its contents.

    Control flow beyond expressions uses Python exceptions: exit raises
    _LoopExit, which the nearest loop catches, and a Quest raise raises
    QuestException, which the nearest try with a branch for that exception
    catches. One that nothing catches propagates out of the interpreter, to be
    reported as an error.

    Types are mostly unneeded at run time, but a few operations use them:
    inspect, auto values, and dynamic values. So a polymorphic function's type
    arguments are carried at run time. A type application (TypedTypeApp) binds
    them in a copy of the closure (QClosure.instantiate), the body runs with
    them bound (RuntimeEnvironment.type_bindings), and env.resolve_type replaces
    a type's parameters by their bindings. A polymorphic constant, such as
    list.nil, is a closure whose type parameters are its only parameters, so
    instantiating it, as list.nil() does, also runs it; instantiating a curried
    f(A::TYPE)() does not.
    """
    match expr:
        # 1. Literals
        case TypedInt(value=val):
            return QInt(val)
        case TypedReal(value=val):
            return QReal(val)
        case TypedBool(value=val):
            return TRUE_VALUE if val else FALSE_VALUE
        case TypedChar(value=val):
            return QChar(val)
        case TypedString(value=val):
            return literal_string(val)
        case TypedOk():
            return OK_VALUE
        case TypedExternal(symbol=symbol):
            from quest.interpreter.builtins import resolve_external_symbol
            return resolve_external_symbol(symbol)

        # 2. Variables & Mutable References
        case TypedVar(name=name, offset=offset):
            return env.lookup(name, offset=offset)

        case TypedVarCell(value=val):
            return QRef(eval_expr(val, env))

        case TypedDerefCell(target=tgt):
            target_val = eval_expr(tgt, env)
            return target_val.deref() if isinstance(target_val, QRef) else target_val

        case TypedSelectRef(target=tgt, field=fld, offset=offset):
            rec_val = unwrap_refs(eval_expr(tgt, env))
            if not isinstance(rec_val, QRecord):
                raise QuestRuntimeError("Field selection target must be Record", offset=offset)
            field_cell = rec_val.get(fld)
            if isinstance(field_cell, QRef):
                return field_cell
            raise QuestRuntimeError(f"Field '{fld}' is not mutable", offset=offset)

        case TypedIndexRef(target=tgt, index=idx, offset=offset):
            arr_val = unwrap_refs(eval_expr(tgt, env))
            if not isinstance(arr_val, QArray):
                raise QuestRuntimeError(f"Index target must be Array, got {arr_val.type_name}", offset=offset)
            idx_val = eval_expr(idx, env)
            if not isinstance(idx_val, QInt):
                raise QuestRuntimeError(f"Array index must be Int, got {idx_val.type_name}", offset=offset)
            i = idx_val.value
            check_index(arr_val, i, offset)
            return QArrayElementRef(arr_val, i)

        case TypedTupleSelectRef(target=tgt, index=idx, field=fld, offset=offset):
            if _is_option_extraction(tgt):
                # @o!tag.f: the option's own component f, which has no ordinal
                # before it
                tup_val = _own_payload(tgt, env)
                idx = idx - 1 if idx >= 0 else idx
            else:
                tup_val = unwrap_refs(eval_expr(tgt, env))
            if not isinstance(tup_val, QTuple):
                raise QuestRuntimeError(f"Tuple select target must be Tuple, got {tup_val.type_name}", offset=offset)
            val_idx = idx
            if val_idx < 0 and fld is not None:
                val_idx = tup_val._name_to_index.get(fld, -1)
            if val_idx < 0 or val_idx >= len(tup_val.elements):
                raise QuestRuntimeError("Tuple component out of bounds", offset=offset)
            elem = tup_val.get_by_index(val_idx)
            if isinstance(elem, QRef):
                return elem
            return QTupleElementRef(tup_val, val_idx)

        case TypedAssign(target=TypedSelect(target=base, field=field), value=val) if _is_option_extraction(base):
            # o!tag.f := v: the option's own component f, as a case's binder
            # has it. o is evaluated and its case checked before v
            payload = _own_payload(base, env)
            payload.set_by_name(field, eval_expr(val, env))
            return OK_VALUE

        case TypedAssign(target=tgt, value=val, offset=offset):
            # The target is evaluated before the value, as compiled code does
            match tgt:
                case TypedVar(name=name):
                    rhs_val = eval_expr(val, env)
                    cell = env.lookup(name, offset=offset)
                    if isinstance(cell, QRef):
                        cell.assign(rhs_val)
                    else:
                        env.assign(name, rhs_val, offset=offset)
                    return OK_VALUE
                case TypedSelect(target=rec_expr, field=field):
                    rec_val = unwrap_refs(eval_expr(rec_expr, env))
                    rhs_val = eval_expr(val, env)
                    if isinstance(rec_val, QRecord):
                        rec_val.store_field(field, rhs_val)
                        return OK_VALUE
                    elif isinstance(rec_val, QTuple):
                        rec_val.set_by_name(field, rhs_val)
                        return OK_VALUE
                    else:
                        raise QuestRuntimeError(
                            "Field assignment target must be Record or Tuple", offset=offset
                        )
                case _:
                    raise QuestRuntimeError("Unsupported assignment target in interpreter", offset=offset)

        # 3. Functions & Application
        case TypedFun():
            return make_closure(expr, env)

        case TypedTypeApp(func=func, type_args=type_args):
            callee = eval_expr(func, env)
            type_args = tuple(env.resolve_type(t) for t in type_args)
            if isinstance(callee, QClosure) and callee.type_param_ids:
                callee = callee.instantiate(type_args)
            if isinstance(callee, QClosure) and callee.runs_when_applied():
                return run_closure(callee, [], offset=expr.offset)
            return callee

        case TypedApp(func=func, args=args, offset=offset):
            callee_val = eval_expr(func, env)
            arg_vals = [eval_expr(arg, env) for arg in args]

            match callee_val:
                case QBuiltinFun(name="ordinal"):
                    o = arg_vals[0]
                    if not isinstance(o, QOption):
                        raise QuestRuntimeError(f"ordinal expects Option, got {o.type_name}", offset=offset)
                    return QInt(option_case_names(args[0].type_val).index(o.tag))
                case QClosure() | TailCallable() if tail:
                    return TailCall(callee_val, arg_vals, offset)
                case QBuiltinFun(fn=fn):
                    return fn(*arg_vals)
                case QClosure():
                    return run_closure(callee_val, arg_vals, offset=offset)
                case _:
                    raise QuestRuntimeError(
                        f"Cannot call non-function of type {callee_val.type_name}",
                        offset=offset,
                    )

        # 4. Infix Operations
        case TypedInfix(left=left, op=op, right=right, offset=offset):
            left_val = eval_expr(left, env)
            right_val = eval_expr(right, env)

            # Integer Arithmetic
            if op in ("+", "-", "*", "/", "mod", "%"):
                if isinstance(left_val, QInt) and isinstance(right_val, QInt):
                    return QInt(int_arithmetic(op, left_val.value, right_val.value, offset=offset))
                raise QuestRuntimeError(
                    f"Operator '{op}' requires Int operands, got {left_val.type_name} and {right_val.type_name}",
                    offset=offset,
                )

            # Integer Relational
            if op in ("<", "<=", ">", ">="):
                if isinstance(left_val, QInt) and isinstance(right_val, QInt):
                    res = int_relational(op, left_val.value, right_val.value, offset=offset)
                    return TRUE_VALUE if res else FALSE_VALUE
                raise QuestRuntimeError(
                    f"Operator '{op}' requires Int operands, got {left_val.type_name} and {right_val.type_name}",
                    offset=offset,
                )

            # Real Arithmetic
            if op in ("++", "--", "**", "//", "^^"):
                if isinstance(left_val, QReal) and isinstance(right_val, QReal):
                    return QReal(real_arithmetic(op, left_val.value, right_val.value, offset=offset))
                raise QuestRuntimeError(
                    f"Operator '{op}' requires Real operands, got {left_val.type_name} and {right_val.type_name}",
                    offset=offset,
                )

            # Real Relational
            if op in ("<<", "<<=", ">>", ">>="):
                if isinstance(left_val, QReal) and isinstance(right_val, QReal):
                    res = real_relational(op, left_val.value, right_val.value, offset=offset)
                    return TRUE_VALUE if res else FALSE_VALUE
                raise QuestRuntimeError(
                    f"Operator '{op}' requires Real operands, got {left_val.type_name} and {right_val.type_name}",
                    offset=offset,
                )

            # String Concatenation
            if op == "<>":
                if isinstance(left_val, QString) and isinstance(right_val, QString):
                    return QString(left_val.value + right_val.value)
                raise QuestRuntimeError(
                    f"Operator '<>' requires String operands, got {left_val.type_name} and {right_val.type_name}",
                    offset=offset,
                )

            # Boolean Eager Operations
            if op == "/\\":
                if isinstance(left_val, QBool) and isinstance(right_val, QBool):
                    return TRUE_VALUE if (left_val.value and right_val.value) else FALSE_VALUE
                raise QuestRuntimeError(
                    f"Operator '/\\' requires Bool operands, got {left_val.type_name} and {right_val.type_name}",
                    offset=offset,
                )
            if op == "\\/":
                if isinstance(left_val, QBool) and isinstance(right_val, QBool):
                    return TRUE_VALUE if (left_val.value or right_val.value) else FALSE_VALUE
                raise QuestRuntimeError(
                    f"Operator '\\/' requires Bool operands, got {left_val.type_name} and {right_val.type_name}",
                    offset=offset,
                )

            # Equality & Identity
            if op in ("is", "isnot"):
                res = qvalue_is(left_val, right_val, env.resolve_type(left.type_val)) == (op == "is")
                return TRUE_VALUE if res else FALSE_VALUE

            raise QuestRuntimeError(f"Unsupported infix operator '{op}'", offset=offset)

        # 5. Conditionals
        case TypedIf(cond=cond, then_branch=then_b, else_branch=else_b, offset=offset):
            cond_val = eval_expr(cond, env)
            match cond_val:
                case QBool(value=True):
                    return eval_expr(then_b, env, tail)
                case QBool(value=False):
                    return eval_expr(else_b, env, tail)
                case _:
                    raise QuestRuntimeError("Conditional expression must evaluate to Bool", offset=offset)

        # 6. Scoped Blocks
        case TypedBlock(bindings=bindings, result=result):
            block_env = env.push_scope()
            for b in bindings:
                _, block_env = eval_scoped_binding(b, block_env)
            return eval_expr(result, block_env, tail)

        # 7. Loops & Control Flow
        case TypedLoop(body=body):
            while True:
                try:
                    eval_expr(body, env)
                except _LoopExit:
                    break
            return OK_VALUE

        case TypedWhile(cond=cond, body=body, offset=offset):
            while True:
                cond_val = eval_expr(cond, env)
                match cond_val:
                    case QBool(value=True):
                        try:
                            eval_expr(body, env)
                        except _LoopExit:
                            break
                    case QBool(value=False):
                        break
                    case _:
                        raise QuestRuntimeError("While loop condition must evaluate to Bool", offset=offset)
            return OK_VALUE

        case TypedFor(start=start, stop=stop, body=body, is_downto=is_downto, var_name=var_name, offset=offset):
            start_val = eval_expr(start, env)
            stop_val = eval_expr(stop, env)
            match (start_val, stop_val):
                case (QInt(value=start_i), QInt(value=stop_i)):
                    step = -1 if is_downto else 1
                    cur = start_i
                    while (cur <= stop_i) if not is_downto else (cur >= stop_i):
                        # A scope of its own for each iteration, so that a
                        # closure made in the body keeps that iteration's
                        # value, as lowering's Let does
                        loop_env = env.push_scope()
                        loop_env.define(var_name, QInt(cur))
                        try:
                            eval_expr(body, loop_env)
                        except _LoopExit:
                            break
                        cur += step
                    return OK_VALUE
                case _:
                    raise QuestRuntimeError("For loop bounds must evaluate to Int", offset=offset)

        case TypedExit():
            raise _LoopExit()

        # 8. Aggregates: Records & Tuples
        case TypedRecord(fields=fields):
            rec_fields: dict[str, QValue] = {}
            for f in fields:
                val = eval_expr(f.value, env)
                rec_fields[f.name] = QRef(val) if f.is_var else val
            return QRecord(rec_fields)

        case TypedTypeWitness(name=name, witness_type=witness_type, bound=bound):
            return QTypeValue(type_val=witness_type, bound=bound, name=name)

        case TypedTuple(elements=elements, type_val=type_val, simultaneous_groups=simultaneous_groups):
            labels: Optional[tuple[Optional[str], ...]] = None
            if isinstance(type_val, QTupleType):
                labels = tuple(f.name for f in type_val.fields)
            # Each component's label is bound for the components after it. A
            # simultaneous declaration's labels are bound, in a frame of their
            # own, once all of its members' values are computed; the closures of
            # a let rec find their labels in the frame they capture, bound
            # before they are called.
            group_of = {group[0]: group for group in simultaneous_groups}
            tup_env = env.push_scope()
            elems: list[QValue] = []
            idx = 0
            while idx < len(elements):
                group = group_of.get(idx, (idx,))
                values = [eval_expr(elements[i], tup_env) for i in group]
                shadows = len(group) > 1 or idx in group_of
                if not shadows and labels is not None:
                    shadows = any(
                        i < len(labels) and labels[i] is not None and _is_bound_in_chain(tup_env, labels[i])
                        for i in group
                    )
                if shadows:
                    tup_env = tup_env.push_scope()
                for i, val in zip(group, values):
                    elems.append(val)
                    lbl = labels[i] if labels and i < len(labels) else None
                    if lbl is not None:
                        tup_env.define(lbl, val)
                idx += len(group)
            return QTuple(elements=tuple(elems), labels=labels)

        case TypedSelect(target=target, field=field, offset=offset):
            target_val = unwrap_refs(eval_expr(target, env))
            match target_val:
                case QRecord():
                    return target_val.read_field(field)
                case QTuple():
                    return target_val.get_by_name(field)
                case _:
                    raise QuestRuntimeError(
                        f"Cannot select field '{field}' from {target_val.type_name}",
                        offset=offset,
                    )

        # 9. Arrays: Creation, Repetition, Indexing, and Assignment
        case TypedArray(elements=elements):
            return QArray(elements=[eval_expr(e, env) for e in elements])

        case TypedArrayRep(count=count, init_val=init_val, offset=offset):
            count_val = eval_expr(count, env)
            match count_val:
                case QInt(value=c) if 0 <= c < (1 << 60):
                    init_v = eval_expr(init_val, env)
                    return QArray(elements=[init_v for _ in range(c)])
                case QInt():
                    raise QuestException(ARRAY_OP_ERROR_EXC, offset=offset)
                case _:
                    raise QuestRuntimeError("Array count must evaluate to Int", offset=offset)

        case TypedIndex(target=target, index=index, offset=offset):
            target_val = eval_expr(target, env)
            idx_val = eval_expr(index, env)
            match (target_val, idx_val):
                case (QArray(), QInt(value=idx)):
                    check_index(target_val, idx, offset)
                    return target_val.get(idx)
                case (QArray(), _):
                    raise QuestRuntimeError(f"Array index must be Int, got {idx_val.type_name}", offset=offset)
                case _:
                    raise QuestRuntimeError(f"Index target must be Array, got {target_val.type_name}", offset=offset)

        case TypedIndexAssign(target=target, index=index, value=value, offset=offset):
            target_val = eval_expr(target, env)
            idx_val = eval_expr(index, env)
            rhs_val = eval_expr(value, env)
            match (target_val, idx_val):
                case (QArray(), QInt(value=idx)):
                    check_index(target_val, idx, offset)
                    target_val.set(idx, rhs_val)
                    return OK_VALUE
                case (QArray(), _):
                    raise QuestRuntimeError(f"Array index must be Int, got {idx_val.type_name}", offset=offset)
                case _:
                    raise QuestRuntimeError(f"Index target must be Array, got {target_val.type_name}", offset=offset)

        # 10. Variants, Options, and Pattern Matching
        case TypedVariant(tag=tag, payload=payload):
            p_val = eval_expr(payload, env) if payload is not None else None
            return QVariant(tag=tag, payload=p_val)

        case TypedAuto(witness_type=witness_type, payload=payload):
            return QAutoVal(eval_expr(payload, env), env.resolve_type(witness_type))

        case TypedOption(tag=tag, payload=payload, ordinal_expr=ordinal_expr, type_val=type_val, offset=offset):
            p_val = eval_expr(payload, env) if payload is not None else None
            if ordinal_expr is not None:
                ord_val = eval_expr(ordinal_expr, env)
                if not isinstance(ord_val, QInt):
                    raise QuestRuntimeError(
                        f"Option ordinal must evaluate to Int, got {ord_val.type_name}",
                        offset=offset,
                    )
                n = ord_val.value
                opt_type = type_val.evaluate_lazily(env)
                if not isinstance(opt_type, QOptionType):
                    raise QuestRuntimeError(f"Expected Option type, got {opt_type}", offset=offset)
                if n < 0 or n >= len(opt_type.options):
                    msg = f"Option ordinal {n} out of bounds (0 <= ordinal < {len(opt_type.options)})"
                    raise QuestException(
                        OPTION_ORDINAL_ERROR_EXC,
                        payload=QString(msg),
                        payload_type=STRING_TYPE,
                        offset=offset,
                    )
                branch_tag = opt_type.options[n].name
                return QOption(tag=branch_tag, payload=p_val)
            return QOption(tag=tag, payload=p_val)

        case TypedVariantCheck(target=target, tag=tag, offset=offset):
            target_val = eval_expr(target, env)
            if not isinstance(target_val, (QVariant, QOption)):
                raise QuestRuntimeError(
                    f"Variant query target must be Variant or Option, got {target_val.type_name}",
                    offset=offset,
                )
            return QBool(target_val.tag == tag)

        case TypedVariantAssert(target=target, tag=tag, offset=offset):
            target_val = eval_expr(target, env)
            if not isinstance(target_val, (QVariant, QOption)):
                raise QuestRuntimeError(
                    f"Variant assert target must be Variant or Option, got {target_val.type_name}",
                    offset=offset,
                )
            if target_val.tag != tag:
                raise QuestException(
                    VARIANT_ERROR_EXC,
                    offset=offset,
                )
            if isinstance(target_val, QOption):
                ord_val = QInt(option_case_names(target.type_val).index(tag))
                if target_val.payload is None:
                    return QTuple(elements=(ord_val,), labels=(None,))
                if isinstance(target_val.payload, QTuple):
                    # A new tuple: its var components are copies of the
                    # payload's (which a case's binder shares)
                    return QTuple(
                        elements=(ord_val, *(QRef(e.deref()) if isinstance(e, QRef) else e
                                             for e in target_val.payload.elements)),
                        labels=(None, *target_val.payload.labels),
                    )
                return QTuple(elements=(ord_val, target_val.payload), labels=(None, None))
            if target_val.payload is not None:
                return target_val.payload
            return QOk()

        case TypedCase(target=target, branches=branches, else_branch=else_branch, offset=offset):
            target_val = eval_expr(target, env)
            if not isinstance(target_val, (QVariant, QOption)):
                raise QuestRuntimeError(
                    f"Case target must be Variant or Option, got {target_val.type_name}",
                    offset=offset,
                )
            for branch in branches:
                if target_val.tag in branch.tags:
                    if branch.binder is not None:
                        child_env = env.push_scope()
                        child_env.define(
                            branch.binder.name,
                            target_val.payload if target_val.payload is not None else OK_VALUE,
                        )
                        try:
                            return eval_expr(branch.body, child_env, tail)
                        finally:
                            env = child_env.pop_scope()
                    else:
                        return eval_expr(branch.body, env, tail)
            if else_branch is not None:
                return eval_expr(else_branch, env, tail)
            raise QuestRuntimeError(f"Unhandled case tag '{target_val.tag}'", offset=offset)

        # 11. Exceptions
        case TypedException(name=name, symbol=symbol):
            exc_val = QExceptionVal(name=name)
            # Only an exception phrase binds its name (§6.15)
            if symbol is not None:
                env.define(name, exc_val)
            return exc_val

        case TypedRaise(exc=exc, payload=payload, offset=offset):
            tag_val = eval_expr(exc, env)
            if not isinstance(tag_val, QExceptionVal):
                raise QuestRuntimeError(
                    f"Target of raise must be Exception, got {tag_val.type_name}",
                    offset=offset,
                )
            payload_val = eval_expr(payload, env) if payload is not None else None
            payload_type = payload.type_val if payload is not None else None
            raise QuestException(
                exc_val=tag_val,
                payload=payload_val,
                payload_type=payload_type,
                offset=offset,
            )

        case TypedTry(body=body, branches=branches, else_branch=else_branch, else_binder=else_binder, offset=offset):
            try:
                return eval_expr(body, env)
            except QuestException as raised_exc:
                for branch in branches:
                    pattern_val = eval_expr(branch.exc_pattern, env)
                    if raised_exc.exc_val is pattern_val:
                        if branch.binder is not None:
                            child_env = env.push_scope()
                            actual_payload = (
                                raised_exc.payload
                                if raised_exc.payload is not None
                                else OK_VALUE
                            )
                            child_env.define(branch.binder.name, actual_payload)
                            try:
                                return eval_expr(branch.body, child_env)
                            finally:
                                env = child_env.pop_scope()
                        else:
                            return eval_expr(branch.body, env)
                if else_branch is not None and else_binder is not None:
                    # The else branch names the exception: the exception
                    # itself, which raised.reraise raises again
                    # (docs/raised.md section 5), located and with its frames
                    # as if it left this frame, which it was raised in if it
                    # has neither
                    if raised_exc.source_map is None:
                        raised_exc.source_map = env.source_map
                    note_frames(raised_exc, env)
                    child_env = env.push_scope()
                    child_env.define(else_binder.name, QRaised(raised_exc))
                    try:
                        return eval_expr(else_branch, child_env)
                    finally:
                        env = child_env.pop_scope()
                if else_branch is not None:
                    return eval_expr(else_branch, env)
                raise

        # 12. Dynamic Types & Type Inspection
        case TypedInspect(target=target, branches=branches, else_branch=else_branch, offset=offset):
            target_dyn = eval_expr(target, env)
            if not isinstance(target_dyn, QAutoVal):
                raise QuestRuntimeError(
                    f"Inspect target must be an auto value, got {target_dyn.type_name}",
                    offset=offset,
                )
            for branch in branches:
                match_type = env.resolve_type(branch.match_type)
                if inspect_matches(target_dyn.type_val, match_type, branch.exact):
                    if branch.binders:
                        child_env = env.push_scope()
                        for b_sym in branch.binders:
                            child_env.define(b_sym.name, target_dyn.value)
                        try:
                            return eval_expr(branch.body, child_env, tail)
                        finally:
                            env = child_env.pop_scope()
                    else:
                        return eval_expr(branch.body, env, tail)
            if else_branch is not None:
                return eval_expr(else_branch, env, tail)
            raise QuestException(DYNAMIC_ERROR_EXC, offset=offset)

        case _:
            raise QuestRuntimeError(
                f"Unhandled expression node: {expr.__class__.__name__}",
                offset=expr.offset,
            )


# ============================================================================
# 4. Binding & Program Evaluator
# ============================================================================

def _define_members(members: tuple[TypedLetValue, ...], values: tuple[QValue, ...], env: RuntimeEnvironment) -> None:
    """Binds the members of a simultaneous value declaration to their values,
    computed beforehand."""
    for member, val in zip(members, values):
        bind_let(member, val, env)


def bind_let(binding: TypedLetValue, val: QValue, env: RuntimeEnvironment) -> None:
    """Binds a value let's name to its value in env's frame, or, if the let
    redefines an interactive slot (docs/repl.md section 6), stores the
    value where the name is bound, as an assignment does: in the frame that
    holds it, or into its cell if it is a var."""
    if binding.redefines:
        env.assign(binding.name, val)
    else:
        env.define(binding.name, QRef(val) if binding.symbol.is_var else val)


def _is_option_extraction(e: TypedExpr) -> bool:
    """Whether e is an option's extraction o!tag, which a selection used as a
    location looks through to the option's own payload (docs/type-system.md
    section 6.8). A variant's extraction is its payload already."""
    if not isinstance(e, TypedVariantAssert):
        return False
    try:
        option_case_names(e.target.type_val)
    except ValueError:
        return False
    return True


def _own_payload(e: TypedVariantAssert, env: RuntimeEnvironment) -> QTuple:
    """The payload of the option of e, an extraction o!tag, itself rather than
    o!tag's copy: the tuple a case's binder is bound to. Raises as o!tag does
    if o is of another case."""
    target_val = eval_expr(e.target, env)
    if not isinstance(target_val, QOption):
        raise QuestRuntimeError(f"Variant assert target must be Option, got {target_val.type_name}", offset=e.offset)
    if target_val.tag != e.tag:
        raise QuestException(VARIANT_ERROR_EXC, offset=e.offset)
    if not isinstance(target_val.payload, QTuple):
        raise QuestRuntimeError("An option's payload with components must be a tuple", offset=e.offset)
    return target_val.payload


def make_closure(fun: TypedFun, env: RuntimeEnvironment, binder: Optional[str] = None,
                 name: Optional[str] = None) -> QClosure:
    """The closure of fun in env, bound to binder if it is let-bound, named in
    tracebacks by the frame making it (docs/exceptions.md §2.3). A recursive
    function's closure also has its name (name), which printing shows."""
    enclosing = env.call_stack[-1] if env.call_stack else MAIN_FRAME
    return QClosure(
        params=tuple(p.name for p in fun.params),
        body=fun.body,
        env=env,
        name=name,
        type_param_ids=fun.type_param_ids,
        trace_name=frame_name(enclosing, binder),
        type_only=fun.type_only,
    )


def note_frames(error: QuestCompilerError, env: RuntimeEnvironment) -> None:
    """Records on an error the frames running where it was raised, the first
    time it leaves a frame."""
    if error.frames is None:
        error.frames = tuple(reversed(env.call_stack))


def run_closure(closure: QClosure, args: list[QValue], offset: Optional[int] = None) -> QValue:
    """Applies a closure to its arguments (run_call)."""
    return run_call(closure, args, offset)


def run_call(callee: QValue, args: list[QValue], offset: Optional[int] = None) -> QValue:
    """Applies a closure, of either interpreter (QClosure or TailCallable), to
    its arguments, in its frame, and then each call its body makes in tail
    position (TailCall), in that frame renamed, so that the calls run in a loop
    and add no active call (docs/interpreter.md §3.3). A call that would make
    more than MAX_CALL_DEPTH calls active raises stack.overflow at offset, the
    call's, which the caller's frame locates in its file; so does one that
    exhausts Python's own stack first."""
    stack = callee.call_stack() if isinstance(callee, TailCallable) else callee.env.call_stack
    if len(stack) >= MAX_CALL_DEPTH:
        raise QuestException(STACK_OVERFLOW_EXC, offset=offset)
    name = callee.trace_name
    if name is not None:
        stack.append(name)
    try:
        while True:
            result = callee.activate(args) if isinstance(callee, TailCallable) else _activate(callee, args)
            if not isinstance(result, TailCall):
                return result
            callee, args = result.callee, result.args
            # The frame running becomes the callee's (an IR function the
            # passes made has none)
            renamed = callee.trace_name
            if name is not None and renamed is not None:
                stack[-1] = renamed
            elif name is not None:
                stack.pop()
            elif renamed is not None:
                if len(stack) >= MAX_CALL_DEPTH:
                    raise QuestException(STACK_OVERFLOW_EXC, offset=result.offset)
                stack.append(renamed)
            name = renamed
    finally:
        if name is not None:
            stack.pop()


def _activate(closure: QClosure, args: list[QValue]) -> Any:
    """Runs one call of a closure, whose frame run_call has pushed: an
    external's built-in implementation, or the closure's body, in tail
    position. An error raised inside is located in the file the closure was
    made in, unless code it called located it already, and records the frames
    running (docs/exceptions.md §3.2, §4)."""
    env = closure.env
    try:
        if isinstance(closure.body, TypedExternal):
            from quest.interpreter.builtins import call_external

            # The type parameters' types, which the type applications bound
            types = tuple(closure.type_bindings[i] for i in closure.type_param_ids if i in closure.type_bindings)
            return call_external(closure.body.symbol, types, args)
        call_env = env.push_scope()
        call_env.bind_types(closure.type_bindings)
        for param_name, arg_val in zip(closure.params, args):
            call_env.define(param_name, arg_val)
        return eval_expr(closure.body, call_env, tail=True)
    except QuestCompilerError as error:
        if error.source_map is None:
            error.source_map = env.source_map
        note_frames(error, env)
        raise
    except RecursionError:
        error = QuestException(STACK_OVERFLOW_EXC)
        error.source_map = env.source_map
        note_frames(error, env)
        raise error from None


def run_module_init(name: str, bindings, mod_env: RuntimeEnvironment) -> RuntimeEnvironment:
    """Runs a module's bindings in its frame, locating the errors they raise in
    the module's file (mod_env's), and returns the frame its last binding was
    evaluated in, where its exports are found (eval_scoped_binding)."""
    mod_env.call_stack.append(init_frame(name))
    try:
        for b in bindings:
            _, mod_env = eval_scoped_binding(b, mod_env)
        return mod_env
    except QuestCompilerError as error:
        if error.source_map is None:
            error.source_map = mod_env.source_map
        note_frames(error, mod_env)
        raise
    finally:
        mod_env.call_stack.pop()


def eval_bound_value(name: str, value: TypedExpr, env: RuntimeEnvironment) -> QValue:
    """The value of a let binding of name: a function's closure is bound to the
    name."""
    if isinstance(value, TypedFun):
        return make_closure(value, env, name)
    return eval_expr(value, env)


def eval_binding(binding: TypedBinding, env: RuntimeEnvironment) -> QValue:
    """Evaluates a declaration or binding inside a block or top-level
    program."""
    match binding:
        case TypedLetValue(name=name, value=value, is_rec=is_rec):
            if is_rec and isinstance(value, TypedFun):
                closure = make_closure(value, env, name, name=name)
                bind_let(binding, closure, env)
                return closure
            val = eval_bound_value(name, value, env)
            bind_let(binding, val, env)
            return val

        case TypedLetValueGroup(members=members, is_rec=True):
            # Each member's closure captures env, where the others are defined
            # before any is called; the result holds the members' values, for
            # echo
            values = tuple(eval_binding(member, env) for member in members)
            return QTuple(values, tuple(member.name for member in members))

        case TypedLetValueGroup(members=members):
            # Simultaneous: every value is computed before any member is bound
            values = tuple(eval_bound_value(member.name, member.value, env) for member in members)
            _define_members(members, values, env)
            return QTuple(values, tuple(member.name for member in members))

        case TypedLetType() | TypedLetTypeGroup() | TypedDefKind() | TypedInterface():
            # Types, kinds, and interface declarations are erased at runtime
            return OK_VALUE

        case TypedModule(name=mod_name, bindings=mod_bindings, scope=mod_scope):
            # A module declared in the program is run where it is declared, each
            # time (a REPL input that declares a module again gets the new one);
            # modules in files are run once (load_module_for_interpreter)
            mod_env = run_module_init(mod_name, mod_bindings, env.push_scope())
            exported_fields: dict[str, QValue] = {}
            for val_name in mod_scope.values:
                exported_fields[val_name] = mod_env.lookup(val_name)
            rec = QRecord(exported_fields)
            env.define(mod_name, rec)
            return rec

        case TypedImport(items=items):
            for item in items:
                # Evaluated modules are shared by canonical name, which
                # distinguishes modules imported by the same name from different
                # directories (docs/modules.md §2.3).
                for local_name, mod_path, canon in zip(
                    item.names, item.effective_module_paths, item.effective_canonical_module_paths
                ):
                    mod_val = load_module_for_interpreter(mod_path, item.effective_interface_path, env, canon)
                    if mod_val is not None:
                        env.define(local_name, mod_val)
            return OK_VALUE

        case TypedExprStmt(expr=inner_expr):
            return eval_expr(inner_expr, env)

        case _:
            raise QuestRuntimeError(f"Unhandled binding node: {binding.__class__.__name__}")


def _is_bound_in_chain(env: RuntimeEnvironment, name: Optional[str]) -> bool:
    """Whether name is bound in env or any enclosing frame, without loading
    modules."""
    if name is None:
        return False
    cur: Optional[RuntimeEnvironment] = env
    while cur is not None:
        if name in cur.bindings:
            return True
        cur = cur.parent
    return False


def eval_scoped_binding(binding: TypedBinding, env: RuntimeEnvironment) -> tuple[QValue, RuntimeEnvironment]:
    """Evaluates a binding of a block, a program, or a module in env's frame,
    returning its value and the frame the bindings after it are evaluated in. A
    binding that rebinds a name of env's frame or an enclosing frame gets a
    frame of its own, so that closures built earlier keep the binding they
    captured (scoping is lexical), and so do the members of a simultaneous
    declaration, so that closures built by their values keep the bindings the
    members shadow. A let that redefines an interactive slot rebinds nothing:
    it stores to the slot (bind_let)."""
    if isinstance(binding, TypedLetValueGroup) and not binding.is_rec:
        values = tuple(eval_bound_value(member.name, member.value, env) for member in binding.members)
        env = env.push_scope()
        _define_members(binding.members, values, env)
        return QTuple(values, tuple(member.name for member in binding.members)), env
    if any(
        _is_bound_in_chain(env, declared_name(member)) and not redefines(member)
        for member in binding_members(binding)
    ):
        env = env.push_scope()
    return eval_binding(binding, env), env


def redefines(binding: TypedBinding) -> bool:
    """Whether a binding is a let that redefines an interactive slot."""
    return isinstance(binding, TypedLetValue) and binding.redefines


def eval_program_phrases(
    program: TypedProgram,
    env: Optional[RuntimeEnvironment] = None,
    on_result: Optional[Callable[[TypedBinding | TypedExpr, QValue], None]] = None,
) -> tuple[list[tuple[TypedBinding | TypedExpr, QValue]], RuntimeEnvironment]:
    """Evaluates an entire typed program sequentially, returning (phrase, value)
    pairs, and the frame its last phrase was evaluated in, which phrases
    evaluated after the program (in the REPL) continue in (eval_scoped_binding).

    on_result, if given, is called with each pair as soon as its phrase is
    evaluated, before later phrases can change the value (by assigning to a
    component of it) or write output of their own.
    """
    if env is None:
        env = RuntimeEnvironment.create_root_env()

    results: list[tuple[TypedBinding | TypedExpr, QValue]] = []
    for phrase in program.phrases:
        match phrase:
            case TypedBinding():
                val, env = eval_scoped_binding(phrase, env)
                results.append((phrase, val))
            case TypedExpr():
                val = eval_expr(phrase, env)
                results.append((phrase, val))
            case _:
                raise QuestRuntimeError(f"Unknown top-level phrase: {phrase.__class__.__name__}")
        if on_result is not None:
            on_result(*results[-1])

    return results, env


def eval_program(program: TypedProgram, env: Optional[RuntimeEnvironment] = None) -> QValue:
    """Evaluates an entire typed program sequentially, returning the final
    phrase value."""
    results, _ = eval_program_phrases(program, env)
    return results[-1][1] if results else OK_VALUE


# The library's modules that neither interpreter runs: the unsound primitives,
# which read and write native memory and the runtime's descriptors (docs/jit.md
# §3.11). They are refused by name, since the self-hosted interpreter has no
# builtins for them. dynamic/valueWriter and dynamic/valueReader, which are
# made of os/descriptor, are the interpreter's own (builtin_module).
UNINTERPRETED_MODULES = frozenset({"os/value", "os/code", "os/descriptor"})


def load_module_for_interpreter(
    name: str,
    expected_interface: str,
    r_env: RuntimeEnvironment,
    canonical_name: Optional[str] = None,
) -> Optional[QValue]:
    """Loads and evaluates module `name`, as imported from r_env.current_dir,
    for the interpreter.

    The module is the unit r_env.units resolves the import to; it is evaluated
    from that unit's typed module, which the type checker elaborated, or which
    is elaborated here in an environment of its own (a module the program uses
    without importing it, such as a standard library module named in an
    expression). Its value is kept by canonical name (r_env.module_values), so
    each module is evaluated once, whatever path imports it (docs/modules.md
    §2.3), until a REPL input that loaded it is rolled back
    (RuntimeEnvironment.restore). An import that knows the module's canonical
    name (from the type checker) passes it, and a module already run is found by
    it without resolving the import again.
    """
    from quest.types.env import Environment
    from quest.modules.loader import load_module

    graph = r_env.units
    if canonical_name is not None and canonical_name in r_env.module_values:
        return r_env.module_values[canonical_name]
    resolved = graph.resolver.module(name, r_env.current_dir, Roots.of(r_env.include_paths, r_env.program_dir))
    file_path = resolved.source
    canon_name = resolved.canonical_name
    if canon_name in r_env.module_values:
        return r_env.module_values[canon_name]
    if canon_name in UNINTERPRETED_MODULES:
        raise QuestRuntimeError(f"'{canon_name}' cannot be interpreted: compile the program instead")
    from quest.interpreter.builtins import builtin_module

    supplied = builtin_module(canon_name)
    if supplied is not None:
        r_env.module_values[canon_name] = supplied
        return supplied

    typed_mod = graph.typed_module(canon_name)
    if typed_mod is None:
        type_env = Environment()
        type_env.units = UnitGraph(resolver=graph.resolver)
        type_env.include_paths = list(r_env.include_paths)
        type_env.current_dir = r_env.current_dir
        type_env.program_dir = r_env.program_dir
        typed_mod = load_module(name, expected_interface, type_env)
        graph.unit(UnitKind.MODULE, canon_name).typed_module = typed_mod

    # The module's own imports are resolved from its directory.
    mod_env = r_env.push_scope()
    if file_path is not None:
        mod_env.current_dir = file_path.parent
        mod_env.source_map = SourceMap(read_source(file_path), display_file_name(file_path))
    mod_env = run_module_init(typed_mod.name, typed_mod.bindings, mod_env)

    exported_fields = {}
    for val_name in typed_mod.scope.values:
        exported_fields[val_name] = mod_env.lookup(val_name)

    rec = QRecord(exported_fields)
    r_env.module_values[canon_name] = rec
    return rec
