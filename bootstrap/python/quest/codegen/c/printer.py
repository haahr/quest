"""The C printer (docs/ir.md §8.5): prints a described IR unit as C. It is
the C backend's last step, and makes no decisions about representations: it
prints those the passes made, and decides only how to spell them in C (such as
the C signatures of thunks and of a module's exported functions).

Program structure:

- Each IR function is a C function taking its closure's environment first,
  then its own type parameters' descriptors, then its parameters.
- Each closure is a QClosure of one (a static one when it captures nothing).
- Each variable is a C variable of its type's representation; the variables
  the top levels bind outside loops are globals, declared at file scope.
- Each structured statement is a C statement: join points and loop exits are
  labels, and try regions are setjmp handlers, popped on every way out.

Representations are the represent pass's, recorded in the IR (docs/ir.md
§8.3):

- Conversions are `convert` operations, printed as their plans say.
- Aggregate slots hold records and variants boxed (slot_representation), as do
  the locations that var and out parameters point to. The IR's boxed
  variables, slot_box and slot_unbox conversions, and embedded components say
  where boxes are made, reused, and read.
- A tuple or option whose type may be proxied (docs/c-representation.md §5.8)
  may be a view of an object of a subtype, and each read of a component
  records whether it goes through a proxy check, the original, or neither.
- Inspect cases record their arms, and type applications their thunks' plans.

Descriptors are the describe pass's (ir/describe.py, docs/ir.md §8.4). Every
run-time use of a type carries its descriptor operand: a descriptor variable,
which the printer names (a function's descriptor parameter, a thunk's, or an
inspected auto value's type component); a static descriptor, which it
declares; or a template instantiated at run time. The unit's static data lists
the static descriptors, offset tables, and tag maps the printer declares.

The declarations of the types the C uses (structs, descriptors, offset tables,
function type adapters) are c/declarations.py's, and the representations
repr/layout.py's, spelled in C by c/types.py (docs/c-representation.md). A
module file's unit exports its interface's members, the ABI other units link
against: its record (`qm_<module>`), its initializer (`qv_mod_<module>_init`),
and a function for each function or polymorphic value
(`qv_<module>_<member>`).

The self-hosted counterpart is questlang/codegen/c/printer.
"""

from __future__ import annotations

import dataclasses
import re
from typing import Any, Optional

from quest.codegen.c.declarations import (
    CDeclarationEmitter,
    collect_aggregate_types,
    fun_shape_signature,
    module_function_arguments,
    module_function_signature,
)
from quest.repr import objectlayout
from quest.repr.syntax import (
    c_char,
    c_int,
    c_int_literal,
    c_real,
    c_string,
    call,
    comma,
    index_table,
    lines_text,
)
from quest.codegen.c.types import (
    closure_arg,
    closure_c_type,
    closure_fn_ptr_type,
    closure_result,
    code_c_type,
    descriptor_form,
    echo_descriptor_form,
    MissingDescriptorError,
    qtype_to_c_type,
    qval_unwrap,
    qval_wrap,
    record_struct_name,
    RecordNamingContext,
    shape_qval_to_slot,
    shape_qval_unwrap,
    shape_slot_load,
    shape_slot_store,
    shape_slot_to_qval,
)
from quest.repr.layout import layout_of, resolved_shape, shape_location_representation, shape_representation, shape_slot_representation, shape_tag, tuple_struct_name, type_tag
from quest.repr.digests import type_identity_key
from quest.repr.generic_layout import qtype_to_name_str
from quest.repr.symbols import mangle_ident, mangle_module_ident, mangle_module_name, member_ident, module_record_ident
from quest.common.diagnostics import MAIN_FRAME, init_frame
from quest.ir import nodes as ir
from quest.ir.describe import echo_value_kind
from quest.ir.represent import held_shape, starts_unassigned
from quest.repr.shapes import Shape, shape
from quest.ir.walk import global_variables, statement_binders, walk_statements
from quest.types import (
    QAutoType,
    auto_payload_type,
    QParam,
    QRecordField,
    QRecordType,
    QType,
)

# The words of a QExceptionState (runtime/quest_runtime.h), a handler's
# variable, all listed by the root table of a unit that holds one as a global
EXCEPTION_STATE_WORDS = 6

_INT_OPS = {"+": "+", "-": "-", "*": "*", "<": "<", "<=": "<=", ">": ">", ">=": ">="}
_REAL_OPS = {"++": "quest_real_add", "--": "quest_real_sub", "**": "quest_real_mul", "//": "quest_real_divide"}
_REAL_RELATIONS = {"<<": "<", "<<=": "<=", ">>": ">", ">>=": ">="}


def _type_parameter_count(t: QType) -> int:
    """The number of type parameters a (possibly polymorphic) function type
    takes."""
    s = shape(t)
    count = 0
    while s.kind == "all":
        count += len(s.type_params)
        s = s.body
    return count


# A line of C that calls a function (an identifier before a parenthesis,
# sizeof aside): a call may allocate, and so collect
# A call: an identifier right before a parenthesis (sizeof aside), or a call
# through a closure's code pointer, which every indirect call is,
# ((T)(clos->fn))(...), whose parenthesis follows another
_CALL_RE = re.compile(r"\b(?!sizeof\b)[A-Za-z_]\w*\(|->fn\)\)\(")


def _declared(decl: str) -> tuple[str, str]:
    """A C parameter declaration's type and name: "QReal *qa_0" is a QReal *."""
    c_t, _, n = decl.rpartition(" ")
    return (f"{c_t} *", n.lstrip("*")) if n.startswith("*") else (c_t, n)


def _arrives_as_word(c: str) -> bool:
    """Whether a parameter of C type c arrives as a word of another C type
    (code_c_type), which the function's prologue narrows to a local of c."""
    return c in ("QBool", "QChar")


@dataclasses.dataclass
class _FreshBox:
    """A record or variant (an unboxed value) to be stored into a slot of an
    aggregate being made, in a box sharing the aggregate's allocation."""
    value: str
    shape: Shape


class _FunctionState:
    """What printing one C function needs: its locals and the labels and
    handlers in scope."""

    def __init__(self, function: Optional[ir.Function]) -> None:
        self.function = function
        self.locals: list[tuple[str, str]] = []
        # Labels used by jumps, breaks, and continues (only used labels are
        # printed)
        self.used_labels: set[str] = set()
        # The try handlers entered, innermost last, and for each label the
        # number entered where it is defined
        self.handlers: list[str] = []
        self.label_depth: dict[str, int] = {}
        self.join_params: dict[str, tuple[ir.Var, ...]] = {}
        self.volatile: set[int] = set()
        # The objects whose initializing stores are being printed, outermost
        # first, each with the calls printed before it was allocated
        # (begin_init)
        self.inits: list[tuple[str, int]] = []
        # Whether the function returns an Ok, Q_OK_VAL's word, and keeps the
        # word each call of code returning an Ok returns in _OK_WORD, to return
        # it: so that clang, duplicating a return into the blocks before it,
        # makes such a call in tail position a tail call. Not in a function
        # with a try, whose setjmp would leave the word indeterminate
        self.returns_ok = False
        self.keeps_ok_word = False


_OK_WORD = "qv_ok_word"


class CPrinter:
    def __init__(
        self, unit: ir.Unit, env: Any, interface_header: Optional[str] = None
    ) -> None:
        self.unit = unit
        self.interface_header = interface_header
        self.env = env
        self.ctx = RecordNamingContext()
        self.globals = global_variables(unit)
        self.names: dict[int, str] = {}
        self.used_names: set[str] = set()
        self.name_counts: dict[str, int] = {}
        self.code_names: dict[int, str] = {}
        # Closures bound by lets (by variable), whose calls call their functions
        # directly
        self.closures: dict[int, ir.MakeClosure] = {}
        # External C functions bound by lets (by variable), which are called
        # directly
        self.externals: dict[int, ir.External] = {}
        # Imported modules' members bound by lets (by variable), whose adapted
        # conversions are static (known_source)
        self.members: dict[int, ir.ModuleMember] = {}
        # Builtins bound by lets (by variable), each a static closure
        self.builtins: dict[int, ir.Builtin] = {}
        self.handler_vars: set[int] = set()
        self.deferred = []
        # The pairs of tuple types converted by casts (whose layouts agree,
        # which the C asserts)
        self.tuple_casts: dict[tuple[str, str], tuple[QType, QType]] = {}
        self.fs = _FunctionState(None)
        self.lines: list[str] = []
        self.indent = 1
        self.tmp = 0
        # The lines printed that call a function (begin_init)
        self.calls = 0
        # The thunks printed (adapters and type applications), by what they
        # convert
        self.thunks: dict[tuple, Any] = {}
        self.thunk_decls: list[str] = []
        # The thunks that take or return a Real, which have entries (thunk)
        self.thunk_entries: set[str] = set()
        self.thunk_defs: list[str] = []
        # The layouts of the objects the unit allocates (docs/collector.md
        # §3.2), each defined once
        self.layouts = objectlayout.Table()
        self.global_words: dict[int, int] = {}
        # The unit's string literals, each one static object (QStaticString):
        # their names, by text, in the order first used
        self.string_objects: dict[str, str] = {}

    # Names

    def fresh_name(self, base: str) -> str:
        # The search for a base's next name starts where its last one stopped:
        # every name before it is taken
        n = self.name_counts.get(base, 1)
        name = base if n == 1 else f"{base}_{c_int(n)}"
        while name in self.used_names:
            n += 1
            name = f"{base}_{c_int(n)}"
        self.name_counts[base] = n
        self.used_names.add(name)
        return name

    def name(self, var: ir.Var) -> str:
        key = id(var)
        if key not in self.names and (var.type is ir.DESCRIPTOR_TYPE or var.type is ir.VIEW_MAP_TYPE):
            # A descriptor variable (a function's descriptor parameter), or a
            # view map
            self.names[key] = self.fresh_name(var.hint)
        if key not in self.names:
            base = mangle_ident(var.hint or "t")
            prefix = "g_" if key in self.globals else "l_"
            self.names[key] = self.fresh_name(prefix + base.removeprefix("qv_"))
        return self.names[key]

    def code_name(self, f: ir.Function) -> str:
        key = id(f)
        if key not in self.code_names:
            self.code_names[key] = self.fresh_name("qf_" + mangle_ident(f.var.hint or "fun").removeprefix("qv_"))
        return self.code_names[key]

    def temp(self, c_type: str) -> str:
        self.tmp += 1
        name = f"_t{c_int(self.tmp)}"
        self.fs.locals.append((c_type, name))
        return name

    # Types

    def c_type(self, t: QType) -> str:
        return qtype_to_c_type(t, self.ctx)

    def shape_c_type(self, s: Shape) -> str:
        return shape_representation(s)

    def slot_c_type(self, s: Shape) -> str:
        """The C type of a slot holding values of shape s
        (slot_representation)."""
        return shape_slot_representation(s)

    # Proxies (docs/c-representation.md §5.8): a value of a tuple or option type
    # that may be proxied may be a view of an object of a subtype, whose
    # components are read (and var components written) through the runtime, as
    # the represent pass decided (ir.DIRECT, ir.ORIGINAL, ir.PROXY)

    def tuple_component(self, t: str, ts: Shape, i: int, access: str) -> str:
        """The slot form of component i of the tuple t (an atom's C expression)
        of shape ts, read as access says."""
        if access == ir.DIRECT:
            return f"({t})->_{c_int(i)}"
        if access == ir.ORIGINAL:
            # Read from the original as it is (its slot at the same offset)
            return f"(({self.c_type(ts.type)})quest_unproxy({t}))->_{c_int(i)}"
        comp = ts.components[i].shape
        tmp = self.temp(self.slot_c_type(comp))
        through = shape_qval_to_slot(f"quest_proxy_element({t}, {c_int(i)})", comp)
        self.emit(f"{tmp} = quest_is_proxy({t}) ? {through} : ({t})->_{c_int(i)};")
        return tmp

    def tag(self, v: str, ts: Shape, access: str, view_map: Optional[ir.Var]) -> str:
        """The tag of the variant or option v, of shape ts, in its numbering:
        read as access says, or for a bounded type parameter's value, at its own
        view, through the view map of its type argument at the bound ts."""
        if view_map is not None:
            vm = self.name(view_map)
            return f"({vm}->index[{v}.tag])" if ts.kind == "variant" else f"quest_view_option_tag({v}, {vm})"
        return f"{v}.tag" if ts.kind == "variant" else self.option_tag(v, access)

    def view_payload(self, v: str, ts: Shape, tag: str, view_map: ir.Var, t: QType) -> str:
        """The payload of case tag of a variant held at its own view, read
        through the view map and converted to the bound's type for it, or a new
        tuple of an option's case components (after its ordinal, when t has one
        more component than the case), read so, as a value of type t."""
        vm = self.name(view_map)
        b = self.tag_index(ts, tag)
        case = ts.case(tag)
        if ts.kind == "variant":
            case_s = case.shape if case is not None and case.shape is not None else shape(t)
            return shape_qval_unwrap(f"quest_view_part({vm}, {c_int(b)}, {v}.payload)", case_s)
        tuple_s = shape(t)
        if tuple_s.kind != "tuple":
            # A payload that is not a tuple: its one component
            return shape_qval_unwrap(f"quest_view_option_component({v}, {vm}, {b}, 0)", tuple_s)
        struct = shape_tag(tuple_s)
        tmp = self.temp(f"{struct} *")
        self.emit(f"{tmp} = ({struct} *)quest_alloc(sizeof({struct}), "
                  f"{self.layout_ref(objectlayout.tuple_layout(tuple_s, struct, []))});")
        mark = self.begin_init(tmp)
        pt = case.shape if case is not None else None
        comps = [c.shape for c in pt.components] if pt is not None and pt.kind == "tuple" else [pt] if pt else []
        offset = len(tuple_s.components) - len(comps)
        if offset:
            self.emit(f"{tmp}->_0 = 0LL;")
        for j, comp in enumerate(comps):
            word = f"quest_view_option_component({v}, {vm}, {c_int(b)}, {c_int(j)})"
            slot = shape_qval_to_slot(word, tuple_s.components[j + offset].shape)
            self.emit(f"{tmp}->_{c_int(j + offset)} = {slot};")
        self.init_barrier(tmp, mark)
        return tmp

    @staticmethod
    def option_tag(v: str, access: str) -> str:
        """The tag of the option v, in its type's numbering, read as access says
        (through a proxy if it may be one)."""
        if access == ir.DIRECT:
            return f"(({v})->tag)"
        return f"(quest_is_proxy({v}) ? quest_proxy_tag({v}) : ({v})->tag)"

    def option_component(self, v: str, os: Shape, tag: str, i: Optional[int], access: str) -> str:
        """The slot form of component i (None: the payload, when it is not a
        tuple) of the payload of case tag of the option v of shape os, read as
        access says."""
        raw = f"{v}->u.qo_{tag}.val" if i is None else f"{v}->u.qo_{tag}._{c_int(i)}"
        if access == ir.DIRECT:
            return raw
        if access == ir.ORIGINAL:
            unproxied = f"(({shape_representation(os)})quest_unproxy({v}))"
            return f"{unproxied}->u.qo_{tag}.val" if i is None else f"{unproxied}->u.qo_{tag}._{c_int(i)}"
        case = os.case(tag)
        comp = case.shape if i is None else case.shape.components[i].shape
        tmp = self.temp(self.slot_c_type(comp))
        through = shape_qval_to_slot(f"quest_proxy_option_element({v}, {c_int(i or 0)})", comp)
        self.emit(f"{tmp} = quest_is_proxy({v}) ? {through} : {raw};")
        return tmp

    def slot_fields(self, args, shapes: list[Shape], embedded: tuple[int, ...]) -> list:
        """The fields of an aggregate being made: the atoms' C expressions
        (their slot forms), or for those the represent pass embedded,
        _FreshBoxes, which the aggregate's allocation makes room for
        (embedded_boxes)."""
        return [_FreshBox(self.atom(a), s) if i in embedded else self.atom(a)
                for i, (a, s) in enumerate(zip(args, shapes))]

    def holds_pointer(self, t: QType) -> bool:
        """Whether a value of type t holds a word that may be a pointer, which
        a store of it into an existing object must barrier (docs/collector.md
        §3.5)."""
        return any(k != objectlayout.SCALAR for k in objectlayout.representation_kinds(shape(t)))

    def layout_ref(self, layout: objectlayout.Layout) -> str:
        """The address of a layout of the unit, registering it."""
        return "&" + self.layouts.register(layout)

    @staticmethod
    def box_shapes(fields: list) -> list[Shape]:
        """The shapes of the fields boxed in an aggregate's allocation (the
        _FreshBoxes), in order."""
        return [f.shape for f in fields if isinstance(f, _FreshBox)]

    def closure_layout_of(self, code: str, o: ir.MakeClosure) -> objectlayout.Layout:
        """The layout of a closure, struct QClosure_<code>: its code pointer,
        then the fields C lays out after it: a Bool or Char capture is a byte,
        every other field a word or two, aligned to a word. The fields' words
        are counted from the code pointer's end, which C aligns as it would the
        struct's start."""
        kinds: list[int] = []
        offset = 0

        def word_at(i: int, k: int) -> None:
            while len(kinds) <= i:
                kinds.append(objectlayout.SCALAR)
            kinds[i] = k

        def words(ks: list[int]) -> None:
            nonlocal offset
            offset = (offset + 7) // 8 * 8
            for k in ks:
                word_at(offset // 8, k)
                offset += 8

        for _ in o.type_args:
            words([objectlayout.POINTER])
        for a in o.captures:
            t = a.type if isinstance(a, ir.Var) else a.shape.type
            if self.is_ok(t):
                words([objectlayout.SCALAR])
                continue
            rep = layout_of(shape(t)).representation
            if rep in ("QBool", "QChar"):
                word_at(offset // 8, objectlayout.SCALAR)
                offset += 1
            else:
                words(objectlayout.representation_kinds(shape(t)))
        return objectlayout.closure_layout(code, kinds, 8 * (len(kinds) + 1), f"sizeof(struct QClosure_{code})")

    def embedded_boxes(self, block: str, size: str, fields: list) -> tuple[str, list[str]]:
        """The size of an aggregate's allocation with room after it (size, at
        block) for the boxes of its fields that are _FreshBoxes, and the fields'
        slot forms, filling in those boxes: a field's box is immutable, so it
        may share the aggregate's allocation (one allocation rather than one per
        box)."""
        fresh = [f for f in fields if isinstance(f, _FreshBox)]
        if not fresh:
            return size, fields
        boxes = self.temp("QRecordVal *")
        values = []
        for f in fields:
            if isinstance(f, _FreshBox):
                k = len([v for v in values if isinstance(v, tuple)])
                values.append((k, f))
            else:
                values.append(f)
        out = []
        self.pending_embedded = (boxes, block)
        for v in values:
            if isinstance(v, tuple):
                k, f = v
                box_c = self.slot_c_type(f.shape)
                out.append((k, f"(({box_c})&{boxes}[{c_int(k)}])", f))
            else:
                out.append(v)
        return f"{size} + {c_int(len(fresh))} * sizeof(QRecordVal)", out

    def fill_embedded(self, fields: list) -> list[str]:
        """Fills in the embedded boxes of fields (from embedded_boxes),
        returning the fields' slot forms."""
        if self.pending_embedded is None:
            return fields
        boxes, block = self.pending_embedded
        self.pending_embedded = None
        self.emit(f"{boxes} = (QRecordVal *)({block} + 1);")
        out = []
        for f in fields:
            if isinstance(f, tuple):
                _, box, fresh = f
                self.emit(f"*{box} = {fresh.value};")
                out.append(box)
            else:
                out.append(f)
        return out

    pending_embedded: Optional[tuple[str, str]] = None

    def slot_address(self, ptr: str, s: Shape) -> str:
        """The address of a slot holding values of shape s, as the address of a
        location of the value (location_representation): a record's or variant's
        box, a Bool's or Char's word through its first byte (the slot holds 0 or
        1, or the character, in its low byte)."""
        slot_c, c = self.slot_c_type(s), shape_location_representation(s)
        return ptr if slot_c == c else f"(({c} *){ptr})"

    def located_shape(self, address: ir.Atom) -> Shape:
        """The shape of the values at an address (of a var or out location)."""
        s = shape(self.atom_type(address))
        return s.element if s.kind in ("cell", "out") else s

    def var_c_type(self, var: ir.Var) -> str:
        if id(var) in self.handler_vars:
            return "QExceptionState"
        if var.boxed:
            return self.slot_c_type(shape(var.type))
        c = self.c_type(var.type)
        if var.mutable and c == "void":
            return "QVal"
        if var.mutable and _arrives_as_word(c):
            # A mutable variable's location is its own, which may be passed to
            # a var or out parameter: a Bool's or a Char's a word
            return code_c_type(c)
        return c

    @staticmethod
    def is_ok(t: QType) -> bool:
        return shape(t).kind == "ok"

    def held(self, t: QType, kind: str) -> Shape:
        """The shape of t's values as held (see held_shape), which the IR
        guarantees is of the kind."""
        s = held_shape(t, kind)
        if s is None:
            raise NotImplementedError(f"C printing of a {kind} operation on a value of type {t}")
        return s

    def tag_shape(self, t: QType) -> Shape:
        """The variant or option shape of a value of type t that is switched on
        or tested."""
        s = held_shape(t, "variant") or held_shape(t, "option")
        if s is None:
            raise NotImplementedError(f"C printing of a tag test on a value of type {t}")
        return s

    def element_shape(self, a: ir.Atom) -> Shape:
        """The shape of the elements of an array atom."""
        s = shape(self.atom_type(a))
        if s.kind != "array":
            raise NotImplementedError(f"C printing of an array operation on a value of type {self.atom_type(a)}")
        return s.element

    def descriptor(self, d: ir.Descriptor) -> str:
        """A descriptor operand (ir/describe.py): a descriptor variable, a
        static descriptor, or a template instantiated at run time with its
        holes' descriptors."""
        match d:
            case ir.Var():
                return self.name(d)
            case ir.StaticDescriptor():
                form = echo_descriptor_form(d.type, self.ctx) if d.echo else None
                return (form or self.static_form(d.type)).c_expr
            case ir.Instantiate():
                form = self.static_form(d.template)
                if form.kind in ("base", "bound_var"):
                    return form.c_expr
                args = comma(self.descriptor(a) for a in d.args)
                return (f"quest_instantiate_descriptor({form.c_expr}, {c_int(len(d.args))}, "
                        f"(const QTypeDescriptor *const[]){{ {args} }})")
            case _:
                raise NotImplementedError("C code generation: a run-time use of a type without its descriptor")

    def static_form(self, t: QType):
        try:
            return descriptor_form(t, self.ctx)
        except MissingDescriptorError as e:
            raise NotImplementedError(f"C code generation: {e}") from None

    def static_descriptor(self, t: QType) -> str:
        """The static descriptor of a closed type (a part of another's, as the
        declarations name it)."""
        return self.static_form(t).c_expr

    # Output

    def emit(self, line: str) -> None:
        if _CALL_RE.search(line) and not line.startswith("quest_barrier"):
            # A call may collect. An object being initialized that an earlier
            # call may have left old is logged first, for the stores since
            # that call (begin_init)
            for obj, mark in self.fs.inits:
                if self.calls > mark:
                    self.lines.append("    " * self.indent + f"quest_barrier({obj});")
            self.calls += 1
        self.lines.append("    " * self.indent + line)

    def begin_init(self, obj: str) -> int:
        """Before an object's initializing stores, which have no barrier, as
        a young object's need none: the object stays young until a call, in
        which a collection may run and mark it old (collector.md §3.5), and
        the stores after that call must be logged before the next collection.
        So from the second call on, emit logs the object before the call, and
        init_barrier logs it after the last store. Returns the mark to end
        with."""
        self.fs.inits.append((obj, self.calls))
        return self.calls

    def init_barrier(self, obj: str, mark: int) -> None:
        """After the initializing stores begin_init began: logs the object if
        a call was printed since its allocation."""
        while self.fs.inits and self.fs.inits.pop()[0] != obj:
            pass
        if self.calls > mark:
            self.emit(f"quest_barrier({obj});")

    # Atoms and operations

    def atom(self, a: ir.Atom) -> str:
        if isinstance(a, ir.Const):
            return self.const(a)
        if self.is_ok(a.type):
            return "Q_OK_VAL"
        name = self.name(a)
        if id(a) in self.handler_vars:
            return f"{name}.exc"
        if a.mutable and self.is_pointer_param(a):
            return f"(*(*{name}))" if a.boxed else f"(*{name})"
        if a.boxed and a.mutable:
            # A boxed mutable variable holds its location's box (a boxed value
            # is the box itself)
            return f"(*{name})"
        return name

    def is_pointer_param(self, var: ir.Var) -> bool:
        f = self.fs.function
        return f is not None and any(v is var and mode != "value" for v, mode in f.params)

    def location_c_type(self, t: QType) -> str:
        """The C type of a location of a value of t (location_representation): a
        record or variant boxed."""
        return shape_location_representation(shape(t))

    def string_literal(self, s: str) -> str:
        """The string literal s: its static object, defined once in the unit,
        and the same at every evaluation (docs/extensions.md, String Literals)."""
        name = self.string_objects.get(s)
        if name is None:
            name = f"qsl_{len(self.string_objects) + 1}"
            self.string_objects[s] = name
        return f"((QString *)&{name}.string)"

    def string_definitions(self) -> list[str]:
        return [f"static Q_UNUSED const QStaticString {name} = {{ Q_STATIC_STRING_HEADER, "
                f"{{ {c_int_literal(len(s))}, (char *){c_string(s)} }} }};"
                for s, name in self.string_objects.items()]

    def const(self, c: ir.Const) -> str:
        v = c.value
        if v is None:
            return "Q_OK_VAL"
        if isinstance(v, bool):
            return "true" if v else "false"
        match c.shape.kind:
            case "int":
                return c_int_literal(v)
            case "real":
                return c_real(v)
            case "char":
                return c_char(v)
            case "string":
                return self.string_literal(v)
        raise NotImplementedError(f"constant {repr(v)} of shape {c.shape.kind}")

    def operation(self, o, result: Optional[ir.Var]) -> str:
        match o:
            case ir.Var() | ir.Const():
                return self.atom(o)
            case ir.Prim(op=op, args=args, offset=offset, access=access):
                return self.prim(op, args, offset, access, o.descriptor)
            case ir.Ordinal(value=v, cases=cases, access=access):
                # The tag numbers the shape's cases, ordered by name; the
                # ordinal counts in the static type's order
                ts = self.tag_shape(self.atom_type(v))
                tag = self.tag(self.atom(v), ts, access, o.view_map)
                names = tuple(c.name for c in ts.cases)
                return tag if names == cases else f"{index_table([cases.index(n) for n in names])}[{tag}]"
            case ir.Call():
                return self.call(o)
            case ir.ModuleMember(module=module, member=member):
                return self.module_member(module, member)
            case ir.Builtin(name=name):
                return f"(&{mangle_ident(name)}_closure)"
            case ir.External(symbol=symbol):
                t = result.type if result is not None else None
                if t is not None and self.is_function(t):
                    return self.external_closure(o, t)
                return symbol
            case ir.CallExternal(args=args):
                return self.external_call(o, [self.descriptor(d) for d in o.descriptors], [self.atom(a) for a in args])
            case ir.MakeClosure():
                return self.make_closure(o, result)
            case ir.EnvField(env=env, index=index):
                return f"{self.name(env)}->c{c_int(index)}"
            case ir.Convert(value=v, plan=plan):
                if plan.kind == "unbox" and result is not None and result.boxed:
                    # A QVal word holds a record or variant as its box
                    return shape_qval_to_slot(self.atom(v), shape(plan.target))
                if plan.kind == "box" and isinstance(v, ir.Var) and v.boxed and not v.mutable:
                    # A box is a record's or variant's QVal word
                    return shape_slot_to_qval(self.atom(v), shape(plan.source))
                return self.convert(self.atom(v), plan, v)
            case ir.MakeException(name=name):
                return call("quest_alloc_exception", [c_string(name)])
            case ir.ExceptionPayload(exception=e):
                # In its slot form (a record or variant, for a boxed variable)
                return shape_qval_to_slot(f"{self.name(e)}.payload", shape(result.type))
            case ir.CaughtException(exception=e):
                return call("quest_raised_capture", [f"&{self.name(e)}"])
            case ir.IsSet(var=var):
                # A cell declared without a value is null until assigned
                # (VarDecl): a pointer, or a QVal's word
                if self.var_c_type(var) == "QVal":
                    return f"({self.name(var)}.i != 0)"
                return f"({self.name(var)} != NULL)"
            case ir.AddrVar(var=var):
                if self.is_pointer_param(var):
                    return self.name(var)
                if id(var) in self.fs.volatile:
                    return f"(({self.location_c_type(var.type)} *)&{self.name(var)})"
                return f"(&{self.name(var)})"
            case ir.AddrCell(init=cell):
                cell_c = self.temp(self.location_c_type(self.atom_type(cell)))
                self.emit(f"{cell_c} = {self.atom(cell)};")
                return f"(&{cell_c})"
            case ir.Load(address=a):
                return f"(*{self.atom(a)})"
            case ir.AddrField(base=base, name=name):
                ptr, field = self.record_slot(self.atom(base), self.held(self.atom_type(base), "record"), name,
                                              o.view_map)
                return self.slot_address(ptr, field)
            case ir.AddrComponent(base=base, index=index, view_map=vm) if vm is not None:
                component = resolved_shape(shape(self.atom_type(base))).components[index].shape
                slot = f"quest_view_tuple_slot({self.atom(base)}, {self.name(vm)}, {c_int(index)})"
                return self.slot_address(f"(({self.slot_c_type(component)} *){slot})", component)
            case ir.AddrComponent(base=base, index=index, access=access):
                ts = resolved_shape(shape(self.atom_type(base)))
                component = ts.components[index].shape
                b = self.atom(base)
                address = self.slot_address(f"(&({b}->_{c_int(index)}))", component)
                if access == ir.DIRECT:
                    return address
                if access == ir.ORIGINAL:
                    unproxied = f"(({self.c_type(ts.type)})quest_unproxy({b}))"
                    return self.slot_address(f"(&({unproxied}->_{c_int(index)}))", component)
                through = f"(({shape_location_representation(component)} *)quest_proxy_slot({b}, {c_int(index)}))"
                return f"(quest_is_proxy({b}) ? {through} : {address})"
            case ir.AddrElement(base=base, index=index, offset=offset):
                return self.array_slot(self.atom(base), self.atom(index), self.element_shape(base), offset)
            case ir.MakeTuple(args=args, embedded=embedded):
                shapes = [c.shape for c in shape(result.type).components]
                return self.make_tuple(result.type, self.slot_fields(args, shapes, embedded))
            case ir.TupleField(tuple=t, index=index, view_map=vm) if vm is not None:
                # A tuple-bounded type parameter's value: through the view map,
                # converted to the bound's type
                comp = resolved_shape(shape(self.atom_type(t))).components[index].shape
                element = call("quest_view_tuple_element", [self.atom(t), self.name(vm), c_int(index)])
                return shape_qval_unwrap(element, comp)
            case ir.TupleField(tuple=t, index=index, access=access):
                return self.tuple_component(self.atom(t), resolved_shape(shape(self.atom_type(t))), index, access)
            case ir.MakeRecord():
                return self.make_record(o, result)
            case ir.RecordField(record=r, name=name):
                return self.record_field(self.atom(r), self.held(self.atom_type(r), "record"), name, o)
            case ir.MakeVariant(tag=tag, payload=payload):
                vs = self.held(result.type, "variant")
                index = self.tag_index(vs, tag)
                if payload is None:
                    return f"((QVariantVal){{ .tag = {c_int_literal(index)}, .payload = Q_OK_VAL }})"
                case = vs.case(tag)
                case_s = case.shape if case is not None and case.shape is not None else shape(self.atom_type(payload))
                word = shape_slot_to_qval(self.atom(payload), case_s)
                return f"((QVariantVal){{ .tag = {c_int_literal(index)}, .payload = {word} }})"
            case ir.MakeOption():
                return self.make_option(o, result.type)
            case ir.IsTag(value=v, tag=tag, access=access):
                ts = self.tag_shape(self.atom_type(v))
                tag_c = self.tag(self.atom(v), ts, access, o.view_map)
                return f"({tag_c} == {c_int_literal(self.tag_index(ts, tag))})"
            case ir.Payload():
                return self.payload(o, result.type)
            case ir.MakeArray(args=args):
                elem = shape(result.type).element
                return self.make_array([self.array_element(a, elem) for a in args], result.type)
            case ir.ArrayRep(count=count, init=init, offset=offset):
                n = f"quest_check_array_count_at({self.atom(count)}, {self.site(offset)})"
                elem = shape(result.type).element
                return (f"quest_array_new({n}, {self.array_element(init, elem)}, "
                        f"&{objectlayout.ARRAY_SYMBOLS[objectlayout.slot_kind(elem)]})")
            case ir.TypeApp():
                return self.type_app(o, result)
            case ir.MakeAuto(auto_type=auto_t, payload=payload):
                return self.make_auto(o.descriptor, auto_t, payload)
            case ir.Index(array=a, index=i, offset=offset):
                arr, idx = self.atom(a), self.atom(i)
                self.emit(f"quest_check_array_bounds_at({arr}, {idx}, {self.site(offset)});")
                # In its slot form (a record or variant, for a boxed variable)
                return shape_qval_to_slot(f"({arr}->data[{idx}])", self.element_shape(a))
        raise NotImplementedError(f"C printing of {type(o).__name__}")

    def convert(self, c: str, plan: ir.Plan, source: Optional[ir.Atom] = None) -> str:
        """The C expression for the value of C expression c converted as plan
        says: the C for a `convert` operation, whose plan the represent pass
        chose (_plan in ir/represent.py; ir.Plan lists the kinds). A plan that
        needs more than an expression emits statements first, and returns a
        temporary holding the result.

        For example, where the plan's kind is

        - box: a native value into a QVal, the one word in which generic code
          holds a value of an unbounded type parameter, and unbox, back:
              ((QVal){ .i = (int64_t)(2LL) })        (l_t_2.i)
        - record_view: a record seen at a supertype, which needs the table of
          field offsets for that type, looked up by the runtime:
              quest_record_view(g_r0, (&quest_type_QT_record_48ec741d...))
        - variant_tags: a variant's tag renumbered for a supertype, through a
          static table (CDeclarationEmitter.emit_coercion_tables):
              ((QVariantVal){ .tag = tagmap_..._a_Int_c_Int[_t3.tag],
                              .payload = _t3.payload })
        - cast: the same pointer through another struct type whose layout
          agrees. A cast between two tuple types is recorded (tuple_casts), so
          that a static assertion checks that the layouts do agree:
              ((QTuple_Int *)g_t0)
        - unproxy: a tuple or option that may be a proxy (a stand-in showing
          the original at another view, docs/c-representation.md §5.8) used
          where it cannot be one, which the original serves:
              ((QTuple_Int *)quest_unproxy(c))
        - slot_box and slot_unbox: a record or variant into, or out of, the
          box an aggregate's slot holds it in, (*c) for slot_unbox;
        - view and runtime: converted by the runtime between the descriptors of
          two types (quest_convert), through a QVal;
        - adapt: a closure wrapped in a new closure whose function is a thunk
          (adapter) converting the arguments and the result, and whose
          environment is the original closure; when source, the IR atom
          converted, is a known function (known_source), a static closure of
          an adapter calling it, the same one at each conversion, as the
          self-hosted compiler's thunk pass makes (docs/ir.md section 8.4.1),
          so that two conversions of one function are the same value;
        - copy: a new tuple, each component read from the source and converted
          by its own plan."""
        match plan.kind:
            case "box":
                return qval_wrap(c, plan.source)
            case "unbox":
                return qval_unwrap(c, plan.target, self.ctx)
            case "record_view":
                return f"quest_record_view({c}, {self.descriptor(plan.descriptors[0])})"
            case "variant_tags":
                table = plan.tag_map
                v = self.temp("QVariantVal")
                self.emit(f"{v} = {c};")
                tagmap = f"tagmap_{type_tag(table.target)}_{type_tag(table.source)}"
                return f"((QVariantVal){{ .tag = {tagmap}[{v}.tag], .payload = {v}.payload }})"
            case "cast":
                source_s, target_s = shape(plan.source), shape(plan.target)
                if source_s.kind == target_s.kind == "tuple" and shape_tag(source_s) != shape_tag(target_s):
                    self.tuple_casts[(shape_tag(target_s), shape_tag(source_s))] = (target_s.structure,
                                                                                    source_s.structure)
                return f"(({self.c_type(plan.target)}){c})"
            case "unproxy":
                return f"(({self.c_type(plan.target)})quest_unproxy({c}))"
            case "slot_box":
                return shape_slot_store(c, shape(plan.source))
            case "slot_unbox":
                return f"(*{c})"
            case "view":
                source_d, target_d = (self.descriptor(d) for d in plan.descriptors)
                converted = f"quest_convert({qval_wrap(c, plan.source)}, {source_d}, {target_d})"
                return qval_unwrap(converted, plan.target, self.ctx)
            case "adapt":
                if plan.captured_args:
                    return self.capturing_adapter(c, plan)
                if source is not None and (known := self.known_source(source)) is not None:
                    return self.static_adapter(plan, *known)
                thunk = self.adapter(plan)
                clos = self.temp("QAdaptClosure *")
                self.emit(f"{clos} = (QAdaptClosure *)quest_alloc(sizeof(QAdaptClosure), &quest_layout_adapt_closure);")
                mark = self.begin_init(clos)
                self.emit(f"{clos}->fn = (void *){self.entry_of(thunk)};")
                self.emit(f"{clos}->orig = (const QClosure *)({c});")
                self.init_barrier(clos, mark)
                return f"((QClosure *){clos})"
            case "runtime":
                instantiation, to_generic = plan.layout
                generic_t = plan.target if to_generic else plan.source
                native_t = generic_t.substitute(instantiation)
                from_t, to_t = (native_t, generic_t) if to_generic else (generic_t, native_t)
                from_d, to_d = (self.descriptor(d) for d in plan.descriptors)
                converted = f"quest_convert({qval_wrap(c, from_t)}, {from_d}, {to_d})"
                return qval_unwrap(converted, to_t, self.ctx)
            case "copy":
                src = self.temp(f"{self.c_type(plan.source)}")
                self.emit(f"{src} = {c};")
                fields = []
                source_s, target_s = shape(plan.source), shape(plan.target)
                for i, (tc, fp) in enumerate(zip(target_s.components, plan.fields)):
                    sc = source_s.components[i].shape
                    fc = self.tuple_component(src, source_s, i, plan.access[i])
                    if fp is not None and fp.kind == "view":
                        # Converted by descriptor, from the slot's QVal form to
                        # the target slot's
                        source_d, target_d = (self.descriptor(d) for d in fp.descriptors)
                        converted = f"quest_convert({shape_slot_to_qval(fc, sc)}, {source_d}, {target_d})"
                        fields.append(shape_qval_to_slot(converted, tc.shape))
                    elif fp is not None:
                        fields.append(shape_slot_store(self.convert(shape_slot_load(fc, sc), fp), tc.shape))
                    elif self.slot_c_type(sc) == self.slot_c_type(tc.shape):
                        fields.append(fc)
                    else:
                        fields.append(shape_qval_to_slot(shape_slot_to_qval(fc, sc), tc.shape))
                return self.make_tuple(plan.target, fields)
        raise NotImplementedError(f"conversion plan {plan.kind}")

    # Thunks: closures adapted to other signatures, and polymorphic closures
    # applied to types

    def auxiliary(self):
        """Prints an auxiliary function (a thunk) while printing another: the
        printing state is saved, and restored on leaving the with block."""
        printer = self

        class _Saved:
            def __enter__(self_inner):
                self_inner.saved = (printer.fs, printer.lines, printer.indent)
                printer.fs = _FunctionState(None)
                printer.lines = []
                printer.indent = 1
                return self_inner

            def __exit__(self_inner, *exc):
                printer.fs, printer.lines, printer.indent = self_inner.saved
                return False

        return _Saved()

    def thunk_params(self, descriptor_params, params) -> tuple[list[str], list[str], list[str]]:
        """A thunk's parameter declarations (after its environment), and the
        names of its descriptor parameters (its descriptor variables,
        ir.DescriptorParam, or as many as there are if they are counted) and
        value parameters. A thunk is a closure's code, of its convention
        (code_c_type)."""
        decls, descs, names = [], [], []
        count = descriptor_params if isinstance(descriptor_params, int) else len(descriptor_params)
        for k in range(count):
            descs.append(f"qd_{c_int(k)}")
            decls.append(f"const QTypeDescriptor *qd_{c_int(k)}")
            if not isinstance(descriptor_params, int):
                self.names[id(descriptor_params[k].var)] = f"qd_{c_int(k)}"
        for i, p in enumerate(params):
            names.append(f"qa_{c_int(i)}")
            if p.is_var or p.is_out:
                decls.append(f"{self.location_c_type(p.type_val)} *qa_{c_int(i)}")
            else:
                c_t = "QVal" if self.is_ok(p.type_val) else code_c_type(self.c_type(p.type_val))
                decls.append(f"{c_t} qa_{c_int(i)}")
        return decls, descs, names

    def thunk(self, name: str, ret: str, decls: list[str], prologue: list[str]) -> None:
        """Adds a thunk's definition, from the lines printed (in auxiliary())
        and its own declarations."""
        body = [f"    {line}" for line in prologue]
        body.extend(f"    {c_t} {n};" for c_t, n in self.fs.locals)
        body.extend(self.lines)
        sig = f"static Q_UNUSED {code_c_type(ret)} {call(name, ['void *_raw_env'] + decls)}"
        self.thunk_decls.append(sig + ";")
        self.thunk_defs.extend([sig + " {", *body, "}", ""])
        # A thunk is a closure's code: one that takes or returns a Real has an
        # entry of the closure convention (closure_c_type), its closures'
        entry_params, entry_args = ["void *_raw_env"], ["_raw_env"]
        for decl in decls:
            c_t, n = _declared(decl)
            entry_params.append(f"{closure_c_type(c_t)} {n}")
            entry_args.append(f"{n}.r" if c_t == "QReal" else n)
        if ret == "QReal" or any(_declared(decl)[0] == "QReal" for decl in decls):
            self.thunk_entries.add(name)
            entry = f"static Q_UNUSED {closure_c_type(code_c_type(ret))} {call(name + '_entry', entry_params)}"
            called = call(name, entry_args)
            self.thunk_decls.append(entry + ";")
            self.thunk_defs.extend([entry + " {", "    " + (f"return (QVal){{ .r = {called} }};" if ret == "QReal"
                                                         else f"return {called};"), "}", ""])

    def entry_of(self, thunk: str) -> str:
        """The symbol a closure of a thunk points to: its entry's, if it has
        one (thunk)."""
        return thunk + "_entry" if thunk in self.thunk_entries else thunk

    def adapter(self, plan: ir.Plan, known: Optional[str] = None) -> str:
        """The thunk adapting a closure of plan.source's type to plan.target's
        (an adapt plan): of the closure its environment holds, or, when known,
        of the closure that C expression gives (static_adapter). An adapter
        that captures descriptors (ir.Plan.captured_descriptors) has an
        environment of its own (capturing_adapter), which holds them after the
        closure, and is never of a known closure."""
        captured = tuple(tp.symbol_id for tp in plan.captured_params)
        key = ("adapt", type_identity_key(plan.source), type_identity_key(plan.target), self.layout_key(plan.layout),
               captured, known)
        if key in self.thunks:
            return self.thunks[key]
        name = self.fresh_name("qa_adapt")
        self.thunks[key] = name
        n = len(captured)
        env_struct = self.adapter_env(name)
        if n:
            self.thunk_decls.append(
                f"typedef struct {{ void *fn; const QClosure *orig; const QTypeDescriptor *desc[{c_int(n)}]; }} "
                f"{env_struct};"
            )
        _, s_params, s_result = fun_shape_signature(plan.source)
        _, t_params, t_result = fun_shape_signature(plan.target)
        with self.auxiliary():
            # The thunk's descriptor parameters are its descriptor variables,
            # which its plans' descriptors use, as are the captured
            # descriptors, read from its environment
            decls, descs, names = self.thunk_params(plan.thunk_params, t_params)
            captures = []
            for i, p in enumerate(plan.captured_descriptors):
                self.names[id(p.var)] = f"qc_{c_int(i)}"
                captures.append(f"const QTypeDescriptor *qc_{c_int(i)} = (({env_struct} *)_raw_env)->desc[{c_int(i)}];")
            args, after = self.thunk_arguments(names, t_params, s_params, plan.fields, plan.writebacks)
            fn = f"(({closure_fn_ptr_type(plan.source, self.ctx)})(orig->fn))"
            self.finish_thunk_call(self.closure_call(fn, ['(void *)orig'] + descs, args, s_params, s_result),
                                   s_result, t_result, plan.fields[-1], after)
            ret = "QVal" if self.is_ok(t_result) else self.c_type(t_result)
            if known is not None:
                orig = f"(const QClosure *){known}"
            elif n:
                orig = f"(({env_struct} *)_raw_env)->orig"
            else:
                orig = "((const QAdaptClosure *)_raw_env)->orig"
            self.thunk(name, ret, decls, [f"const QClosure *orig = {orig};"] + captures
                       + ([] if known is None else ["(void)_raw_env;"])
                       + [f"(void){d};" for d in descs] + [f"(void)qc_{c_int(i)};" for i in range(n)])
        return name

    @staticmethod
    def adapter_env(thunk: str) -> str:
        """The struct of the environment of a capturing adapter's closure."""
        return f"QAdaptEnv_{thunk}"

    def capturing_adapter(self, c: str, plan: ir.Plan) -> str:
        """A closure c adapted to plan.target's type by an adapter whose plans
        convert by descriptors of type parameters of the function (or thunk)
        the conversion is in (ir.Plan.captured_args): one object, holding the
        adapter's code pointer, the closure, and those descriptors, as the
        self-hosted compiler's thunk pass makes it a closure capturing them. It
        is a new closure at each conversion, even of a known function, since
        the descriptors are known only at run time."""
        thunk = self.adapter(plan)
        env_struct = self.adapter_env(thunk)
        n = len(plan.captured_args)
        descs = [self.descriptor(d) for d in plan.captured_args]
        env = self.temp(f"{env_struct} *")
        env_layout = objectlayout.closure_layout(env_struct, [objectlayout.POINTER] * (1 + n), 8 * (2 + n),
                                                 f"sizeof({env_struct})")
        self.emit(f"{env} = ({env_struct} *)quest_alloc(sizeof({env_struct}), {self.layout_ref(env_layout)});")
        mark = self.begin_init(env)
        self.emit(f"{env}->fn = (void *){self.entry_of(thunk)};")
        self.emit(f"{env}->orig = (const QClosure *)({c});")
        for i, d in enumerate(descs):
            self.emit(f"{env}->desc[{c_int(i)}] = {d};")
        self.init_barrier(env, mark)
        return f"((QClosure *){env})"

    def known_source(self, v: ir.Atom) -> Optional[tuple[tuple, Optional[str], Any]]:
        """Whether v, converted, is a function known where it is printed: a
        closure of a function without captures or type arguments, a builtin,
        an external C function, or an imported module's member (whose closure
        the module makes once). Gives its key, the constant C expression of its closure
        (None for an imported member, read where the adapter calls it), and
        the member."""
        if not isinstance(v, ir.Var) or v.mutable:
            return None
        member = self.members.get(id(v))
        if member is not None and isinstance(member.module, ir.Module):
            # This unit's own module: the member is the variable it binds
            v = member.module.members[member.member]
            member = None
        if member is not None:
            return ("member", member.module.canonical_path, member.member), None, member
        closure = self.closures.get(id(v))
        if closure is not None and not closure.captures and not closure.type_args:
            code = self.code_name(closure.code)
            return ("function", code), f"(&{code}_closure)", None
        builtin = self.builtins.get(id(v))
        if builtin is not None:
            return ("builtin", builtin.name), f"(&{mangle_ident(builtin.name)}_closure)", None
        external = self.externals.get(id(v))
        if external is not None:
            return ("external", external.symbol), self.external_closure(external, v.type), None
        return None

    def static_adapter(self, plan: ir.Plan, key: tuple, orig: Optional[str], member) -> str:
        """The static closure of an adapter of a known function (known_source)
        to plan.target's type: one for each function and plan in the unit."""
        full = ("static_adapt", key, type_identity_key(plan.source), type_identity_key(plan.target),
                self.layout_key(plan.layout))
        if full not in self.thunks:
            if orig is None:
                with self.auxiliary():
                    read = self.module_member(member.module, member.member)
                thunk = self.adapter(plan, read)
            else:
                thunk = self.adapter(plan, orig)
            name = self.fresh_name("qs_adapt")
            self.thunks[full] = name
            orig_c = "NULL" if orig is None else f"(const QClosure *){orig}"
            self.thunk_decls.append(f"static Q_UNUSED QAdaptClosure {name}_closure = "
                                    f"{{ (void *){self.entry_of(thunk)}, {orig_c} }};")
        return f"((QClosure *)&{self.thunks[full]}_closure)"

    def thunk_arguments(self, names: list[str], params, callee_params, plans, writebacks) -> tuple[list[str], list]:
        """The arguments a thunk passes on for its parameters (names, of params)
        to the closure's (callee_params), each converted by its plan, if any,
        and the lines that write var and out parameters back after the call. A
        var or out parameter whose plans convert nothing passes its location on
        as it is; else the thunk passes a temporary of the closure's parameter
        type, which starts from the location's value converted (for an out
        parameter whose temporary starts unassigned, null: the location is
        written only if the callee assigned it), and is converted back into the
        location after the call (ir.TypeApp.writebacks)."""
        args, after = [], []
        for i, (name, param) in enumerate(zip(names, params)):
            in_plan = plans[i] if i < len(plans) else None
            back = writebacks[i] if i < len(writebacks) else None
            if not (param.is_var or param.is_out):
                args.append(name if in_plan is None else self.convert(name, in_plan))
                continue
            if in_plan is None and back is None:
                args.append(name)
                continue
            source = callee_params[i].type_val
            s_shape, t_shape = shape(source), shape(param.type_val)
            temp = self.temp(self.location_c_type(source))
            unassigned = param.is_out and starts_unassigned(source)
            if unassigned:
                self.emit(f"{temp} = NULL;")
            else:
                current = shape_slot_load(f"(*{name})", t_shape)
                value = current if in_plan is None else self.convert(current, in_plan)
                self.emit(f"{temp} = {shape_slot_store(value, s_shape)};")
            args.append(f"(&{temp})")
            # The writeback, printed after the call
            saved = self.lines
            self.lines = []
            if unassigned:
                self.emit(f"if ({temp} != NULL) {{")
                self.indent += 1
            written = shape_slot_load(temp, s_shape)
            converted = written if back is None else self.convert(written, back)
            self.emit(f"*{name} = {shape_slot_store(converted, t_shape)};")
            if self.holds_pointer(param.type_val):
                self.emit(f"quest_barrier_slot({name});")
            if unassigned:
                self.indent -= 1
                self.emit("}")
            after.append(self.lines)
            self.lines = saved
        return args, after

    def finish_thunk_call(self, called: str, source_result: QType, target_result: QType, result_plan,
                          after: list = ()) -> None:
        """Prints a thunk's call and its return of the result, converted by
        result_plan, with the writebacks of its var and out parameters
        (thunk_arguments) between the two."""

        def write_back() -> None:
            for lines in after:
                self.lines.extend(lines)

        if self.is_ok(target_result) or self.is_ok(source_result):
            # A closure returning Ok returns Q_OK_VAL's word, as its thunk
            # does, adapted to Ok or to a generic result (Ok at a type
            # parameter)
            assert self.is_ok(target_result) or self.c_type(target_result) == "QVal", \
                f"adapting an Ok result to {target_result}"
            if self.is_ok(source_result) and not after:
                self.emit(f"return {called};")
            else:
                self.emit(f"(void)({called});")
                write_back()
                self.emit("return Q_OK_VAL;")
            return
        if result_plan is None and not after:
            self.emit(f"return {called};")
            return
        r = self.temp(self.c_type(source_result))
        self.emit(f"{r} = {called};")
        write_back()
        self.emit(f"return {r if result_plan is None else self.convert(r, result_plan)};")

    @staticmethod
    def layout_key(layout) -> tuple:
        if layout is None:
            return ()
        instantiation, to_generic = layout
        return (to_generic, tuple(sorted((k, type_identity_key(t)) for k, t in instantiation.items())))

    def type_app(self, o: ir.TypeApp, result: ir.Var) -> str:
        """A polymorphic value applied to types: a closure binding the type
        arguments' descriptors (converting its arguments to the function's
        generic layouts and its result back), or, for a polymorphic value of no
        parameters, its value at the type arguments."""
        if o.callee is not None:
            orig_t, clos = o.callee.type, self.atom(o.callee)
        elif isinstance(o.module, ir.Module):
            member = o.module.members[o.member]
            orig_t, clos = member.type, self.atom(member)
        else:
            orig_t, clos = o.callee_type, self.module_member(o.module, o.member)
        descs = [self.descriptor(d) for d in o.descriptors]
        if o.thunk_params is None:
            if o.callee is None and isinstance(o.module, ir.Import):
                called = call(mangle_module_ident(mangle_module_name(o.module.canonical_path), o.member), descs)
            else:
                fn_ptr = closure_fn_ptr_type(orig_t, self.ctx)
                _, _, orig_result = fun_shape_signature(orig_t)
                called = self.closure_call(f"(({fn_ptr})({clos}->fn))", [f"(void *){clos}"] + descs, [], (),
                                           orig_result)
            p = o.plans[0]
            return called if p is None else self.convert(called, p)
        thunk, env_struct = self.type_app_thunk(orig_t, result.type, o)
        # One object, the thunk's closure: its code pointer, the closure it
        # applies, and the descriptors
        env = self.temp(f"{env_struct} *")
        env_layout = objectlayout.closure_layout(env_struct, [objectlayout.POINTER] * (1 + max(len(descs), 1)),
                                                 8 * (2 + max(len(descs), 1)), f"sizeof({env_struct})")
        self.emit(f"{env} = ({env_struct} *)quest_alloc(sizeof({env_struct}), {self.layout_ref(env_layout)});")
        mark = self.begin_init(env)
        self.emit(f"{env}->fn = (void *){self.entry_of(thunk)};")
        self.emit(f"{env}->orig = {clos};")
        for i, d in enumerate(descs):
            self.emit(f"{env}->desc[{c_int(i)}] = {d};")
        self.init_barrier(env, mark)
        return f"((QClosure *){env})"

    def type_app_thunk(self, orig_t: QType, target_t: QType, o: ir.TypeApp) -> tuple[str, str]:
        """The thunk of a type application (and its environment's struct),
        converting its arguments and result by the plans the represent pass made
        (ir.TypeApp.plans), with the descriptors the describe pass gave them
        (its own descriptor variables, ir.TypeApp.thunk_params, and static
        ones)."""
        type_args, plans = o.type_args, o.plans
        key = ("type_app", type_identity_key(orig_t), type_identity_key(target_t),
               tuple(type_identity_key(t) for t in type_args))
        if key in self.thunks:
            return self.thunks[key]
        name = self.fresh_name("qa_type_app")
        env_struct = f"QTypeAppEnv_{name}"
        self.thunks[key] = (name, env_struct)
        n = len(type_args)
        self.thunk_decls.append(
            f"typedef struct {{ void *fn; QClosure *orig; const QTypeDescriptor *desc[{c_int(max(n, 1))}]; }} "
            f"{env_struct};"
        )
        _, o_params, o_result = fun_shape_signature(orig_t)
        _, t_params, t_result = fun_shape_signature(target_t)
        with self.auxiliary():
            decls, descs, names = self.thunk_params(o.thunk_params, t_params)
            args, after = self.thunk_arguments(names, t_params, o_params, plans[:-1], o.writebacks)
            env_descs = [f"_env->desc[{c_int(i)}]" for i in range(n)]
            call_args = ["(void *)_env->orig"] + env_descs + descs + args
            fn = f"(({closure_fn_ptr_type(orig_t, self.ctx)})(_env->orig->fn))"
            self.finish_thunk_call(self.closure_call(fn, call_args[:1 + n] + descs, args, o_params, o_result),
                                   o_result, t_result, plans[-1], after)
            ret = "QVal" if self.is_ok(t_result) else self.c_type(t_result)
            self.thunk(name, ret, decls, [f"{env_struct} *_env = ({env_struct} *)_raw_env;"]
                       + [f"(void){d};" for d in descs])
        return name, env_struct

    # Aggregates (laid out as docs/c-representation.md §5 says)

    @staticmethod
    def tag_index(s: Shape, tag: Optional[str]) -> int:
        """The index of a case of a variant or option shape."""
        return next((i for i, case in enumerate(s.cases) if case.name == tag), 0)

    def make_tuple(self, t: QType, fields: list) -> str:
        """A new tuple of type t of the fields (slot forms, or _FreshBoxes,
        which its allocation makes room for)."""
        struct = shape_tag(shape(t))
        self.c_type(t)
        tmp = self.temp(f"{struct} *")
        boxes = self.box_shapes(fields)
        size, fields = self.embedded_boxes(tmp, f"sizeof({struct})", fields)
        self.emit(f"{tmp} = ({struct} *)quest_alloc({size}, "
                  f"{self.layout_ref(objectlayout.tuple_layout(shape(t), struct, boxes))});")
        mark = self.begin_init(tmp)
        for i, c in enumerate(self.fill_embedded(fields)):
            self.emit(f"{tmp}->_{c_int(i)} = {c};")
        self.init_barrier(tmp, mark)
        return tmp

    def make_record(self, o: ir.MakeRecord, result: ir.Var) -> str:
        """A new record, made in its box (the payload following it in one
        allocation): the box, for a boxed variable, or the record."""
        fields = o.fields
        concrete = QRecordType(tuple(
            QRecordField(name=n, type_val=self.atom_type(a), is_var=is_var) for n, a, is_var in fields
        ))
        held = held_shape(result.type, "record")
        target = held.structure if held is not None else concrete
        struct = record_struct_name(concrete, self.ctx)
        box = self.temp("QRecordVal *")
        payload = self.temp(f"{struct} *")
        stored = [(i, n, a) for i, (n, a, _) in enumerate(fields) if not self.is_ok(self.atom_type(a))]
        fresh = [_FreshBox(self.atom(a), shape(self.atom_type(a))) if i in o.embedded else self.atom(a)
                 for i, _, a in stored]
        boxes = self.box_shapes(fresh)
        size, values = self.embedded_boxes(payload, f"sizeof(QRecordVal) + sizeof({struct})", fresh)
        self.emit(f"{box} = (QRecordVal *)quest_alloc({size}, "
                  f"{self.layout_ref(objectlayout.record_layout(concrete, struct, boxes))});")
        mark = self.begin_init(box)
        self.emit(f"{payload} = ({struct} *)({box} + 1);")
        self.emit(f"{payload}->header.descriptor = {self.descriptor(o.descriptor)};")
        for (_, n, _), value in zip(stored, self.fill_embedded(values)):
            self.emit(f"{payload}->qf_{member_ident(n)} = {value};")
        if o.runtime_offsets:
            dict_expr = f"quest_record_dict({self.descriptor(o.view_descriptor)}, {self.descriptor(o.descriptor)})"
        else:
            dict_expr = f"(const void *)&{self.ctx.offset_dict_instance_name(o.offsets.view, o.offsets.layout)}"
        self.emit(f"*{box} = (QRecordVal){{ .val = (void *){payload}, .dict = {dict_expr} }};")
        self.init_barrier(box, mark)
        return box if result.boxed else f"(*{box})"

    def record_slot(self, rec: str, rs: Shape, name: str, view_map: Optional[ir.Var] = None) -> tuple[str, Shape]:
        """The address of the slot of a field of a record of shape rs, through
        its offset table (and for a bounded type parameter's value, at its own
        view, the view map of its type argument at the bound rs), and the
        field's shape."""
        fields = rs.sorted_components()
        field = next(f for f in fields if f.name == name).shape
        if view_map is not None:
            k = next(i for i, f in enumerate(fields) if f.name == name)
            slot = call("quest_view_record_slot", [rec, self.name(view_map), c_int(k)])
            return f"(({self.slot_c_type(field)} *){slot})", field
        dict_t = self.ctx.offset_dict_struct_name(rs.structure)
        return f"(({self.slot_c_type(field)} *)((char *){rec}.val + ((const {dict_t} *){rec}.dict)->offset_{member_ident(name)}))", field

    def record_field(self, rec: str, rs: Shape, name: str, o: ir.RecordField) -> str:
        """A field of a record of shape rs, through its offset table: its slot
        form, or when stored (a field the payload may store at another type, as
        its stored types say) read as stored and converted to the field's type,
        by its descriptor."""
        ptr, field = self.record_slot(rec, rs, name, o.view_map)
        if not o.stored:
            return f"(*{ptr})"
        if o.view_map is not None:
            # Through the view map: read as stored, converted to the bound's
            # type for it
            k = next(i for i, f in enumerate(rs.sorted_components()) if f.name == name)
            return shape_qval_unwrap(f"quest_view_record_field({rec}, {self.name(o.view_map)}, {c_int(k)})", field)
        fields = rs.sorted_components()
        index = next(i for i, f in enumerate(fields) if f.name == name)
        c_fld = self.shape_c_type(field)
        dict_t = self.ctx.offset_dict_struct_name(rs.structure)
        val = self.temp(c_fld)
        stored = f"((const {dict_t} *){rec}.dict)->stored_types"
        converted = shape_qval_unwrap(
            f"quest_convert(quest_slot_read({ptr}), {stored}[{c_int(index)}], {self.descriptor(o.descriptor)})",
            field,
        )
        self.emit(f"if ({stored} != NULL && {stored}[{c_int(index)}] != NULL) {val} = {converted};")
        self.emit(f"else {val} = {shape_slot_load(f'*{ptr}', field)};")
        return val

    def make_option(self, o: ir.MakeOption, t: QType) -> str:
        """A new option: its tag, and its payload's components (a tuple's read
        as the represent pass decided, a payload that is not a tuple in its slot
        form)."""
        tag, payload, ordinal, offset = o.tag, o.payload, o.ordinal, o.offset
        os = self.held(t, "option")
        struct = shape_tag(os)
        tmp = self.temp(f"{struct} *")
        self.emit(f"{tmp} = ({struct} *)quest_alloc(sizeof({struct}), "
                  f"{self.layout_ref(objectlayout.option_layout(os, struct, tag))});")
        mark = self.begin_init(tmp)
        if ordinal is not None:
            # The ordinal counts in the type's cases as written; the tag numbers
            # the shape's, ordered by name
            checked = call("quest_check_option_ordinal_at",
                            [self.atom(ordinal), c_int_literal(len(os.cases)), self.site(offset)])
            tags = [self.tag_index(os, name) for name in o.cases]
            mapped = checked if tags == list(range(len(tags))) else f"{index_table(tags)}[{checked}]"
            self.emit(f"{tmp}->tag = {mapped};")
            # The payload is stored as the case of a constant ordinal stores it,
            # and otherwise as the first case does, whose components the union
            # overlays on the other cases' (docs/c-representation.md §5)
            n = ordinal.value if isinstance(ordinal, ir.Const) else -1
            tag = o.cases[n] if 0 <= n < len(o.cases) else os.cases[0].name
        else:
            self.emit(f"{tmp}->tag = {c_int_literal(self.tag_index(os, tag))};")
        if payload is not None and tag is not None:
            case = os.case(tag)
            pt = case.shape if case is not None else None
            p = self.atom(payload)
            if pt is not None and pt.kind == "tuple":
                ps = shape(self.atom_type(payload))
                for i, _ in enumerate(pt.components):
                    self.emit(f"{tmp}->u.qo_{tag}._{c_int(i)} = {self.tuple_component(p, ps, i, o.access[i])};")
            else:
                self.emit(f"{tmp}->u.qo_{tag}.val = {p};")
        self.init_barrier(tmp, mark)
        return tmp

    def option_field(self, src: str, stored_payload: Optional[Shape], index: int, wanted: Shape) -> str:
        """A component of an option's case, read from the case's struct, in the
        C type of `wanted`."""
        if stored_payload is None or stored_payload.kind != "tuple" or index >= len(stored_payload.components):
            return src
        stored_c = self.slot_c_type(stored_payload.components[index].shape)
        wanted_c = self.slot_c_type(wanted)
        if stored_c == "QVal" and wanted_c != "QVal":
            return shape_qval_to_slot(src, wanted)
        if stored_c.endswith("*") and wanted_c.endswith("*") and stored_c != wanted_c:
            return f"({wanted_c})({src})"
        return src

    def option_case_tuple(self, opt: str, os: Shape, tag: str, tuple_t: QType, offset: int, tag_access: str,
                          access: tuple[str, ...], ordinal: int = 0) -> str:
        """A new tuple of an option's case components (after `offset` components
        of tuple_t: the case's ordinal), read as access says."""
        ts = shape(tuple_t)
        struct = shape_tag(ts)
        self.c_type(tuple_t)
        tmp = self.temp(f"{struct} *")
        self.emit(f"{tmp} = ({struct} *)quest_alloc(sizeof({struct}), "
                  f"{self.layout_ref(objectlayout.tuple_layout(ts, struct, []))});")
        mark = self.begin_init(tmp)
        case = os.case(tag)
        pt = case.shape if case is not None else None
        if offset:
            self.emit(f"{tmp}->_0 = {c_int_literal(ordinal)};")
        if pt is not None and pt.kind == "tuple":
            for i, _ in enumerate(pt.components):
                if i + offset < len(ts.components):
                    src = self.option_field(self.option_component(opt, os, tag, i, access[i]), pt, i,
                                            ts.components[i + offset].shape)
                    self.emit(f"{tmp}->_{c_int(i + offset)} = {src};")
        elif pt is not None:
            self.emit(f"{tmp}->_{c_int(offset)} = {self.option_component(opt, os, tag, None, access[0])};")
        self.init_barrier(tmp, mark)
        return tmp

    def option_case_payload(self, opt: str, tuple_t: QType, tag_access: str, access: tuple[str, ...]) -> str:
        """The payload of an option's case, a tuple, which a case's binder
        shares (var components included): the option's own, which follows its
        tag (a tuple's struct), or through a proxy, the original's, viewed at
        the proxy's payload type (proxied where a component changes view)."""
        self.c_type(tuple_t)
        struct = shape_tag(shape(tuple_t))

        def own(o: str) -> str:
            return f"(({struct} *)((const char *)({o}) + sizeof(int64_t)))"

        if tag_access == ir.DIRECT:
            return own(opt)
        if ir.PROXY not in access:
            return own(f"quest_unproxy({opt})")
        return f"(quest_is_proxy({opt}) ? ({struct} *)quest_proxy_option_payload({opt}) : {own(opt)})"

    def payload(self, o: ir.Payload, t: QType) -> str:
        v, tag, offset = o.value, o.tag, o.offset
        ts = self.tag_shape(self.atom_type(v))
        site = self.site(offset)
        if o.view_map is not None:
            tag_c = self.tag(self.atom(v), ts, o.access, o.view_map)
            self.emit(f"if ({tag_c} != {c_int_literal(self.tag_index(ts, tag))}) quest_raise_variant_error_at({site});")
            result = self.view_payload(self.atom(v), ts, tag, o.view_map, t)
            if ts.kind == "option":
                self.emit(f"{result}->_0 = {c_int_literal(o.ordinal or 0)};")
            return result
        index = self.tag_index(ts, tag)
        if ts.kind == "variant":
            self.emit(f"if ({self.atom(v)}.tag != {c_int_literal(index)}) quest_raise_variant_error_at({site});")
            case = ts.case(tag)
            case_s = case.shape if case is not None and case.shape is not None else shape(t)
            # In its slot form (a record or variant, for a boxed variable)
            return shape_qval_to_slot(f"{self.atom(v)}.payload", case_s)
        tag_c = self.option_tag(self.atom(v), o.access)
        self.emit(f"if ({tag_c} != {c_int_literal(index)}) quest_raise_variant_error_at({site});")
        return self.option_case_tuple(self.atom(v), ts, tag, t, 1, o.access, o.components, o.ordinal or 0)

    def array_element(self, a: ir.Atom, elem: Shape) -> str:
        """An atom (in its slot form) as an array element of shape elem holds
        it: its QVal form."""
        return shape_slot_to_qval(self.atom(a), elem)

    def array_slot(self, arr: str, idx: str, elem: Shape, offset: Optional[int]) -> str:
        self.emit(f"quest_check_array_bounds_at({arr}, {idx}, {self.site(offset)});")
        c_elem = shape_location_representation(elem)
        if c_elem == "QVal":
            return f"(&({arr}->data[{idx}]))"
        if elem.kind == "int":
            return f"(&({arr}->data[{idx}].i))"
        if elem.kind == "real":
            return f"(&({arr}->data[{idx}].r))"
        # A Bool or Char in its word's low byte, a pointer in its word
        return f"(({c_elem} *)(&({arr}->data[{idx}])))"

    def make_array(self, elements: list[str], t: QType) -> str:
        n = len(elements)
        arr = self.temp(self.c_type(t))
        elem_layout = objectlayout.ARRAY_SYMBOLS[objectlayout.slot_kind(shape(t).element)]
        self.emit(f"{arr} = (QArray *)quest_alloc(sizeof(QArray) + (size_t)({c_int_literal(n)}) * sizeof(QVal), "
                  f"&{elem_layout});")
        mark = self.begin_init(arr)
        self.emit(f"{arr}->length = {c_int_literal(n)};")
        for i, c in enumerate(elements):
            self.emit(f"{arr}->data[{c_int_literal(i)}] = {c};")
        self.init_barrier(arr, mark)
        return arr

    def site(self, offset: Optional[int]) -> str:
        """The site of a raise at offset in the unit's file, as a C string
        ("file:line:col"), or NULL if it is not known (docs/exceptions.md
        §3.3)."""
        source_map = self.unit.source_map
        if offset is None or source_map is None:
            return "NULL"
        loc = source_map.locate(offset)
        return c_string(f"{loc.file_name}:{c_int(loc.line)}:{c_int(loc.column)}")

    def prim(self, op: str, args: tuple[ir.Atom, ...], offset: Optional[int] = None, access: str = ir.DIRECT,
             descriptor: Optional[ir.Descriptor] = None) -> str:
        cs = [self.atom(a) for a in args]
        if op == "not":
            return f"(!({cs[0]}))"
        if op == "extent":
            return f"(({cs[0]})->length)"
        left, right = cs
        if op == "/":
            return f"quest_int_div_at({left}, {right}, {self.site(offset)})"
        if op in ("%", "mod"):
            return f"quest_int_mod_at({left}, {right}, {self.site(offset)})"
        if op in _REAL_OPS:
            return f"{_REAL_OPS[op]}_at({left}, {right}, {self.site(offset)})"
        if op == "^^":
            return f"quest_real_pow_at({left}, {right}, {self.site(offset)})"
        if op == "<>":
            return f"quest_string_concat({left}, {right})"
        if op in ("is", "isnot"):
            t = args[0].type if isinstance(args[0], ir.Var) else args[0].shape.type
            if isinstance(args[0], ir.Var) and id(args[0]) in self.handler_vars:
                t = None
            if t is not None and self.c_type(t) == "void":
                return "true" if op == "is" else "false"
            if t is not None and self.c_type(t) == "QVal":
                negate = "" if op == "is" else "!"
                return f"({negate}quest_val_is({self.descriptor(descriptor)}, {left}, {right}))"
            if descriptor is not None and t is not None and self.c_type(t) == "QVariantVal":
                # By case and value (docs/extensions.md, Variants as Values)
                negate = "" if op == "is" else "!"
                return f"({negate}quest_variant_is({self.descriptor(descriptor)}, {left}, {right}))"
            if descriptor is not None and t is not None:
                # An option type whose options is compares by case or component
                negate = "" if op == "is" else "!"
                return (f"({negate}quest_option_is({self.descriptor(descriptor)}, (const void *)({left}), "
                        f"(const void *)({right})))")
            t2 = self.atom_type(args[1]) if t is not None else None
            if t is not None and self.c_type(t) == "QRecordVal":
                # A record is its payload: a view changes only its offset table
                # (quest_record_view)
                left, right = f"({left}).val", f"({right}).val"
            elif access == ir.ORIGINAL:
                # A proxy is the object it views
                left, right = f"quest_unproxy({left})", f"quest_unproxy({right})"
            elif t2 is not None and self.c_type(t) != self.c_type(t2) and self.c_type(t).endswith("*"):
                # Pointers to aggregates of different (subtype-related) types:
                # compared as addresses
                left, right = f"(const void *)({left})", f"(const void *)({right})"
            return f"(({left}) {'==' if op == 'is' else '!='} ({right}))"
        if op in _INT_OPS:
            return f"(({left}) {_INT_OPS[op]} ({right}))"
        if op in _REAL_RELATIONS:
            return f"(({left}) {_REAL_RELATIONS[op]} ({right}))"
        if op == "/\\":
            return f"(({left}) && ({right}))"
        if op == "\\/":
            return f"(({left}) || ({right}))"
        raise NotImplementedError(f"primitive '{op}'")

    def args(self, params: tuple[QParam, ...], args: tuple[ir.Atom, ...]) -> list[str]:
        out = []
        for i, a in enumerate(args):
            out.append(self.atom(a))
        return out

    def call(self, o: ir.Call) -> str:
        descs = [self.descriptor(d) for d in o.descriptors]
        if o.callee is None:
            module = o.module
            if isinstance(module, ir.Module):
                member = module.members[o.member]
                return self.call_closure(member, descs, o.args)
            clean = mangle_module_name(module.canonical_path)
            return call(mangle_module_ident(clean, o.member), descs + self.args((), o.args))
        return self.call_closure(o.callee, descs, o.args)

    @staticmethod
    def is_function(t: QType) -> bool:
        s = shape(t)
        while s.kind == "all":
            s = s.body
        return s.kind == "fun"

    @staticmethod
    def external_call(o, descs: list[str], args: list[str]) -> str:
        """A call of an external C function."""
        return call(o.symbol, descs + args)

    def external_closure(self, o: ir.External, t: QType) -> str:
        """An external C function as a value: a static closure over a thunk
        calling it."""
        key = ("external", o.symbol, type_identity_key(t))
        if key in self.thunks:
            return f"(&{self.thunks[key]}_closure)"
        name = self.fresh_name("qx_" + mangle_ident(o.symbol).removeprefix("qv_"))
        self.thunks[key] = name
        quants, params, result_t = fun_shape_signature(t)
        with self.auxiliary():
            decls, descs, names = self.thunk_params(len(quants), params)
            called = self.external_call(o, [], names)
            # An Ok result is Q_OK_VAL's word, which the external doesn't
            # return
            ret = "QVal" if self.is_ok(result_t) else self.c_type(result_t)
            self.emit(f"{called}; return Q_OK_VAL;" if self.is_ok(result_t) else f"return {called};")
            self.thunk(name, ret, decls, ["(void)_raw_env;"] + [f"(void){d};" for d in descs])
        self.thunk_decls.append(f"static Q_UNUSED QClosure {name}_closure = {{ (void *){self.entry_of(name)} }};")
        return f"(&{name}_closure)"

    def call_closure(self, callee: ir.Var, descs: list[str], args: tuple[ir.Atom, ...]) -> str:
        c_args = descs + self.args((), args)
        external = self.externals.get(id(callee))
        if external is not None:
            return self.external_call(external, [], self.args((), args))
        known = self.closures.get(id(callee))
        if known is not None and not known.type_args:
            env = "NULL" if not known.captures else f"(void *){self.name(callee)}"
            return call(self.code_name(known.code), [env] + c_args)
        fn_ptr = closure_fn_ptr_type(callee.type, self.ctx)
        clos = self.atom(callee)
        _, params, result_t = fun_shape_signature(callee.type)
        return self.closure_call(f"(({fn_ptr})({clos}->fn))", [f"(void *){clos}"] + descs, self.args((), args),
                                 params, result_t)

    def closure_call(self, fn: str, lead: list[str], args: list[str], params, result_t: QType) -> str:
        """A call of a closure's code fn, by the closure convention (closure_c_type):
        its lead arguments (the closure, descriptors) as they are, and args, of
        params, each Real as its bits in a QVal word, and a Real result read
        back."""
        passed = []
        for a, p in zip(args, params):
            by_value = not (p.is_var or p.is_out) and not self.is_ok(p.type_val)
            passed.append(closure_arg(a, self.c_type(p.type_val)) if by_value else a)
        passed.extend(args[len(passed):])
        called = call(fn, lead + passed)
        return called if self.is_ok(result_t) else closure_result(called, self.c_type(result_t))

    def module_member(self, module: ir.ModuleRef, member: Optional[str]) -> str:
        if isinstance(module, ir.Module):
            if member is None:
                return module_record_ident(mangle_module_name(module.name))
            return self.atom(module.members[member])
        clean = mangle_module_name(module.canonical_path)
        record = module_record_ident(clean)
        if member is None:
            return record
        rec_t = module.record_type
        if rec_t is None:
            raise NotImplementedError(f"module {module.name}: its interface is unknown")
        field = next(f for f in rec_t.fields if f.name == member)
        field_s = shape(field.type_val)
        c_fld = self.slot_c_type(field_s)
        dict_t = self.ctx.offset_dict_struct_name(rec_t)
        # In its slot form (a record or variant, for a boxed variable)
        return f"(*(({c_fld} *)((char *){record}.val + ((const {dict_t} *){record}.dict)->offset_{member_ident(member)})))"

    def make_closure(self, o: ir.MakeClosure, result: Optional[ir.Var]) -> str:
        code = self.code_name(o.code)
        if not o.captures and not o.type_args:
            return f"(&{code}_closure)"
        # One object: the code pointer, the descriptors, then the captures
        env = self.temp(f"struct QClosure_{code} *")
        self.emit(f"{env} = (struct QClosure_{code} *)quest_alloc(sizeof(struct QClosure_{code}), "
                  f"{self.layout_ref(self.closure_layout_of(code, o))});")
        mark = self.begin_init(env)
        self.emit(f"{env}->fn = (void *){self.closure_code(o.code)};")
        for i, d in enumerate(o.descriptors):
            self.emit(f"{env}->d{c_int(i)} = {self.descriptor(d)};")
        for i, a in enumerate(o.captures):
            # A variable of a let rec being made, which holds its value once
            # that let rec's body has run: the innermost that binds it
            owner = next((g for g in reversed(self.deferred) if isinstance(a, ir.Var) and id(a) in g[0]), None)
            if owner is not None:
                owner[1].append((env, i, a))
                continue
            self.emit(f"{env}->c{c_int(i)} = {self.atom(a)};")
        self.init_barrier(env, mark)
        return f"((QClosure *){env})"

    # The let recs being printed, innermost last, each with its variables and
    # the captures of them to store after its body: a let rec's body may hold
    # another, whose closures may capture the outer one's variables too
    deferred: list[tuple[set[int], list]]

    # Statements

    def body(self, body: ir.Body) -> None:
        for s in body.statements:
            self.statement(s)

    def block(self, body: ir.Body) -> None:
        self.indent += 1
        self.body(body)
        self.indent -= 1

    def assign(self, var: ir.Var, value: str) -> None:
        """Assigns a variable (a boxed one, its box: a var or out parameter's
        location, or a boxed mutable variable's own)."""
        if self.is_ok(var.type):
            if value != "Q_OK_VAL":
                self.emit(f"(void)({value});")
            return
        pointer = var.mutable and self.is_pointer_param(var)
        target = f"(*{self.name(var)})" if pointer else self.name(var)
        # A store's barrier follows it, here and in statement(): the value
        # stored may be a call (an allocation, a string literal's among them)
        # that collects, after which a barrier before it has been forgotten
        self.emit(f"{target} = {value};")
        if pointer and self.holds_pointer(var.type):
            self.emit(f"quest_barrier_slot({self.name(var)});")

    def leave_to(self, depth: int) -> None:
        """Pops the try handlers entered since depth, for a jump out of them."""
        if len(self.fs.handlers) > depth:
            self.emit(f"quest_current_exception_handler = {self.fs.handlers[depth]}.prev;")

    def calls_ok_code(self, value) -> bool:
        """Whether value calls code a closure points to (a lifted function,
        directly or through its closure) that returns an Ok, so returns
        Q_OK_VAL's word: not an imported module's wrapper or an external,
        which return nothing."""
        if not isinstance(value, ir.Call):
            return False
        callee = value.callee
        if callee is None:
            if not isinstance(value.module, ir.Module):
                return False
            callee = value.module.members[value.member]
        if id(callee) in self.externals:
            return False
        s = shape(callee.type)
        while s.kind == "all":
            s = s.body
        return (s.result if s.kind == "fun" else s).kind == "ok"

    def call_ok(self, called: str) -> None:
        """A call of code returning an Ok, its word kept where the function
        returns it (_FunctionState.keeps_ok_word)."""
        self.emit(f"{_OK_WORD} = {called};" if self.fs.keeps_ok_word else f"{called};")

    def statement(self, s) -> None:
        match s:
            case ir.Let(var=var, value=value):
                if isinstance(value, ir.MakeClosure):
                    self.closures[id(var)] = value
                if self.is_ok(var.type) and self.calls_ok_code(value):
                    self.call_ok(self.operation(value, var))
                else:
                    self.assign(var, self.operation(value, var))
            case ir.Do(value=value):
                c = self.operation(value, None)
                if self.calls_ok_code(value):
                    self.call_ok(c)
                else:
                    self.emit(f"{c};")
            case ir.VarDecl(var=var, init=init):
                if init is not None:
                    self.assign(var, self.atom(init))
                # Without a value, a pointer or QVal is null until assigned
                # (IsSet), each time the declaration runs
                elif self.var_c_type(var) == "QVal":
                    self.emit(f"{self.name(var)}.i = 0;")
                elif self.var_c_type(var).endswith("*"):
                    self.emit(f"{self.name(var)} = NULL;")
            case ir.Assign(var=var, value=value):
                self.assign(var, self.atom(value))
            case ir.StoreAt(value=value, address=address):
                self.emit(f"*{self.atom(address)} = {self.atom(value)};")
                if self.holds_pointer(self.atom_type(value)):
                    self.emit(f"quest_barrier_slot({self.atom(address)});")
            case ir.StoreField(value=value, base=base, name=name):
                ptr, field = self.record_slot(self.atom(base), self.held(self.atom_type(base), "record"), name,
                                              s.view_map)
                self.emit(f"*{ptr} = {self.atom(value)};")
                if self.holds_pointer(self.atom_type(value)):
                    self.emit(f"quest_barrier_slot({ptr});")
            case ir.StoreComponent(value=value, base=base, index=index) if s.view_map is not None:
                component = resolved_shape(shape(self.atom_type(base))).components[index].shape
                slot = f"quest_view_tuple_slot({self.atom(base)}, {self.name(s.view_map)}, {c_int(index)})"
                self.emit(f"*(({self.slot_c_type(component)} *){slot}) = {self.atom(value)};")
                if self.holds_pointer(self.atom_type(value)):
                    self.emit(f"quest_barrier_slot({slot});")
            case ir.StoreComponent(value=value, base=base, index=index, access=access):
                ts = resolved_shape(shape(self.atom_type(base)))
                component = ts.components[index].shape
                b, v = self.atom(base), self.atom(value)
                barrier = self.holds_pointer(self.atom_type(value))
                if access == ir.ORIGINAL:
                    # Stored into the original as it is
                    self.emit(f"(({self.c_type(ts.type)})quest_unproxy({b}))->_{c_int(index)} = {v};")
                    if barrier:
                        self.emit(f"quest_barrier(quest_unproxy({b}));")
                elif access == ir.PROXY:
                    # A var component of a proxy is the original's, which
                    # quest_proxy_store barriers itself
                    self.emit(f"if (quest_is_proxy({b})) quest_proxy_store({b}, {c_int(index)}, "
                              f"{shape_slot_to_qval(v, component)});")
                    if barrier:
                        self.emit(f"else {{ {b}->_{c_int(index)} = {v}; quest_barrier({b}); }}")
                    else:
                        self.emit(f"else {b}->_{c_int(index)} = {v};")
                else:
                    self.emit(f"{b}->_{c_int(index)} = {v};")
                    if barrier:
                        self.emit(f"quest_barrier({b});")
            case ir.StoreElement(value=value, base=base, index=index, offset=offset):
                arr, idx = self.atom(base), self.atom(index)
                elem = self.element_shape(base)
                self.emit(f"quest_check_array_bounds_at({arr}, {idx}, {self.site(offset)});")
                self.emit(f"{arr}->data[{idx}] = {self.array_element(value, elem)};")
                if self.holds_pointer(elem.type):
                    self.emit(f"quest_barrier_slot(&{arr}->data[{idx}]);")
            case ir.Switch(value=value, cases=cases, else_body=else_body, access=access):
                self.switch(value, cases, else_body, access, s.view_map)
            case ir.Inspect(value=value, cases=cases, else_body=else_body, auto_type=auto_t, offset=offset):
                self.inspect(value, cases, else_body, auto_t, offset, s.witness)
            case ir.LetRec(vars=vars_, body=body):
                group: tuple[set[int], list] = ({id(v) for v in vars_}, [])
                self.deferred.append(group)
                self.body(body)
                self.deferred.pop()
                for env, i, var in group[1]:
                    # The environment was made before the body ran
                    self.emit(f"{env}->c{c_int(i)} = {self.atom(var)};")
                    if self.holds_pointer(var.type):
                        self.emit(f"quest_barrier({env});")
            case ir.If(cond=cond, then_body=then_body, else_body=else_body):
                self.emit(f"if ({self.atom(cond)}) {{")
                self.block(then_body)
                if else_body.statements:
                    self.emit("} else {")
                    self.block(else_body)
                self.emit("}")
            case ir.Loop(label=label, body=body):
                self.fs.label_depth[label] = len(self.fs.handlers)
                self.emit("for (;;) {")
                self.block(body)
                if f"{label}_continue" in self.fs.used_labels:
                    self.emit(f"    {label}_continue:;")
                self.emit("}")
                if f"{label}_break" in self.fs.used_labels:
                    self.emit(f"{label}_break:;")
            case ir.Break(label=label) | ir.Continue(label=label):
                which = "break" if isinstance(s, ir.Break) else "continue"
                self.leave_to(self.fs.label_depth[label])
                self.fs.used_labels.add(f"{label}_{which}")
                self.emit(f"goto {label}_{which};")
            case ir.Join(label=label, params=params, continuation=continuation, body=body):
                # Labels are unique within a function (a clone keeps its
                # original's)
                self.fs.join_params[label] = params
                self.fs.label_depth[label] = len(self.fs.handlers)
                self.emit("{")
                self.block(body)
                self.emit("}")
                end = f"{label}_end"
                if not body.terminated:
                    self.fs.used_labels.add(end)
                    self.emit(f"goto {end};")
                self.emit(f"{label}:;")
                self.emit("{")
                self.block(continuation)
                self.emit("}")
                if end in self.fs.used_labels:
                    self.emit(f"{end}:;")
            case ir.Jump(label=label, args=args):
                join_params = self.fs.join_params[label]
                for p, a in zip(join_params, args):
                    self.assign(p, self.atom(a))
                self.leave_to(self.fs.label_depth[label])
                self.emit(f"goto {label};")
            case ir.Try(body=body, exception=exception, handler=handler, catching=catching, catches=catches):
                h = self.fresh_name("_qh")
                self.emit("{")
                self.indent += 1
                self.emit(f"QExceptionHandler {h};")
                self.emit(f"{h}.prev = quest_current_exception_handler;")
                self.emit(f"{h}.resume = NULL;")
                self.emit_catches(h, catching, catches)
                self.emit(f"quest_current_exception_handler = &{h};")
                self.emit(f"if (Q_SETJMP({h}.env_jmp) == 0) {{")
                self.fs.handlers.append(h)
                self.block(body)
                self.fs.handlers.pop()
                if not body.terminated:
                    self.emit(f"    quest_current_exception_handler = {h}.prev;")
                self.emit("} else {")
                self.emit(f"    quest_current_exception_handler = {h}.prev;")
                self.emit(f"    {self.name(exception)} = quest_current_exception;")
                self.block(handler)
                self.emit("}")
                self.indent -= 1
                self.emit("}")
            case ir.Return(value=value):
                self.leave_to(0)
                if self.fs.returns_ok:
                    self.emit(f"return {_OK_WORD if self.fs.keeps_ok_word else 'Q_OK_VAL'};")
                else:
                    self.emit(f"return {self.atom(value)};")
            case ir.Raise(exception=e, payload=p, offset=offset):
                payload = "Q_OK_VAL" if p is None else shape_slot_to_qval(self.atom(p), shape(self.atom_type(p)))
                if s.descriptor is not None:
                    args = [self.atom(e), payload, self.descriptor(s.descriptor), c_string(s.payload_text), self.site(offset)]
                    self.emit(f"{call('quest_raise_typed_at', args)};")
                else:
                    self.emit(f"quest_raise_at({self.atom(e)}, {payload}, {self.site(offset)});")
            case ir.Reraise(exception=e):
                self.emit(f"quest_reraise({self.name(e)});")
            case ir.Unreachable():
                self.emit("abort();")
            case ir.Echo(value=value, type=t, prefix=prefix, descriptor=d):
                self.echo(prefix, self.atom(value), t, d, "" if prefix else f" : {qtype_to_name_str(t)}")
            case ir.EchoText(text=text):
                self.emit(f"{call('puts', [c_string(text)])};")
            case _:
                raise NotImplementedError(f"C printing of {type(s).__name__}")

    def switch(self, value: ir.Atom, cases, else_body: Optional[ir.Body], access: str,
               view_map: Optional[ir.Var]) -> None:
        """Prints a case on a variant or option as a C switch on its tag.

        Cases are numbered in the order of their names, so for

            Let Shape = Option circle with r: Int end square with side: Int end
                point end

        circle is 0, point 1, and square 2, and a case with two branches and
        an else prints as

            switch ((quest_is_proxy(l_s) ? quest_proxy_tag(l_s) : (l_s)->tag)) {
                case 0LL:
                {
                    l_c = ((QTuple_Int *)((const char *)(quest_unproxy(l_s))
                                          + sizeof(int64_t)));
                    ...
                    break;
                }
                case 2LL: ...
                default: { l_r = 0LL; ... break; }
            }

        An option may be a proxy, so its tag is read as access says (here,
        through the proxy if it is one). A branch naming several tags gets one
        case label for each. Its binder is bound to the payload: a variant's
        is read from the variant's payload word (l_v.payload.i, for an Int);
        an option's is its case's components, a tuple, which the binder shares
        with the option: the components follow the option's tag in memory,
        laid out as that tuple's struct, so the binder points at them and sees
        any update of a var component.

        A value of a type parameter bounded by the variant or option type
        (A <: Shape) is held at its own type's view, which may number the cases
        differently: its tag is translated, and its payload read, through the
        type argument's view map (quest_view_option_tag). Without an else
        branch the cases cover every tag, as the type checker requires, and the
        default case only raises a variant error (quest_raise_variant_error),
        should the tag be none of them."""
        v = self.atom(value)
        t = self.tag_shape(self.atom_type(value))
        is_variant = t.kind == "variant"
        self.emit(f"switch ({self.tag(v, t, access, view_map)}) {{")
        self.indent += 1
        for c in cases:
            for tag in c.tags:
                self.emit(f"case {c_int_literal(self.tag_index(t, tag))}:")
            self.emit("{")
            self.indent += 1
            if c.binder is not None and not self.is_ok(c.binder.type):
                if view_map is not None and not is_variant and shape(c.binder.type).kind == "tuple":
                    # A bounded type parameter's value: its payload, viewed
                    # at the bound's payload type
                    self.c_type(c.binder.type)
                    struct = shape_tag(shape(c.binder.type))
                    self.assign(c.binder, f"(({struct} *)quest_view_option_payload({v}, {self.name(view_map)}))")
                elif view_map is not None:
                    # A bounded type parameter's value: its payload read through
                    # the view map, converted
                    self.assign(c.binder, self.view_payload(v, t, c.tags[0], view_map, c.binder.type))
                elif is_variant:
                    # In its slot form (a record or variant, for a boxed
                    # variable)
                    self.assign(c.binder, shape_qval_to_slot(f"{v}.payload", shape(c.binder.type)))
                elif shape(c.binder.type).kind == "tuple":
                    self.assign(c.binder, self.option_case_payload(v, c.binder.type, access, c.components))
                else:
                    # In its slot form (a record or variant, for a boxed
                    # variable)
                    self.assign(c.binder, self.option_component(v, t, c.tags[0], None, c.components[0]))
            self.body(c.body)
            self.emit("break;")
            self.indent -= 1
            self.emit("}")
        self.emit("default: {")
        if else_body is not None:
            self.block(else_body)
        else:
            self.emit("    quest_raise_variant_error();")
        self.emit("    break;")
        self.emit("}")
        self.indent -= 1
        self.emit("}")

    # Auto values (docs/c-representation.md §8.1): a type component's
    # descriptor and the payload, stored in the witness-independent layout
    # (docs/c-representation.md §8), as the represent pass converted it

    def make_auto(self, witness: ir.Descriptor, auto_t: QAutoType, payload: ir.Atom) -> str:
        stored_t = auto_payload_type(auto_t)
        return f"quest_auto_new({self.descriptor(witness)}, {shape_slot_to_qval(self.atom(payload), shape(stored_t))})"

    def auto_arm_converted(self, arm_plan: ir.InspectArm, stored: str, stored_t, arm_t) -> str:
        """The components S[T] of an auto value, converted by descriptor from
        the stored ones as the case's arm says (the type component's own value
        to the case's type, or to the bound it is viewed at; a component
        mentioning it from its stored type at the value's type component; the
        others copied), by the descriptors the describe pass gave the arm."""
        arm_struct = tuple_struct_name(arm_t)
        arm = self.temp(f"{arm_struct} *")
        self.emit(f"{arm} = ({arm_struct} *)quest_alloc(sizeof({arm_struct}), "
                  f"{self.layout_ref(objectlayout.tuple_layout(shape(arm_t), arm_struct, []))});")
        mark = self.begin_init(arm)
        for i, (pair, stored_f, arm_f) in enumerate(zip(arm_plan.descriptors, stored_t.value_fields,
                                                        arm_t.value_fields)):
            src = f"{stored}->_{c_int(i)}"
            if pair is None:
                self.emit(f"{arm}->_{c_int(i)} = {src};")
                continue
            from_desc, to_desc = (self.descriptor(d) for d in pair)
            viewed = f"quest_convert({shape_slot_to_qval(src, shape(stored_f.type_val))}, {from_desc}, {to_desc})"
            self.emit(f"{arm}->_{c_int(i)} = {shape_qval_to_slot(viewed, shape(arm_f.type_val))};")
        self.init_barrier(arm, mark)
        return arm

    def inspect(self, value: ir.Atom, cases, else_body: Optional[ir.Body], auto_t: QAutoType,
                offset: Optional[int], witness: Optional[ir.DescriptorParam]) -> None:
        """Prints an inspect on an auto value as a chain of if statements, one
        per case, testing the value's type at run time.

        An auto value (QAuto) holds its type component's descriptor, type_desc,
        and its other components, stored in a layout that does not depend on
        that type (docs/c-representation.md §8.1): the layout of the
        components with A an abstract type, so that a component of type A is a
        QVal word when A is unbounded. For Pack = Auto A::TYPE with a: A end,

            inspect p when Int with x then x.a when String with y then 1
                else 0 end

        prints as

            _t1 = l_p;
            _t2 = (QTuple_QVal *)_t1->payload.p;
            if (quest_is_subtype(_t1->type_desc, &quest_type_Int)) {
                _t3 = (QTuple_Int *)quest_alloc(sizeof(QTuple_Int));
                _t3->_0 = (quest_convert(_t2->_0, _t1->type_desc,
                                         &quest_type_Int).i);
                l_x = _t3;
                ...
            } else if (quest_is_subtype(_t1->type_desc, &quest_type_String)) {
                ...
            } else {
                l_r = 0LL;
                ...
            }

        A case matches if the type component is a subtype of its type, or for
        an exact case, equal to it (a subtype both ways; see InspectCase). A
        case's binders get a new tuple of the components at the case's type,
        each converted from its stored form as the represent pass decided
        (case.arm, auto_arm_converted). An exact case first checks whether the
        stored layout is already the case's (quest_layout_equivalent): if so,
        the stored components serve, shared or converted by one plan, and if
        not, they are converted one by one as for any case. Without an else
        branch, a value no case matches raises a dynamic error.

        Inside the cases, the auto type's type parameter is the value's type
        component: witness names the descriptor variable that stands for it,
        which here is _t1->type_desc."""
        stored_t =auto_payload_type(auto_t)
        stored_struct = tuple_struct_name(stored_t)
        tgt = self.temp("const QAuto *")
        self.emit(f"{tgt} = {self.atom(value)};")
        if witness is not None:
            # The value's type component, the descriptor variable the arms'
            # descriptors use
            self.names[id(witness.var)] = f"{tgt}->type_desc"
        stored = self.temp(f"{stored_struct} *")
        self.emit(f"{stored} = ({stored_struct} *){tgt}->payload.p;")
        for i, case in enumerate(cases):
            match_desc = self.descriptor(case.descriptor)
            cond = f"quest_is_subtype({tgt}->type_desc, {match_desc})"
            if case.exact:
                cond = f"{cond} && quest_is_subtype({match_desc}, {tgt}->type_desc)"
            self.emit(f"{'if' if i == 0 else '} else if'} ({cond}) {{")
            self.indent += 1
            if case.binders:
                arm_plan = case.arm
                arm_t = auto_payload_type(auto_t, case.match_type)
                if arm_plan.exact:
                    arm_struct = tuple_struct_name(arm_t)
                    arm = self.temp(f"{arm_struct} *")
                    self.emit(f"if (quest_layout_equivalent({tgt}->type_desc, {match_desc})) {{")
                    if arm_plan.shared:
                        # The binders share the stored components (and so see
                        # updates of var components)
                        self.emit(f"    {arm} = ({arm_struct} *){stored};")
                    else:
                        self.indent += 1
                        p = arm_plan.plan
                        self.emit(f"{arm} = {stored if p is None else self.convert(stored, p)};")
                        self.indent -= 1
                    self.emit("} else {")
                    self.indent += 1
                    if arm_plan.layout_error:
                        self.emit(f"quest_layout_conversion_error({tgt}->type_desc, {match_desc});")
                    converted = self.auto_arm_converted(arm_plan, stored, stored_t, arm_t)
                    self.emit(f"{arm} = {converted};")
                    self.indent -= 1
                    self.emit("}")
                else:
                    arm = self.auto_arm_converted(arm_plan, stored, stored_t, arm_t)
                for b in case.binders:
                    self.assign(b, arm)
            self.body(case.body)
            self.indent -= 1
        if cases:
            self.emit("} else {")
            self.indent += 1
        if else_body is not None:
            self.body(else_body)
        else:
            self.emit(f"quest_raise_dynamic_error_at({self.site(offset)});")
        if cases:
            self.indent -= 1
            self.emit("}")

    def atom_type(self, a: ir.Atom) -> QType:
        return a.type if isinstance(a, ir.Var) else a.shape.type

    def echo(self, prefix: str, value: str, t: QType, descriptor: Optional[ir.Descriptor], suffix: str) -> None:
        """Prints a top-level phrase's value as the interpreter does: by its
        type's kind, or by the descriptor the describe pass gave it (an
        echo-only one for a closed type with type components, which writes them
        with their alias names). The value is in its slot form (a record or
        variant boxed), its QVal word."""
        wrapped = shape_slot_to_qval(value, shape(t))
        if kind := echo_value_kind(t):
            self.emit(f"{call('quest_print_value', [c_string(prefix), wrapped, c_string(kind), c_string(suffix)])};")
        else:
            args = [c_string(prefix), wrapped, self.descriptor(descriptor), c_string(suffix)]
            self.emit(f"{call('quest_print_typed', args)};")

    # Functions

    def declare_locals(self, body: ir.Body, exclude: set[int]) -> list[tuple[str, str]]:
        """The C declarations of the variables a function (or a top level)
        binds, but for exclude's."""
        decls = []
        seen = set(exclude)
        for s in walk_statements(body, into_functions=False):
            if isinstance(s, ir.Try):
                self.handler_vars.add(id(s.exception))
            for v in statement_binders(s):
                # A let rec's variable is bound by the let rec and by the let in
                # it that computes its value
                if id(v) in seen or (self.is_ok(v.type) and not v.mutable):
                    continue
                seen.add(id(v))
                c_t = self.var_c_type(v)
                if id(v) in self.fs.volatile:
                    c_t += " volatile"
                decls.append((c_t, self.name(v)))
        return decls

    def volatile_vars(self, body: ir.Body) -> set[int]:
        """The variables a try body assigns, which C must declare volatile for
        the handler to read them after longjmp; and those it stores through,
        since clang may keep the fields of an object allocated in the
        function, whose address does not escape, in registers that longjmp
        restores. In a function with a try, every variable whose address it
        takes (@x) too: a callee given the address may assign the variable,
        and clang, once it has inlined the callee, may keep the variable in a
        register across the try's setjmp all the same. The address may be
        taken before the try and passed into it, so the variables are those of
        the whole function."""
        found: set[int] = set()
        statements = list(walk_statements(body, into_functions=False))
        if any(isinstance(s, ir.Try) for s in statements):
            for s in statements:
                if isinstance(s, (ir.Let, ir.Do)) and isinstance(s.value, ir.AddrVar):
                    found.add(id(s.value.var))
        for s in statements:
            if isinstance(s, ir.Try):
                for t in walk_statements(s.body, into_functions=False):
                    if isinstance(t, ir.Assign):
                        found.add(id(t.var))
                    elif isinstance(t, (ir.StoreField, ir.StoreComponent, ir.StoreElement)) \
                            and isinstance(t.base, ir.Var):
                        found.add(id(t.base))
                    elif isinstance(t, ir.StoreAt) and isinstance(t.address, ir.Var):
                        found.add(id(t.address))
        return found

    def takes_reals(self, f: ir.Function) -> bool:
        """Whether f takes or returns a Real natively, so that its closures
        point to its entry (entry_function)."""
        return ((not self.is_ok(f.result_type) and self.c_type(f.result_type) == "QReal")
                or any(mode == "value" and not self.is_ok(v.type) and self.c_type(v.type) == "QReal"
                       for v, mode in f.params))

    def closure_code(self, f: ir.Function) -> str:
        """The symbol a closure of f points to: its code's, or its entry's."""
        return self.code_name(f) + ("_entry" if self.takes_reals(f) else "")

    def entry_signature_and_call(self, f: ir.Function) -> tuple[str, str, str]:
        """The entry a closure of f points to when f takes or returns a Real:
        its signature, of the closure convention (closure_c_type), which passes a
        Real as its bits in a QVal word; its call of f; and f's result's C
        type."""
        count = _type_parameter_count(f.var.type)
        params, args = ["void *_raw_env"], ["_raw_env"]
        for i in range(count):
            params.append(f"const QTypeDescriptor *qe_d{c_int(i)}")
            args.append(f"qe_d{c_int(i)}")
        for i, (v, mode) in enumerate(f.params):
            a = f"qe_a{c_int(i)}"
            if mode != "value":
                params.append(f"{self.location_c_type(v.type)} *{a}")
                args.append(a)
            else:
                c = "QVal" if self.is_ok(v.type) else code_c_type(self.c_type(v.type))
                params.append(f"{closure_c_type(c)} {a}")
                args.append(f"{a}.r" if c == "QReal" else a)
        ret = "QVal" if self.is_ok(f.result_type) else code_c_type(self.c_type(f.result_type))
        return (f"static Q_UNUSED {closure_c_type(ret)} {call(self.code_name(f) + '_entry', params)}",
                call(self.code_name(f), args), ret)

    def entry_function(self, f: ir.Function) -> list[str]:
        signature, called, ret = self.entry_signature_and_call(f)
        body = f"    return (QVal){{ .r = {called} }};" if ret == "QReal" else f"    return {called};"
        return [signature + " {", body, "}", ""]

    def function_signature(self, f: ir.Function) -> str:
        count = _type_parameter_count(f.var.type)
        own = f.descriptor_params[len(f.descriptor_params) - count:] if count else ()
        params = ["void *_raw_env"]
        for p in own:
            params.append(f"const QTypeDescriptor *{self.name(p.var)}")
        for v, mode in f.params:
            if mode != "value":
                params.append(f"{self.location_c_type(v.type)} *{self.name(v)}")
            elif self.is_ok(v.type):
                params.append(f"QVal {self.name(v)}")
            elif _arrives_as_word(self.c_type(v.type)):
                params.append(f"{code_c_type(self.c_type(v.type))} {self.name(v)}_word")
            else:
                params.append(f"{self.c_type(v.type)} {self.name(v)}")
        ret = "QVal" if self.is_ok(f.result_type) else code_c_type(self.c_type(f.result_type))
        return f"static Q_UNUSED {ret} {call(self.code_name(f), params)}"

    def function(self, f: ir.Function) -> list[str]:
        self.fs = _FunctionState(f)
        self.fs.volatile = self.volatile_vars(f.body)
        self.fs.returns_ok = self.is_ok(f.result_type)
        self.fs.keeps_ok_word = self.fs.returns_ok and not any(
            isinstance(s, ir.Try) for s in walk_statements(f.body, into_functions=False))
        n_captured = len(f.type_params) - _type_parameter_count(f.var.type)
        signature = self.function_signature(f)
        prologue: list[str] = []
        for p in f.descriptor_params[n_captured:]:
            prologue.append(f"(void){self.name(p.var)};")
        if f.env is not None:
            env_struct = f"struct QClosure_{self.code_name(f)}"
            prologue.append(f"{env_struct} *{self.name(f.env)} = ({env_struct} *)_raw_env;")
            # The descriptors of the type parameters its closure supplies
            for i, p in enumerate(f.descriptor_params[:n_captured]):
                d = self.name(p.var)
                prologue.append(f"const QTypeDescriptor *{d} = {self.name(f.env)}->d{c_int(i)};")
                prologue.append(f"(void){d};")
        else:
            prologue.append("(void)_raw_env;")
        for v, mode in f.params:
            # A Bool or a Char arrives as a word (code_c_type), narrowed to a
            # local of its own C type
            if mode == "value" and not self.is_ok(v.type) and _arrives_as_word(c := self.c_type(v.type)):
                # A mutable one is held as its location's word
                held = self.var_c_type(v)
                prologue.append(f"{held} {self.name(v)} = ({held}){self.name(v)}_word;")
        if self.fs.keeps_ok_word:
            prologue.append(f"QVal {_OK_WORD} = Q_OK_VAL;")
        for m in f.view_maps:
            # The view maps of type parameters whose values the body reads
            # through their bounds
            prologue.append(f"const QViewMap *{self.name(m.var)} = quest_view_map({self.name(m.descriptor)}, "
                            f"{self.descriptor(m.bound)});")
        exclude = {id(v) for v, _ in f.params}
        decls = self.declare_locals(f.body, exclude)
        self.lines = []
        self.indent = 1
        self.body(f.body)
        body_lines = self.lines
        out = [signature + " {"]
        out.extend(f"    {line}" for line in prologue)
        out.extend(f"    {c_t} {name};" for c_t, name in decls + self.fs.locals)
        out.extend(body_lines)
        out.append("}")
        out.append("")
        return out

    def closure_struct(self, f: ir.Function, closure: ir.MakeClosure) -> list[str]:
        lines = [f"struct QClosure_{self.code_name(f)} {{", "    void *fn;"]
        for i, _ in enumerate(closure.type_args):
            lines.append(f"    const QTypeDescriptor *d{c_int(i)};")
        for i, a in enumerate(closure.captures):
            t = a.type if isinstance(a, ir.Var) else a.shape.type
            # An Ok has no C type of its own (void): its field holds Q_OK_VAL,
            # as a slot does
            lines.append(f"    {'QVal' if self.is_ok(t) else self.c_type(t)} c{c_int(i)};")
        lines.append("};")
        return lines

    # The unit

    def top_level(self, body: ir.Body) -> tuple[list[tuple[str, str]], list[str]]:
        """A top level's local declarations (its variables bound in loops) and
        its statements."""
        self.fs = _FunctionState(None)
        self.fs.volatile = self.volatile_vars(body)
        decls = self.declare_locals(body, self.globals)
        self.lines = []
        self.indent = 1
        self.body(body)
        return decls + self.fs.locals, self.lines

    def print_unit(self) -> str:
        # The closures of each function (for its environment's struct), and
        # those bound by lets (direct calls)
        closures_of: dict[int, ir.MakeClosure] = {}
        for body in [self.unit.main, *(m.init for m in self.unit.modules), *(f.body for f in self.unit.functions)]:
            for s in walk_statements(body, into_functions=False):
                if isinstance(s, ir.Let) and isinstance(s.value, ir.MakeClosure):
                    closures_of.setdefault(id(s.value.code), s.value)
                    self.closures[id(s.var)] = s.value
                elif isinstance(s, ir.Let) and isinstance(s.value, ir.External) and self.is_function(s.var.type):
                    # Called directly
                    self.externals[id(s.var)] = s.value
                elif isinstance(s, ir.Let) and isinstance(s.value, ir.ModuleMember) and s.value.member is not None:
                    self.members[id(s.var)] = s.value
                elif isinstance(s, ir.Let) and isinstance(s.value, ir.Builtin):
                    self.builtins[id(s.var)] = s.value

        functions = []
        for f in self.unit.functions:
            functions.extend(self.function(f))
            if self.takes_reals(f):
                functions.extend(self.entry_function(f))
        module_inits = []
        for m in self.unit.modules:
            module_inits.extend(self.module_init(m))
        main_decls, main_lines = self.top_level(self.unit.main)

        module_file = any(m.exports is not None for m in self.unit.modules)
        out = ["/* Emitted by the Quest IR C printer */", '#include "quest_runtime.h"']
        if self.interface_header:
            out.append(f'#include "{self.interface_header}"')
        out.append("")
        out.extend(self.declarations())
        out.extend(self.import_declarations())
        for f in self.unit.functions:
            closure = closures_of.get(id(f))
            if f.env is not None and closure is not None:
                out.extend(self.closure_struct(f, closure))
        out.append("")
        for f in self.unit.functions:
            out.append(self.function_signature(f) + ";")
            if self.takes_reals(f):
                out.append(self.entry_signature_and_call(f)[0] + ";")
            code = self.code_name(f)
            out.append(f"static Q_UNUSED QClosure {code}_closure = {{ (void *){self.closure_code(f)} }};")
        out.append("")
        globals_ = self.global_declarations()
        for v_id, name, c_t in globals_:
            out.append(f"static {c_t} {name};")
        for m in self.unit.modules:
            clean = mangle_module_name(m.name)
            linkage = "" if m.exports is not None else "static "
            out.append(f"{linkage}QRecordVal {module_record_ident(clean)};")
            out.append(f"static bool qv_mod_{clean}_initialized = false;")
            if m.exports is not None:
                out.append(f"void qv_mod_{clean}_init(void);")
        out.append("")
        # The unit's root table: its globals that may hold pointers, and its
        # module records (docs/collector.md §3.8)
        out.append("static const QRootEntry qr_roots[] = {")
        for v_id, name, c_t in globals_:
            words = self.global_words[v_id]
            if words > 0:
                out.append(f"    {{ (void *)&{name}, {words} }},")
        for m in self.unit.modules:
            out.append(f"    {{ (void *)&{module_record_ident(mangle_module_name(m.name))}, 2 }},")
        out.append("    { NULL, 0 },")
        out.append("};")
        out.extend(self.thunk_decls)
        out.extend(self.string_definitions())
        # The layouts of the objects the unit allocates, after the thunks'
        # environment structs they size
        out.extend(objectlayout.c_definitions(self.layouts))
        out.append("")
        # The unit's functions with frames in tracebacks (docs/exceptions.md
        # §5.2)
        funcs = self.func_table_entries()
        if funcs:
            for m in self.unit.modules:
                if m.exports is None:
                    out.append(f"static void qv_mod_{mangle_module_name(m.name)}_init(void);")
            if not module_file:
                out.append("int main(int argc, char **argv);")
            out.append("static const QFuncEntry qr_funcs[] = {")
            out.extend(f"    {{ (const void *)&{c_name}, {c_string(name)} }}," for c_name, name in funcs)
            out.append("};")
            out.append("")
        # The offset tables of the records the unit views at supertypes,
        # registered for dynamic values, and its function table
        out.append("static void qr_register_dicts(void) {")
        out.append("    quest_register_roots(qr_roots);")
        if funcs:
            out.append("    quest_register_funcs(qr_funcs, sizeof qr_funcs / sizeof qr_funcs[0]);")
        registered: set[str] = set()
        for table in self.unit.static_data.offset_tables:
            dict_name = self.ctx.offset_dict_instance_name(table.view, table.layout)
            if table.registered is not None and dict_name not in registered:
                registered.add(dict_name)
                view_d, layout_d = (self.descriptor(d) for d in table.registered)
                out.append(f"    quest_register_record_dict({view_d}, {layout_d}, &{dict_name});")
        out.append("}")
        out.append("")
        out.extend(functions)
        out.extend(self.thunk_defs)
        out.extend(module_inits)
        if module_file:
            return lines_text(out)
        out.append("int main(int argc, char **argv) {")
        out.append("    quest_gc_init();")
        out.append("    quest_builtins_init(argc, argv);")
        out.append("    qr_register_dicts();")
        for imp in self.unit.imports:
            out.append(f"    qv_mod_{mangle_module_name(imp.canonical_path)}_init();")
        for m in self.unit.modules:
            out.append(f"    qv_mod_{mangle_module_name(m.name)}_init();")
        out.extend(f"    {c_t} {name};" for c_t, name in main_decls)
        out.extend(main_lines)
        out.append("    return 0;")
        out.append("}")
        out.append("")
        return lines_text(out)

    def global_declarations(self) -> list[tuple[int, str, str]]:
        found = []
        seen: set[int] = set()
        for body in [self.unit.main, *(m.init for m in self.unit.modules)]:
            for s in walk_statements(body, into_functions=False):
                for v in statement_binders(s):
                    # An Ok global has no words unless it is a var, whose
                    # address may be passed to a var or out parameter, as a
                    # local's is (var_c_type makes it a QVal)
                    if (id(v) in self.globals and id(v) not in seen
                            and not (self.is_ok(v.type) and not v.mutable)):
                        seen.add(id(v))
                        found.append((id(v), self.name(v), self.var_c_type(v)))
                        # The words of it a root table lists: all of them if
                        # any may be a pointer, else none; a handler's variable
                        # is a copy of the exception state, whose every word
                        # may be one
                        if id(v) in self.handler_vars:
                            self.global_words[id(v)] = EXCEPTION_STATE_WORDS
                        elif self.holds_pointer(v.type):
                            self.global_words[id(v)] = len(objectlayout.representation_kinds(shape(v.type)))
                        else:
                            self.global_words[id(v)] = 0
        return found

    def func_table_entries(self) -> list[tuple[str, str]]:
        """The C functions of the unit that have frames in tracebacks, and their
        frame names: its functions with names (not those the passes made), its
        modules' initializers, and a program's main."""
        entries = [(self.code_name(f), f.trace_name) for f in self.unit.functions if f.trace_name is not None]
        entries.extend((f"qv_mod_{mangle_module_name(m.name)}_init", init_frame(m.name)) for m in self.unit.modules)
        if not any(m.exports is not None for m in self.unit.modules):
            entries.append(("main", MAIN_FRAME))
        return entries

    def emit_catches(self, handler: str, catching: str, catches: tuple[ir.Atom, ...]) -> None:
        """Records in a try's handler what it catches (docs/exceptions.md
        §5.1)."""
        if catching == ir.CATCH_ALL:
            self.emit(f"{handler}.catches = NULL;")
            self.emit(f"{handler}.n_catches = Q_CATCH_ALL;")
        elif catching == ir.CATCH_ALL_TRACED:
            self.emit(f"{handler}.catches = NULL;")
            self.emit(f"{handler}.n_catches = Q_CATCH_ALL_TRACED;")
        elif catching == ir.CATCH_UNKNOWN:
            self.emit(f"{handler}.catches = NULL;")
            self.emit(f"{handler}.n_catches = Q_CATCH_UNKNOWN;")
        else:
            array = self.fresh_name("_qc")
            self.emit(f"const QException *{array}[] = {{ {comma(self.atom(a) for a in catches)} }};")
            self.emit(f"{handler}.catches = {array};")
            self.emit(f"{handler}.n_catches = {c_int(len(catches))};")

    def module_init(self, m: ir.Module) -> list[str]:
        """A module's initializer, whose body makes its record
        (ir.Module.record), stored in the module's global. A module file's is
        extern, as are its record and its exported functions, and initializes
        the modules it imports first, as a program's main does."""
        clean = mangle_module_name(m.name)
        decls, lines = self.top_level(m.init)
        linkage = "" if m.exports is not None else "static "
        out = [f"{linkage}void qv_mod_{clean}_init(void) {{",
               f"    if (qv_mod_{clean}_initialized) return;",
               f"    qv_mod_{clean}_initialized = true;"]
        out.extend(f"    {c_t} {name};" for c_t, name in decls)
        out.extend(self.abstract_type_registrations(m))
        if m.exports is not None:
            out.append("    qr_register_dicts();")
            out.extend(f"    qv_mod_{mangle_module_name(imp.canonical_path)}_init();" for imp in self.unit.imports)
        out.extend(lines)
        # The record the initializer made last
        out.append(f"    {module_record_ident(clean)} = {self.atom(m.record)};")
        out.append("}")
        out.append("")
        if m.exports is not None:
            out.extend(self.exported_functions(m))
        return out

    def exported_functions(self, m: ir.Module) -> list[str]:
        """A module file's exported functions (`qv_<module>_<member>`,
        c/declarations.py), one for each of its interface's functions and
        polymorphic values, which call its export's closure."""
        clean = mangle_module_name(m.name)
        out = []
        for name, export in m.exports.items():
            sig = module_function_signature(clean, name, export.type, self.c_type)
            if sig is None:
                continue
            ret_c, ident, param_decls = sig
            args = module_function_arguments(export.type)
            known = self.closures.get(id(export))
            if known is not None and not known.type_args and not known.captures:
                called = call(self.code_name(known.code), ["NULL"] + args)
            else:
                fn_ptr = closure_fn_ptr_type(export.type, self.ctx)
                clos = self.name(export)
                quants, params, result_t = fun_shape_signature(export.type)
                called = self.closure_call(f"(({fn_ptr})({clos}->fn))", [f"(void *){clos}"] + args[:len(quants)],
                                           args[len(quants):], params, result_t)
            out.append(f"{ret_c} {call(ident, param_decls or ['void'])} {{")
            out.append(f"    {called};" if ret_c == "void" else f"    return {called};")
            out.append("}")
            out.append("")
        return out

    def abstract_type_registrations(self, m: ir.Module) -> list[str]:
        """Registers a module's abstract types with their representations, for
        dynamic values (docs/dynamic.md §2.3), as the describe pass listed them
        (an operator's representation as a template whose holes are its
        parameters); a representation without a descriptor is not registered."""
        registrations: list[str] = []
        for global_name, arity, d in m.abstract_types:
            try:
                form = descriptor_form(d.type, self.ctx)
            except MissingDescriptorError:
                continue
            registered = call("quest_register_abstract_type", [c_string(global_name), c_int(arity), form.c_expr])
            registrations.append(f"    {registered};")
        return registrations

    def import_declarations(self) -> list[str]:
        imports: list[ir.Import] = []
        seen: set[str] = set()
        for imp in self.unit.imports:
            if imp.canonical_path not in seen:
                seen.add(imp.canonical_path)
                imports.append(imp)
        lines = []
        for imp in imports:
            clean = mangle_module_name(imp.canonical_path)
            lines.append(f"extern QRecordVal {module_record_ident(clean)};")
            lines.append(f"extern void qv_mod_{clean}_init(void);")
        lines.extend(self.decl_emitter.emit_precompiled_module_declarations(
            [(imp.canonical_path, imp.record_type) for imp in imports]
        ))
        return lines

    def declarations(self) -> list[str]:
        """The declarations of the types the unit uses: structs, offset tables,
        descriptors, and adapters."""
        data = self.unit.static_data
        decl = CDeclarationEmitter(self.ctx, lambda t: qtype_to_c_type(t, self.ctx))
        self.decl_emitter = decl
        # The aggregates of the types the describe pass listed
        # (ir.StaticData.types)
        agg_types, _, _ = collect_aggregate_types(list(data.types), self.ctx)

        # The static tables the unit's operations refer to (ir.StaticData), by
        # their C names
        offset_tables = {
            (record_struct_name(t.view, self.ctx), record_struct_name(t.layout, self.ctx)): (t.view, t.layout)
            for t in data.offset_tables
        }
        tag_maps = {(type_tag(t.target), type_tag(t.source)): (t.target, t.source) for t in data.tag_maps}
        lines = []
        lines.extend(decl.emit_forward_typedefs(agg_types))
        lines.extend(decl.emit_aggregate_structs(agg_types))
        lines.extend(decl.emit_evidence_dictionaries(agg_types, list(offset_tables.values())))
        lines.extend(decl.emit_coercion_tables(list(self.tuple_casts.values()), list(tag_maps.values())))
        lines.extend(decl.emit_type_descriptors([d.type for d in data.descriptors if not d.echo],
                                                self.static_descriptor,
                                                [d.type for d in data.descriptors if d.echo],
                                                [name for name, _ in agg_types]))
        lines.extend(decl.emit_fun_type_adapters(decl.emitted_fun_types))
        return lines


def print_c(unit: ir.Unit, env: Any, interface_header: Optional[str] = None) -> str:
    """The C translation of a described unit: a program, or a module file
    (including its interface's C header, if it has one)."""
    return CPrinter(unit, env, interface_header).print_unit()
