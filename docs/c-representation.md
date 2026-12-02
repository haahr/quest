# Quest C Representation and Runtime ABI Design

This document specifies the C representation of Quest values, types, aggregates, closures, environments, exceptions,
and identifier mappings that both compilers' C backends print ([codegen-c.md](codegen-c.md)), and the shared runtime
in `runtime/`.

The native arm64 backend and the JIT compute the same layouts and call the same runtime ([arm64.md](arm64.md) §3.3,
§7), so these representations are the contract between every backend's units; nothing in them is specific to arm64,
and the C backend also targets x86-64 (Linux).

---

## 1. Design Goals and Architectural Principles

1. **64-bit Word Uniformity:** Every Quest value in a generic variable, parameter, or aggregate field occupies
   exactly one 64-bit word (`QVal`). All pointers and integer/floating-point primitives are 64 bits.
2. **Recommended Synthesis for Aggregates:**
   - Specific, typed C `struct` definitions for concrete, statically-known types (enabling natural field access and
     seamless debugger inspection in `lldb` and `gdb`).
   - Binary layout compatibility with uniform generic representations (`QVal[]`, `QVariantVal`), ensuring zero-cost
     coercions for prefix tuple subtyping, evidence-passing record subtyping, and static variant tag remapping.
3. **Clean Identifier Namespacing:** Use prefix tags (`qv_`, `QT_`, `QK_`) to prevent collisions with C keywords and
   standard library symbols.
4. **Human-Readable Operator Mangling:** Map symbolic operators to descriptive English names
   (e.g., `<-=` $\rightarrow$ `qv_sym_lessthan_minus_equals`).
5. **Portable C99 Compile-Time Layout Enforcement:** Enforce ABI assumptions (word sizes, alignments, struct field
   offsets) at compile time via portable static assertions.
6. **Shared Runtime ABI:** Place common runtime definitions in a top-level `runtime/` directory usable by both
   transpiled C and native assembly backends.

---

## 2. Compile-Time Layout Assertions in Portable C99

To guarantee that C compilers lay out memory identically to our ABI expectations across platforms, we enforce layout
properties at compile time via `static_assert`.

While C11 standardizes `<assert.h>` `static_assert` as `_Static_assert`, portable C99 achieves compile-time assertions
without language extensions via a standard negative-sized array in a typedef. This macro works uniformly with both
`sizeof` and `<stddef.h>`'s `offsetof(...)` constructs because both evaluate to compile-time integer constants:

```c
/* runtime/quest_runtime.h */

#include <stddef.h>

#define Q_ASSERT_CONCAT_(a, b) a##b
#define Q_ASSERT_CONCAT(a, b)  Q_ASSERT_CONCAT_(a, b)

#ifndef static_assert
#  if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#    define static_assert(cond, msg) _Static_assert(cond, #msg)
#  else
#    define static_assert(cond, msg) \
       typedef char Q_ASSERT_CONCAT(q_assert_##msg##_, __LINE__)[(cond) ? 1 : -1]
#  endif
#endif
```

If `cond` evaluates to 0, the array dimension is `-1`, triggering an immediate compiler error pointing to the
declaration and printing the descriptive message token in the error output.

The self-hosted compiler's C asserts the layouts of the unit's static data too: for each descriptor it defines, the
size of the struct it describes and the offset of each field, element, or component, and for each static offset
table, each field's offset, as `static_assert(sizeof(struct S) == 24, layout_<tag>_size)` and
`static_assert(offsetof(...) == 8, layout_<tag>_0)`. The numbers are those `questlang/repr/staticdata` computes
from the layouts of §5, which the native backend lays data out by ([arm64.md](arm64.md) §3.3), so that every C
compilation checks them.

---

## 3. Primitives and the Universal Value Word (`QVal`)

All Quest values stored in registers, local variable slots, arrays, and tuple/record fields are 64-bit words:

```c
#include <stdint.h>
#include <stdbool.h>

typedef int64_t QInt;
typedef double  QReal;
typedef bool    QBool;
typedef uint8_t QChar;   /* unsigned on every platform */

typedef union QVal {
    void    *p;   /* Heap pointers: records, tuples, arrays, strings, closures */
    QInt     i;   /* 64-bit signed two's complement integer */
    QReal    r;   /* 64-bit IEEE-754 double precision float */
    uint64_t u;   /* Raw 64-bit unsigned word for bitwise/identity checks */
} QVal;

/* ABI layout assertions */
static_assert(sizeof(QInt)     == 8, qint_must_be_8_bytes);
static_assert(sizeof(QReal)    == 8, qreal_must_be_8_bytes);
static_assert(sizeof(void *)   == 8, ptr_must_be_8_bytes);
static_assert(sizeof(QVal)     == 8, qval_must_be_8_bytes);
static_assert(sizeof(uint64_t) == 8, u64_must_be_8_bytes);
```

### 3.1. Standard Constant Definitions
Standard scalar constants are defined for `Ok` and boolean values:
```c
#define Q_OK_VAL    ((QVal){ .u = 0x0ULL })
#define Q_TRUE_VAL  ((QVal){ .i = 1LL })
#define Q_FALSE_VAL ((QVal){ .i = 0LL })
```

### 3.2. String Representation (`QString`)
Quest strings are heap-allocated, length-prefixed byte buffers supporting $O(1)$ length queries and in-place
character/substring mutation (`string.setChar`, `string.setSub`, §5.5):
```c
typedef struct QString {
    int64_t length;
    char   *data;
} QString;
```
- Two words, the length and the bytes' address: a string never changes length, so it needs no capacity.
- The header and character buffer (`length + 1` bytes with a trailing NUL byte) are allocated via `quest_string_new`.
- Runtime functions `quest_string_new(const char *data, size_t len)`, `quest_string_concat(s1, s2)`, and
  `quest_string_equal(s1, s2)` provide safe string creation, concatenation, and content comparison.
- **A string literal is static and read-only** ([extensions.md](extensions.md#string-literals)): one object for each
  distinct literal in a unit, a header word and the `QString`, whose bytes are a C string literal. The header is
  `quest_layout_string`'s address with `Q_HEADER_READONLY` (bit 63, the header word's top bit), so
  `quest_layout_of` and everything that reads a string's layout work on it, and the collector, which ignores
  addresses outside its heap, never frees it. The C backends define it as a `QStaticString`
  (`static const QStaticString qsl_N = { Q_STATIC_STRING_HEADER, { length, "bytes" } }`) and evaluate the literal as
  `(QString *)&qsl_N.string`; the SSA's builder makes it three words of data, `qso_N`, and the literal
  `symbol qso_N + 8`. `quest_string_set_char`, `quest_string_set_sub`, and the SSA's inlined `setChar` raise
  `string.error` when the bit is set; `quest_string_freeze` sets it on a heap string, for the self-hosted
  interpreters' literals.

### 3.3. Opaque C Data Structures (`QExternalType`)
Quest allows native C pointer and handle types to be declared directly in source code using the `external` keyword
(`type Handle = external "QWriter *"`):
- **Scalar Representation**: In the emitted C code, variables, function parameters, and return types of external
  types are emitted verbatim as their C type (`QWriter *`, `QReader *`, etc.).
- **Universal Word Boxing (`QVal`)**: When passed into generic polymorphic parameters (`All(A::TYPE)`), arrays, or
  abstract interface record fields, external pointer types are boxed into `QVal` via `(QVal){ .p = (void *)(expr) }`
  and unboxed via `((C_TYPE)(val.p))`.
- **Runtime Descriptors**: an external type's descriptor is opaque, named by the type, and emitted statically as
  every other descriptor is (§6.4).

### 3.4. Word Representation (`Word.T` / `QWord`)
Quest provides a standard `Word` module (`lib/word.mod.quest`) for 64-bit unsigned machine operations:
- **Concrete Representation**: `Word.T` is declared in `lib/word.mod.quest` as `Let T = external "uint64_t"`
  (`typedef uint64_t QWord;` in `runtime/quest_runtime.h`).
- **Universal Word Boxing (`QVal`)**: When boxed into `QVal`, `Word.T` occupies `uint64_t u;`:
  `((QVal){ .u = (uint64_t)(expr) })` and is unboxed via `((expr).u)`.
- **Inline C Runtime Helpers**: Operations in `lib/word.mod.quest` bind via `external` to `static inline` helpers in
  `runtime/quest_runtime.h`:
  - Bitwise and arithmetic: `quest_word_not_bits`, `quest_word_and_bits`, `quest_word_or_bits`, `quest_word_xor_bits`,
    `quest_word_add`, `quest_word_sub`, `quest_word_mul`, `quest_word_mul_hi` (the high word of the 128-bit
    product), `quest_word_lt`, `quest_word_le`, `quest_word_gt`, `quest_word_ge`.
  - Checked division and modulo: `quest_word_div_val` and `quest_word_mod_val`, raising `word.error` on zero divisors.
  - Shifts, rotations, and bit counts: `quest_word_shift_val`, `quest_word_rotate_val`, `quest_word_pop_count_val`,
    `quest_word_count_leading_zeros_val`, and `quest_word_count_trailing_zeros_val`.
  - Integer and float bit-casts: `quest_word_to_int`, `quest_word_from_int`, `quest_word_to_real_val` (raising
    `word.error` on a NaN bit pattern; [type-system.md](type-system.md) §6.3.2), and `quest_word_from_real_val`.
- **Quest-Implemented Operations**: Single-bit operations `getBit`, `setBit`, and `clearBit`, and the bitfields
  `extract` and `replace`, are implemented in Quest within `lib/word.mod.quest` utilizing `shift`, `andBits`,
  `orBits`, `notBits`, and `sub`.
- **Word Size Constant**: `word.bits` provides the word width `64`.

### 3.5. Rationale for Uniform 64-Bit Representation vs. Non-64-Bit Alternatives
During C backend design, alternatives such as unboxed 8-bit integers/chars or unboxed heterogenous tuples were
evaluated:
1. **Generic Uniformity & Polymorphism:** In Quest, any polymorphic type variable `X <: Any` or higher-order quantifier
   can be instantiated with arbitrary types. Variable-width types (e.g. 1-byte chars or 2-byte ints) would necessitate:
   - Dynamic boxing/unboxing overhead on every generic parameter or aggregate field read.
   - Whole-program whole-type specialization, which cannot handle polymorphic recursion, existential types, or
     dynamic typing.
   - Fat pointers or runtime layout descriptors.
2. **Predictable Stride and Alignment:** Uniform 64-bit words guarantee that all aggregate slots are multiples of 8
   bytes, enabling zero-cost prefix tuple subtyping and constant-stride array indexing without struct padding anomalies.
3. **Specialized Scalar Optimization:** While the universal representation is 64-bit `QVal`, the C transpiler emits
   native C scalar types (`QInt`, `QReal`, `QBool`, `QChar`, `QString*`) for statically-known local variables and
   non-generic functions. This preserves register allocation and zero-boxing overhead where types are known at compile
   time.

### 3.6. ABI and Calling Convention Properties
- Under **AAPCS64** (macOS and Linux AArch64), `QVal` is an 8-byte composite type containing integer/pointer members;
  it is passed in a single **64-bit general-purpose register** (`x0`–`x7`) and returned in `x0`.
- Under **System V AMD64** (x86-64), `QVal` is classified as `INTEGER` class and passed in `rdi`, `rsi`, `rdx`, etc.,
  and returned in `rax`.
- For non-generic, specialized Quest functions whose types are statically known, the transpiler generates native C
  signatures (e.g. `QReal qv_add(QReal qv_a, QReal qv_b)`), allowing floats to remain in floating-point registers
  (`d0`–`d7`) without `fmov` overhead.

---

## 4. Identifier Mapping and Operator Mangling

### 4.1. Namespace Prefixes
All Quest identifiers map to C identifiers using explicit namespace prefixes (specified in full in
[name-mangling.md](name-mangling.md)):
- **`g_` for Global Variables and `l_` for Local Variables:**
  - `let x = 1` (top level) $\rightarrow$ `g_x`
  - `let default = true` (local) $\rightarrow$ `l_default` *(safely avoids collision with C `default`)*
- **`qf_` for Static IR Functions and Record Struct Fields:**
  - `let fib(n: Int): Int = ...` $\rightarrow$ `qf_fib`
  - `record return = 1 end` $\rightarrow$ `.qf_return`
- **`qm_` for Module Record Instances and `qv_` for Module Exports & Initializers:**
  - `module util/path` $\rightarrow$ `qm_util__path`, `qv_mod_util__path_init`, `qv_util__path_join`
- **`QT_` for Record Struct Tags:**
  - `Let Point = Record ... end` $\rightarrow$ `struct QT_Point_<digest>`

### 4.2. Operator and Symbol Name Mangling
Quest supports arbitrary symbolic operator names. Symbolic characters map to human-readable names prefixed by `qv_sym_`:

| Symbol | Mangle Segment | Symbol | Mangle Segment | Symbol | Mangle Segment |
| :---: | :--- | :---: | :--- | :---: | :--- |
| `+` | `plus` | `-` | `minus` | `*` | `star` |
| `/` | `slash` | `=` | `equals` | `<` | `lt` |
| `>` | `gt` | `!` | `bang` | `?` | `question` |
| `:` | `colon` | `@` | `at` | `#` | `hash` |
| `$` | `dollar` | `%` | `percent` | `^` | `caret` |
| `&` | `amp` | `|` | `pipe` | `~` | `tilde` |
| `\` | `backslash` | `.` | `dot` | `'` | `prime` |

#### Examples:
- `+` $\rightarrow$ `qv_sym_plus`
- `++` $\rightarrow$ `qv_sym_plus_plus`
- `<-=` $\rightarrow$ `qv_sym_lt_minus_equals`
- `<>` $\rightarrow$ `qv_sym_lt_gt`
- `:=` $\rightarrow$ `qv_sym_colon_equals`
- `>>=` $\rightarrow$ `qv_sym_gt_gt_equals`

---

## 5. Aggregate Representations

### 5.1. Tuples
Tuples are ordered collections of 64-bit values. In Quest, tuple components can have explicit names
(`Tuple a:Int b:Real end`) or be positional (`Tuple Int Real end`), or a mix of both.

- **Field Naming Conventions:**
  - **Tuple components** use 0-indexed numerical tags: `_<index>` (`_0`, `_1`, etc.).
  - Named components (e.g. `p.x`) are resolved at compile time to their corresponding positional slot (`p->_0`).
  ```c
  /* Quest: Tuple x:Int y:Real String end */
  typedef struct QTuple_Int_Real_String {
      QInt     _0;  /* Component 0 (named x in signature) */
      QReal    _1;  /* Component 1 (named y in signature) */
      QString *_2;  /* Component 2 */
  } QTuple_Int_Real_String;
  ```

- **Generic View:**
  Any tuple pointer can be treated as a sequence of `QVal` words:
  ```c
  typedef struct QTuple {
      QVal elements[];
  } QTuple;
  ```

- **Slots:**
  Every slot of an aggregate (a tuple component, an option payload component, a record field, an array element, an
  auto value's component, a module record's field) is one 8-byte word holding the value's *slot representation*
  (`slot_representation` in `repr/layout.py`, `layout.slotCType` in the self-hosted compiler): a record or
  variant is a pointer to an immutable 16-byte box
  (`QRecordVal *`, `QVariantVal *`, made by `quest_record_box` and `quest_variant_box`), a `Bool` or `Char` is a word
  of its own (`QBoolSlot`, `QCharSlot`: 0 or 1, or the character, as a `QVal`'s `.i` holds it), an `Ok` is the word
  `Q_OK_VAL` (a `QVal`, since `Ok` has no C type of its own), and any other value is its representation. A slot thus holds exactly the value's `QVal` form, so the slots generic code lays out for a
  type parameter (`QVal`) agree in memory with native ones for every type argument, and the runtime reads and writes
  any slot as a word (`quest_slot_read`, `quest_slot_write`). Locals, parameters, and results stay unboxed (16-byte
  `QRecordVal` and `QVariantVal`), so field access is unchanged. A box is never changed once made (storing into a
  `var` slot stores a new box), so a record or variant read from one slot is stored into another in the same box:
  the represent pass binds the box a slot read gives to a boxed variable and stores that (`ir/slots.py`, docs/ir.md
  §8.3), as it does when the value is boxed into a `QVal` word. Boxes share allocations where they can: a record is
  made in its box (its payload follows the box in one allocation), and an aggregate being made allocates after itself
  the boxes of the fields that need new ones (the pass marks them `embedded`; `embedded_boxes` in the printer), so that
  storing a record or variant rarely allocates on its own (the collector recognizes pointers into an allocation's
  interior, through its start bits). The location a
  `var` or `out` parameter of a record or variant type points to holds the value boxed too
  (`location_representation`): the address of a slot is passed as it is, and a local variable whose address is taken
  is held boxed.

- **Zero-Cost Prefix Subtyping & Memoized Cast Verification:**
  Because each field is 8 bytes at consecutive 8-byte offsets, a pointer to an extended tuple (e.g. 3 components) is
  physically identical in its first 16 bytes to its prefix tuple (2 components). Passing an extended tuple to a
  function expecting a prefix requires only a pointer cast in C:
  ```c
  QTuple_Int_Real *sub = (QTuple_Int_Real *)tuple_3;
  ```
  To guarantee that compiler layout and alignment assumptions hold true, the printer **memoizes every tuple
  cast** `(SourceTuple, TargetTuple)` it prints (a `cast` plan between two tuple structs). For each unique pair, it
  emits compile-time `static_assert` statements verifying that the byte offset of each prefix field in `SourceTuple`
  exactly matches the corresponding field in `TargetTuple`:
  ```c
  /* Memoized Tuple Coercion Assertions for (QTuple_Int_Real_String -> QTuple_Int_Real) */
  static_assert(offsetof(QTuple_Int_Real_String, _0) == offsetof(QTuple_Int_Real, _0),
                tuple_cast_offset_match_0);
  static_assert(offsetof(QTuple_Int_Real_String, _1) == offsetof(QTuple_Int_Real, _1),
                tuple_cast_offset_match_1);
  ```
  If field padding or struct alignment ever differs between the two types, compilation fails immediately.

- **Existential Tuples & Erasure of Type Formals:**
  In existential tuple types (`Tuple A::TYPE a: A end`, `Tuple T::POWER(Int) value: T end`), type formal components
  are erased from the physical C struct (`struct QTuple`), so only value components occupy struct fields (`_0`, `_1`,
  etc.). In runtime type descriptors (`QTupleTypeDescriptor`), abstract type components are recorded with opaque
  witness descriptors (`QTYPE_KIND_OPAQUE`) so that `dynamic.extern` and `dynamic.intern` preserve existential type
  boundaries (§11).

- **Unbounded vs. Bounded Path-Type Lowering:**
  - Unbounded type variables and path-types (`A::TYPE`, `p.T`) map to uniform 64-bit `QVal`. Concrete scalar values
    assigned to abstract slots are boxed via `qval_wrap`, and extracted abstract values are unboxed via `qval_unwrap`.
  - Bounded type variables and path-types (`A::POWER(T)`, `p.T` where `p.T <: T`) resolve directly to the bound's
    native C type (e.g. `A <: Int` resolves to `QInt`, `A <: Real` to `QReal`), enabling unboxed, zero-overhead access.
  - **Own views.** Generic code holds a value of a type parameter bounded by a record, variant, option, or tuple type
    at its own view, its type argument's, in the bound's representation (a record with its own offset table, a variant
    with its own tags, an option or tuple as it is, perhaps a proxy), as the caller holds it: nothing is converted when it is passed to or returned
    from generic code, so mutable data holding such values (arrays, `var` components and cells) is shared as it is.
    Generic code reads such a value through the bound by a **view map** (`QViewMap`, `quest_view_map(actual,
    bound)`, memoized per pair), which a function fetches where it begins for each type parameter whose values its
    body reads so (`ir.Function.view_maps`): for a record, the index in the type argument's offset table of each of
    the bound's fields; for a variant or option, the bound's tag for each of the type argument's; and the descriptors
    to convert a part from, where the type argument's type for it differs from the bound's (a field, tuple component,
    payload, or option component at a subtype's view). A field is read through the map, as stored and converted
    (`quest_view_record_field`), or addressed through it (`quest_view_record_slot`, for `var` fields), a tuple's
    component likewise (`quest_view_tuple_element`, `quest_view_tuple_slot`, through a proxy if the value is one), a
    tag mapped (`quest_view_option_tag`), and a payload or option component converted (`quest_view_part`,
    `quest_view_option_component`). Used at another type (its bound, say), such a value is converted by the runtime
    between the two descriptors (a `view` plan). A module's abstract type with a bound is held viewed at its bound
    outside the module (§6.4).

- **Closure Adaptation Thunks:**
  When a tuple with concrete function signatures (e.g. `create: Int -> Counter` where `Counter = Int`) is coerced or
  packed into an existential tuple with abstract signatures (e.g. `create: Int -> A`), the underlying C function
  pointer types differ (`QInt (*)(void *, QInt)` vs `QVal (*)(void *, QInt)`). The represent pass converts it with
  an `adapt` plan, which the printer prints as a static adaptation thunk (`qa_adapt`) that calls the closure it adapts, unwraps any `QVal` arguments, calls the concrete
  function, and wraps abstract return values with `qval_wrap`. The same thunks implement function subtyping: a closure
  of type `Fun(x: Small): Big` used at `Fun(x: Big): Small` gets a thunk that coerces each argument from the target's
  parameter type to the closure's (giving the `Big` record a `Small` view) and the result from the closure's result
  type to the target's, with the ordinary coercions (record views, variant tag maps, nested thunks).
  A closure passed to a polymorphic function, or returned from one, at a type that mentions its type parameters
  (`All(b: Box(A)) A` at `A = Bool`) gets a thunk that converts its arguments from the callee's generic layouts to
  native ones and its result back, as calls do (Polymorphic Calls, below). So does the closure that applies a
  polymorphic function to types only (`getBox(:Bool)` used as a value, `type_app` in `codegen/c/printer.py`,
  `printer.typeApp` in the self-hosted compiler), which converts
  native arguments to the function's generic layouts and its result back.

- **Tuple Conversions:**
  A tuple converted to a supertype whose components change view is not copied but viewed through a proxy of the
  original (§5.8), whatever changes: a record's offset table, a variant's tags, a nested tuple's or option's view, a
  closure's signature. A tuple whose components keep their views (a prefix, or components whose slots agree, such as
  a scalar used as a type parameter's `QVal`) is cast:
  - **Polymorphic Calls (Generic and Native Layouts):** A polymorphic function lays out a tuple or option over its
    type parameters generically, each component of a parameter a `QVal` (`let pair(A::TYPE B::TYPE a: A b: B): Tuple
    :A :B end` builds a `QTuple_QVal_QVal`), whether the type is written out or reached through a type operator
    (`Box(A)`) or a recursive type (`List(A)`, whose nodes hold `QVal` heads). A call converts each such argument from
    the native layout of its type at the call's type arguments to the callee's layout, and each such result back
    (plans with a layout context: the instantiation, and the direction; `layout_plan` in `ir/represent.py`,
    `represent.layoutPlan` in the self-hosted compiler). Every slot
    holds a value's `QVal` form (Slots, above), so the layouts agree in memory whatever the type arguments
    (`generic_layout_agrees`, the self-hosted `genericLayout.genericLayoutAgrees`, §6.4.5), and the value is used as it
    is, through a pointer cast: it keeps its identity,
    and a recursive value is not copied (a bounded type parameter's value is held at its own view, above). The
    layouts differ only where a component is a closure whose C signature changes (a `QVal` parameter or result in a
    register agrees only with integers and pointers). Such a value is converted by `quest_convert`, from and to the
    descriptor of the type laid out each way (for the callee's layout, the type's template with a hole for each of the
    callee's type parameters, instantiated with the type arguments, `layout_descriptor` in `ir/describe.py`,
    `describe.layoutDescriptor` in the self-hosted compiler): a tuple or
    option into a proxy (§5.8), which shares the original's identity and `var` components, or a copy where the target
    type cannot be proxied (a closure among its components whose C signature changes with the layout).
    A value whose conversion would copy mutable data laid out differently (an array of such values) cannot be
    converted, since the copy would not share its updates; the compiler rejects the call
    (`generic_layout_copies_mutable_data`), as the program's error, located at the statement that needs the
    conversion, as it rejects such a value of an abstract type operator's application (below). An array's C type is
    the same whatever its elements, so its layout is judged from its type, not its C type.
  - **Shared data laid out alike passes as it is.** Two types whose values are laid out word for word alike
    (`sameSlots` in the self-hosted `represent`, `_same_slots` in `ir/represent.py`) need nothing between them, or a
    cast for a tuple, however their types differ. A slot is one word, a `QVal` holds a scalar or pointer in its
    bits, and a record or variant is boxed in a slot either way, so a box or unbox changes no slot. Tuples,
    records, variants, and options agree where each of their slots does, and records with the same fields have the
    same offsets. So an `Array(Tuple a: Int b: Int end)` inside a module is an `Array(Tuple a: m.T b: m.T end)`
    outside it, shared and written through on both sides (`modules/abstract_*_arrays`), and a record or tuple whose
    fields change only so needs no proxy or record view. A module's bounded abstract tuple (`T <: Tuple ... end`)
    agrees with its concrete tuple when the concrete tuple has at least the bound's prefix fields, with the same
    names, without the bound adding `var`, and with each prefix slot agreeing (the hidden trailing fields stay intact
    on the heap object, and `Array` is invariant while `T` is abstract). Anything else held at a bounded type
    parameter's own view or a module's bound does not agree. Two function types agree where their closures are
    called alike: as many type parameters and parameters, of the same modes, each value parameter and the result of
    the same passing class (`quest_passing_class`: an integer, pointer, `QVal`, `Ok`, `Bool`, `Char`, or `Real` in a
    general register, since the code a closure points to takes and returns a `Bool` or a `Char` as a word, a `Real`
    as its bits in one, and an `Ok` as `Q_OK_VAL`'s, §6.2; and a record or variant, a register pair, each its own
    way), every `var` or `out` parameter's cell being a word (a `Bool`'s or `Char`'s too, §6.5), and their types
    agreeing in turn. So an array of functions over a module's abstract type represented by an `Int` or a `Real` is shared
    (`modules/function_arrays`, `modules/real_function_arrays`, `modules/real_steps`), and one of a generic layout's
    functions returning a `Bool`, a `Char` (`modules/predicate_arrays`) or an `Ok` (`modules/ok_function_arrays`),
    or taking a `var` `Bool` or `Char` (`modules/cell_arrays`), but not one over a record, whose
    closure's C signature changes with its types (a `QRecordVal` pair for a `QVal`). An array of such elements, used
    at another type, is the program's error ("Compiled code cannot use an array of type ...";
    `errors/run/record_function_arrays`). The WebAssembly backend's closures could serve there (wasm.md §3.1); a
    class check where such a function is read from shared data would lift it in the native backends, which nothing
    needs yet (tasklist.md, optimization-experiments.md).
  - **Abstract Types (Generic Layout Outside the Module):** a value of an application of a module's abstract type
    operator (`handler.T(Real)`, for `Let T = Fun(K::TYPE) Tuple f: All(k: K) K end`) is opaque outside the module,
    which cannot convert it, so it has one layout there whoever made it: the module's generic code's, its
    representation laid out with each of the operator's parameters a `QVal` (`abstract_instance` in
    `repr/generic_layout.py`, `genericLayout.abstractInstance` in the self-hosted compiler). The module's code at
    concrete arguments lays the representation out natively, which
    differs where a closure's C signature changes with them (a `QReal` or a record's register pair for a `QVal`), and
    converts at the module's boundary: where a member of one of the unit's modules is called from outside it, an
    argument or result of the abstract type at the representation's native type converts by a `view` plan between
    the generic layout's descriptor (the representation's template) and the native one (`_abstract_plan` in
    `ir/represent.py`, `abstractPlan` in the self-hosted `represent`); a module file's export whose interface type holds
    such a value is bound converted to that
    type (`abstract_layouts_differ`, the self-hosted `genericLayout.abstractLayoutsDiffer`), so its adapter converts for
    other units. A generic function of the module
    takes and returns such values as they are, its own layout being the generic one. A call from outside the module
    that would be specialized to such a native layout is not (ir.md §8.1), so that the generic code serves it
    without converting (`modules/abstract_closure_layouts`). Where the conversion would copy mutable data (an
    array of such closures), it is rejected, as at a polymorphic call (`errors/run/rejected_layout`).

### 5.2. Records and Subtyping (Evidence Passing)
Under Cardelli's structural subtyping with multiple inheritance, field offsets cannot be assigned globally.
As established in `docs/runtime-design.md`, Quest uses the **Evidence Passing** model:

1. **Concrete Record Payload & Object Header:**
   A heap-allocated block of 64-bit words beginning with an 8-byte object header (`QRecordHeader`), followed by
   fields sorted alphabetically by field name and prefixed with `qf_` (named `QT_<Alias>_<digest>` or `QT_record_<digest>`, after the record's shape):
   ```c
   /* Quest: Let Point = Record x: Int y: Real end */
   typedef struct QT_Point {
       QRecordHeader header;  /* { const QTypeDescriptor *descriptor; } (8 bytes): the payload's layout */
       QInt          qf_x;
       QReal         qf_y;
   } QT_Point;
   ```
2. **Evidence Dictionary (`OffsetDict_<Name>`):**
   A concrete C struct whose members are `size_t offset_<field>` corresponding to the expected fields of the target record type.
   Static instances in `.rodata` (`offsetdict_<Target>_<Source>`) initialize these offsets using `<stddef.h>`'s `offsetof`:
   ```c
   typedef struct OffsetDict_Point {
       size_t offset_x;
       size_t offset_y;
       QRecordStoredTypes stored_types;
   } OffsetDict_Point;

   static const OffsetDict_Point offsetdict_Point_Point3D = {
       offsetof(QT_Point3D, qf_x),
       offsetof(QT_Point3D, qf_y),
       NULL
   };
   ```
   The trailing `stored_types` handles depth subtyping without copying. It is `NULL` when the payload stores every
   field at the view's type for it; otherwise it is an array giving, for each field the payload stores at a
   different type (a subtype: a `Record inner: Big end` payload viewed as `Record inner: Small end`) or in a different
   layout (a record made by generic code stores an `A` field as a `QVal`, §6.4.5), that type's descriptor, and `NULL`
   for the others. A `var` field must be stored as the view stores it, since updates go through the view; a layout
   that stores it differently is a fatal run-time error (`quest_layout_conversion_error`). Static tables relate only records whose shared fields have equal types, so
   their `stored_types` is always `NULL`; the runtime fills it in when it builds a table.
   The header records the payload's *layout*, the descriptor of the record type it was created with
   (`&quest_type_QT_Point`); `quest_record_layout(r)` reads it. A value whose static type is `Point` may have a larger
   layout, such as `Point3D`'s.
3. **Offset Table Map:** The runtime keeps every offset table in one map keyed by (view type, layout), where the
   view is the record type the table serves. Coercing a record to a supertype whose layout is not known statically
   (anything but a record literal) uses it: `quest_record_view(r, &quest_type_<Target>)` keeps the payload and looks
   up the table for the payload's layout, read from its header. The record's static type is not enough, because it
   may itself be a view of a larger record. `quest_record_dict(view, layout)` returns the table, building it from the
   two descriptors on a miss (`NULL` if the layout lacks a field of the view), and `quest_register_record_dict`
   adds one. A compiled program pre-populates the map in `main` with its static `offsetdict_<Target>_<Source>`
   tables (those of its record literals, the unit's static data, ir.md §8.4) whose types are closed, registered under
   (`Target`, `Source`). Deserialization (`dynamic.intern`) takes its tables from the map.
4. **First-Class Uniform Record Value (`QRecordVal`):**
   - Every record value in variables, function parameters, and returns is represented as a first-class 16-byte struct:
     ```c
     typedef struct QRecordVal {
         void       *val;   /* Pointer to heap-allocated QT_<Record> payload */
         const void *dict;  /* Pointer to static OffsetDict_<Record> */
     } QRecordVal;
     ```
   - On AAPCS64, `QRecordVal` is passed and returned directly in register pairs (`x0, x1`) without heap allocation.
5. **Field Access:**
   - Evaluates dynamic offset from the embedded evidence dictionary:
     ```c
     (*((QFieldType *)((char *)r.val + ((const OffsetDict_Target *)r.dict)->offset_x)))
     ```
   - Reading an immutable field whose type is a record, variant, option, nonempty tuple, or function also checks the
     table's `stored_types`. When it names a type for the field, the value is read as stored
     (`quest_slot_read(slot)`) and converted to its view at the field's type with
     `quest_convert(v, stored, &quest_type_<FieldType>)`: records get the offset table for the view, variants and
     options their tags in the field's type, tuples and options get proxies (§5.8), and closures adapted. Scalar, `var`, and
     other fields are read with the single offset load. `quest_record_field_value` does the same for the runtime.
6. **Storage in Aggregates:** A record in a slot (a tuple component, record field, option payload, array element, or
   auto component) is a pointer to an immutable box holding its `QRecordVal`, viewed at the slot's type (§5.1, Slots).
   Reading it reads the box; storing it makes a box, or reuses the one it was read from. Subtyping coercion (attaching
   the target's offset table) is applied before it is stored.
7. **Bounded Type Parameters (`A <: Record`):**
   - **Descriptor Retention:** Bounded polymorphic functions retain `const QTypeDescriptor *descriptor_A` in their
     C function signatures to support separate compilation and uniform reflection.
   - **Own Views:** Parameters of bounded type `p: A` are passed as unboxed 16-byte `QRecordVal` structs at their own
     view, the type argument's: the caller passes its value as it is, and a result is the caller's as it is.
   - **Field Access Through a View Map:** Field access `p.x` inside the bounded function reads the type argument's
     offset table at the index the function's view map gives for `x` (§5.1, Own views), and converts an immutable
     field from the type the payload stores it at (or the type argument's type for it) to the bound's.

### 5.3. Options and Variants (Sums)

Cardelli's *Typeful Programming* establishes a fundamental distinction between **ordered sums (`Option`)** and
**unordered sums (`Variant`)**. The C runtime reflects this exact distinction:

#### 1. Option Types (Ordered, Dense 0-Indexed Enums with Inline Union Payloads)
By language definition, `Option` types are strictly ordered collections of signatures (§4.5). Unlike variants, an
option branch carries a full signature, meaning a branch may contain **zero, one, or multiple components**:
```quest
Let T =
  Option
    a                     (* 0 components *)
    b with x:Bool end     (* 1 component:  x:Bool *)
    c with x,y:String end (* 2 components: x,y:String *)
  end
```
Cardelli explicitly defines the `ordinal(o)` operator, which exposes the 0-based integer index of an option at
runtime, and the `!` extraction operator, which unpacks the branch signature:
```quest
• bOption!b
» tuple 1 let x=true end : Tuple :Int x:Bool end
```

To support zero or multiple components without auxiliary heap allocations, each concrete `Option` type emits a C
`struct` containing the 0-based `tag` followed by an **inline `union` of branch structs**. Tags number the cases
in the order of their names (shapes order them so, [ir.md](ir.md) §4.1), since types listing the same cases in
different orders are equal and share one struct; where a static type lists its cases in another order, `ordinal(o)`
maps the tag to the case's index in it through a constant table, and `option ordinal(n) of T end` maps back. The
example below lists its cases in name order:
```c
/* Generated for Option type T */
typedef enum {
    QTAG_T_a = 0,
    QTAG_T_b = 1,
    QTAG_T_c = 2,
} QT_T_Tag;

typedef struct QT_T {
    int64_t tag; /* 0-based index of the case among the cases ordered by name */
    union {
        /* branch 'a' has 0 components */
        struct {
            QBool qv_x;
        } qo_b;
        struct {
            QString *qv_x;
            QString *qv_y;
        } qo_c;
    } u; /* a case's member is its tag prefixed with qo_, so that no tag names a C keyword */
} QT_T;
```

- **Generic View (`QOptionHeader`):** Because all payload components are 64-bit aligned words, generic runtime routines
  (such as `ordinal(o)` or generic `!`) can inspect any option through a common header:
  ```c
  typedef struct QOptionHeader {
      int64_t tag;
      QVal    fields[]; /* Inline 64-bit payload fields */
  } QOptionHeader;

  static_assert(offsetof(QOptionHeader, fields) == 8, qoption_fields_at_offset_8);
  ```
- **Zero-Cost Prefix Subtyping:** Because every union branch in C begins at offset 0 of the union (offset 8 of the
  struct), branch fields in a subtype maintain identical offsets in any extended supertype.
- **Type Parameters:** An option over a type parameter passed to or returned from a polymorphic function is
  converted between the callee's generic layout and the native one as a tuple is (§5.1, Polymorphic Calls).
- **Fast Pattern Matching:**
  ```c
  switch (opt->tag) {
      case QTAG_T_a: /* 0 fields */ break;
      case QTAG_T_b: use(opt->u.qo_b.qv_x); break;
      case QTAG_T_c: use(opt->u.qo_c.qv_x, opt->u.qo_c.qv_y); break;
  }
  ```
- **Case Binders Share the Payload:** a tuple has no header, so a case's payload struct, which follows the tag, is a
  tuple of the payload's type. A case's binder points to it (`(QTuple_... *)((const char *)opt + sizeof(int64_t))`),
  allocating nothing and sharing the option's `var` components (type-system.md §6.8). Through a proxy (§5.8) it is
  the original's payload, viewed at the proxy's payload type for the case (`quest_proxy_option_payload`: the payload
  itself where no component changes view, else a proxy of it); through a bounded type parameter's view map, at the
  bound's (`quest_view_option_payload`). `opt!tag` is a new tuple: its ordinal, then copies of the components.
  A selection through `opt!tag` used as a location (`o!made.x := v`, `@o!made.x`) is lowered as a one-case switch
  whose binder is stored into, so it is the option's own component (type-system.md §6.8).
  A store into a binder's component is a store into the option, whose header is two words before the payload, not
  one: the write barrier (§9) reads the word before the tuple, and when it is under 65536, an option's tag where a
  header holds a layout's address, takes the word before that, and logs the option.
- **Cases Without Components Are Constants** (the self-hosted compiler; [extensions.md](extensions.md), "Options as
  Values"): each unit has a read-only table per option struct, one object of each tag (`qc_QT_T[n] = { { .tag = 0 },
  ... }` in C; in the SSA, a datum of words, each a tag). Making an option of a case without components is the
  address of its entry, and `option ordinal(n) of T end`, when no case of `T` has components, indexes the table. A
  table is the unit's own, since `is` compares such options by case, not address. The simplifier folds `ordinal` of a
  known option, and `is` between known options of different cases, or of one case made without components.
- **Identity:** `is` at an option type is the same object or, as extensions.md defines it, the same case with no
  components (`quest_option_is`, which `quest_val_is` calls for an option descriptor, and `quest_identity_hash`
  agrees). The bootstrap implements the same `is` without the constants.
- **Payloads Not Made** (the C printer): a tuple made only to be the payload of the option the next statement makes
  is not made, the option storing its components (when each is a slot value of the case's component shape); and
  `opt!tag.field`, a payload only the next statement reads a component of, reads the component from the option
  after checking the tag. The SSA's backends get the same, and more, from escape analysis ([ssa.md](ssa.md) §4.1);
  clang cannot remove an allocation, so the C printer keeps these while it is a backend programs use.

#### 2. Variant Types (Unordered, First-Class 16-Byte `QVariantVal`, Zero-Allocation Tag Remapping)
Unlike options, variants are unordered and each branch has **exactly one type** $A_i$ (§6.3):
```
Variant x1:A1 .. xn:An end
variant x of A with a end
```
If a branch requires no payload value, it uses the unit type `Ok` (`Variant mon,tue:Ok end`). Thus, every variant
payload is always **exactly one 64-bit word** (`QVal`). Variants are first-class unboxed values represented by
the 16-byte structure `QVariantVal`:
```c
typedef struct QVariantVal {
    int64_t tag;        /* Local dense tag index (0, 1, ...), cases ordered by name */
    QVal    payload;    /* Exactly one 64-bit word */
} QVariantVal;

static_assert(sizeof(QVariantVal) == 16, qvariantval_must_be_16_bytes);
static_assert(offsetof(QVariantVal, tag) == 0, qvariantval_tag_at_offset_0);
static_assert(offsetof(QVariantVal, payload) == 8, qvariantval_payload_at_offset_8);
```
- **Zero-Allocation Construction & Operations:** Local variants, function parameters, returns, and variable
  bindings use `QVariantVal` directly by value. Variant construction `variant x of V with a end`, checks `v?x`,
  assertions `v!x`, and `case` pattern matching require **zero heap allocations**.
- **Static Tag Remapping Dictionaries (`.rodata`):** When a variant is upcast across an unordered subtyping boundary,
  the compiler emits a static lookup table `static const int64_t tagmap_<Target>_<Source>[]` in `.rodata`, and
  performs a zero-allocation upcast by returning an unboxed compound literal:
  ```c
  (QVariantVal){ .tag = tagmap_Large_Small[src.tag], .payload = src.payload }
  ```
- **Aggregate Storage:** A variant in a slot is a pointer to an immutable box holding its `QVariantVal` (§5.1,
  Slots), whose tag is in the slot's type's numbering: storing a subtyped variant applies the static `tagmap`
  remapping first, so values read from aggregates dispatch on their tags directly.
- **Polymorphic Contexts:** When passed to unbounded polymorphic functions (`All(A::TYPE)`), `QVariantVal` is
  boxed via `quest_variant_box(v)` into `QVal.p` and unboxed via `(*((QVariantVal *)qval.p))`.
- **Bounded Type Parameters (`V <: Variant`):**
  - **Descriptor Retention:** Bounded variant functions retain `const QTypeDescriptor *descriptor_V` in their C
    function signature.
  - **Own Views:** The caller passes a variant as it holds it, its tag in its own type's numbering (§5.1, Own views).
    The callee evaluates `case`, `?`, and `!` on the tag mapped through its view map (`view->index[v.tag]`, an array
    lookup, the map fetched once per call), and converts a payload whose type the type argument narrows.
- **Specialization:** Eliminated entirely when the variant type is statically known.

### 5.4. Arrays
Arrays are mutable, length-prefixed contiguous buffers of slots (§5.1), whatever their elements: each element is its
`QVal` form, a record or variant boxed. In Quest, arrays are invariant (`Array(S) <: Array(T)` iff `S == T`), so an
element's static type is the array's:
```c
typedef struct QArray {
    int64_t length;
    QVal    data[];
} QArray;

static_assert(offsetof(QArray, data) == 8, qarray_data_at_offset_8);
```
`length` at offset 0 serves bounds checking (`quest_check_array_bounds(const void *arr_ptr, int64_t idx)`) and length
inspection (`arr->length`). Since an array of records holds pointers to boxes, as generic code's `Array(A)` holds
`QVal` words, arrays of records and variants pass to generic code by cast.

### 5.5. Strings
In Quest, strings are mutable character sequences (supporting Cardelli's `StringOp` interface):
```c
typedef struct QString {
    int64_t length;
    char   *data;     /* Null-terminated bytes, ASCII or not */
} QString;
```

### 5.6. Module Records and Lazy Initialization
Quest modules compile to first-class record values (`QRecordVal`), allowing modules to be passed as arguments or
manipulated dynamically:
- **Module State Variable**: Each compiled module emits a fat pointer, its record, and an init function, with
  external linkage when its unit exports the module to importers (a separately compiled module) and static
  otherwise:
  ```c
  QRecordVal qm_<mod>;
  static bool qv_mod_<mod>_initialized = false;
  void qv_mod_<mod>_init(void);
  ```
- **Record Struct Shape**: The module interface generates a concrete struct `QT_<Interface>` containing fields
  for each exported function closure (`QClosure *`) or value (`QVal` or concrete scalar/pointer).
- **Concrete Value Population**: When `qv_mod_<mod>_init()` executes (lazily on program startup or first import):
  1. It recursively invokes initializers for all imported modules in topological order.
  2. It evaluates local bindings and allocates `QT_<Interface>` payload struct via `quest_alloc`.
  3. All fields are populated with **concrete values**: functions use static `QClosure` records (`qf_<fn>_closure`
     or `qx_<symbol>_closure`); data fields hold evaluated constants or pointers.
  4. `qm_<mod>` is initialized with `.val = (void *)payload` and `.dict = (const void *)&offsetdict_<I>_<I>`.
  5. An importer reads an exported member through the module's record, `qm_<mod>` (an extern global its own unit
     defines): the field at the offset the record's offset table (`.dict`) gives for it, since the importer knows the
     module only by its interface, not by how the module's unit lays the record out. A call of an imported module's
     function does not go through the record: it calls the C function the module exports.

### 5.7. Recursive Types
Quest's recursive types are equi-recursive: `Rec(X) T` is equal to its unfolding `T[X := Rec(X) T]`, to any depth.
Equal types share one C representation, so a value moves between them with a plain assignment:

- **Values:** A recursive type whose unfolding is a constructed type (directly or through a type operator
  application, as `List(Int)`) is represented like its unfolding: a recursive tuple or option is a pointer to its
  struct, whose recursive components point to that same struct, and a recursive function type
  (`Rec(F) All(n: Int) F`) is a `QClosure *`, called as its unfolding is. A recursive type that unfolds to any
  other type that is not itself recursive is represented as that type: `Let Rec C = Int`, or a member of a group
  that does not refer to the group (`Count` in `Let Rec Ints = Array(Count) and Count = Int`), is an `int64_t`.
- **Mutually recursive types:** Each member of a group (`Let Rec A = ... and B = ...`, a `QRecGroupType`) is a
  recursive type like any other and follows the same rules: it is represented like its unfolding, and its
  canonical form, tag, and descriptor are those of the regular tree it stands for, so a member and a single
  recursive type with the same unfolding share one representation.
- **Canonical forms:** A type containing recursion stands for the regular tree of its unfoldings, which any number
  of types write differently: as a recursive type, as an unfolding written out (to any depth), or with a different
  period (`Rec(L) Option nil cons with head: Int tail: L end end` and the same type unrolled twice inside its
  `Rec`). Its tag (`type_tag`, the self-hosted `layout.typeTag`), descriptor (`descriptor_form`,
  `staticdata.descriptorForm`), and type digests are computed from its
  canonical form (`canonical_type` in `types/canonical.py`, `canonical.canonicalType` in the self-hosted compiler): the
  graph of its nodes is minimized by partition refinement
  (as the dynamic type table is, §11), and the minimal graph is written back as a type whose recursion variables
  have reserved ids and bind the targets of the back edges of a depth-first walk. Nodes are tuples (with or without
  type components), records, variants, options, arrays, `var` and `out` types, function types (polymorphic or
  not), exception and auto types, type operators and applications of abstract ones, type variables and abstract
  and path types (with their kinds), and the kinds `TYPE`, `<: T`, and `ALL(X::K) K'`. Where every cycle passes through a tuple, record, variant, or
  option, the walk goes through those only, so that each recursive type unfolds to one; otherwise (a cycle through
  function types alone) it goes through every node. One back-edge target gives a `Rec`, several a `RecGroup` with
  the walk's root first. Types are hash-consed, so the canonical form of a type in canonical form is that type.
- **Binders:** Type parameters are compared up to renaming, even under recursion (`Rec(F) All(A::TYPE a: A f: F) A`
  unrolled with a differently named parameter is the same type). A node binding parameters (a polymorphic
  function type, an auto type, a tuple with type components, a type operator, an operator kind) is a node like
  any other, and an occurrence of a
  parameter is a node with a scope edge to its binder, which refinement follows; a type object means different
  things under different binders, so nodes are keyed by the object and the binder nodes its free variables refer
  to. The minimal graph is written back with parameters numbered by the number of enclosing ones (reserved ids, so
  that no binder captures another's occurrences) and each occurrence naming the nearest enclosing binder of its
  binder's class. Merging binders could in principle mix up scopes, so a canonical form is used only if
  `is_type_equal` finds it equal to the type it stands for; otherwise the type is named as written (as before
  binders were compared), and the compiler prints an internal warning asking for a report. With
  `QUEST_CHECK_CANONICAL=1`, which `run_tests.py` and the unit tests always set, such a failure, or a canonical
  form that is not a fixed point, is an error instead.
- **Struct tags:** The tag of a recursive type is that of its unfolding, except when the unfolding's tag is built
  from its parts' tags (a tuple, record, variant, option, array, `var`, `out`, or auto type), which would make it
  contain itself. Then it is built from its body with each recursion variable replaced by a placeholder numbered
  by nesting depth (`Rec0_QOption_nil_cons_QTuple_Int_Self0` for
  `Rec(L) Option nil cons with head: Int tail: L end end`), so that it is finite and the same for alpha-equivalent
  types. Canonical forms make it the same for all equal types; tuple and record field names are part of a node's
  shape, so types differing only in field names (which tags otherwise ignore) may get different tags when they
  contain recursion.
- **Leaves:** External types and kind variables, which contain no types, are leaves of the graph, compared by
  identity; every other type and kind is a node, so equal types get one canonical form wherever they differ.

---

### 5.8. Proxies (Views of Tuples and Options)
A tuple or option upcast to a supertype at which some component changes view (a record at a supertype, whose offset
table differs; a variant or option whose cases the supertype numbers differently; a nested tuple or option that
changes view; a closure whose C signature changes) is not copied, so that it stays the same object (`is`) and shares
its `var` components. The upcast value is a *proxy*: a pointer to an immutable `QProxy`, with `QUEST_PROXY_TAG` (1)
set in its low bit, holding the original object (never itself a proxy), the descriptor of the type the original's
components are stored at, the descriptor of the type the proxy is used at, and for an option a map from the stored
type's tags to the view's (by case name):
```c
typedef struct QProxy {
    const void            *orig;
    const QTypeDescriptor *stored;
    const QTypeDescriptor *view;
    const int64_t         *tags;    /* an option's */
    QVal                  *cache;   /* immutable elements read so far, converted */
    uint8_t               *cached;
} QProxy;
```
- **Which values may be proxies:** a value of a tuple type one of whose components may change view (a record,
  variant, auto value, type variable, abstract type, function whose signature mentions one, or a tuple or option that
  may be a proxy), or may hold a proxy (any tuple, or an option with a payload: a value of its subtype there may be a
  proxy, and must be converted when the container is upcast to a type at which it never is), or of an option type
  with two or more cases or such a payload component (`may_be_proxied` in `repr/layout.py`, `layout.mayBeProxied` in the
  self-hosted compiler). No value of any other
  type is a proxy: an upcast to such a type unwraps one (`quest_unproxy`; its original serves, as no component of the
  type changes view), and `quest_convert` copies rather than proxies a value whose target type cannot be proxied
  otherwise (the runtime decides with the same rule on descriptors, `quest_may_be_proxied`, conservatively).
- **Making one:** an upcast that changes a component's view is a `view` plan, `quest_make_proxy(v, from, to)`
  (through `quest_convert`); so is a conversion at a polymorphic call over a bounded type parameter (`runtime` plans).
  Upcasting a proxy makes a new proxy of its original (proxies never chain), and viewing it at the original's type
  gives back the original. An upcast that changes no component's view is a cast. A container whose layout agrees with
  the target's is still proxied when a component, at any depth through tuples and options, goes from a type that may
  be proxied to one that may not (`quest_proxies_agree`; statically, such a component's `unproxy` plan is a view
  change), so that the component is converted, and unwrapped, when it is read; a variant's payload is converted at the
  upcast (a variant is a value).
- **Reading:** code reading a component of a value that may be a proxy checks the tag (the represent pass decides
  each read's access, docs/ir.md §8.3, and the printer prints it). Through a proxy, component `i`
  is read from the original and converted from its stored type to the view's (`quest_proxy_element`; for an option,
  `quest_proxy_tag` and `quest_proxy_option_element`): a record by the offset-table map, a variant by its tags, a
  nested tuple or option by a proxy, a closure by its type's adapter. Immutable components, once converted, are kept in
  the proxy, so a closure is adapted once per proxy. A component that cannot change view is read from the original's
  slot as it is (every slot is a word, at the same offset in both structs), as is any component of a tuple or option
  the code made itself.
- **Writing:** a `var` component (whose type is invariant) is written into the original (`quest_proxy_store`), and its
  address is the original's slot (`quest_proxy_slot`).
- **Seeing through:** `is` and `quest_val_is` compare originals, as `quest_identity_hash` hashes them; printing,
  `quest_convert`, and dynamic serialization read components through proxies (`quest_tuple_element`,
  `quest_option_tag`, `quest_option_element`), and serialization shares a proxy as its original.
- **Collection:** a tagged pointer points into its proxy's allocation, which the collector keeps alive, since it
  recognizes interior pointers (through its start bits).

## 6. Closures and Calling Convention

In Quest, functions are first-class values and can capture lexical bindings:

### 6.1. Closure Representation (`QClosure`)
A closure is one object: its first word is a C function pointer, and the words after it are the closure's own, the
descriptors it supplies and the variables it captured (§6.3). `QClosure` is that first word, all that code outside the
unit that made the closure reads:
```c
typedef struct QClosure {
    void *fn;   /* C function pointer */
} QClosure;

static_assert(sizeof(QClosure) == 8, qclosure_must_be_8_bytes);
```
A function value is a `QClosure *`, whatever its closure holds after `fn`; `is` compares the pointers.

### 6.2. Function Signatures and Calling Conventions
1. **Closed IR Functions:** Every Quest function is lifted by closure conversion (`ir/closure.py`,
   `questlang/ir/closure` in the self-hosted compiler) to a
   module-scope C function `qf_<name>` with a leading `void *_raw_env` parameter, the closure it was called
   through:
   ```c
   static QInt qf_square(void *_raw_env, QInt qv_x) {
       (void)_raw_env;
       return qv_x * qv_x;
   }
   ```
   Such a function, and all code a closure points to (thunks, the runtime's operator trampolines), takes and
   returns a `Bool` or a `Char` as a word (`QBoolSlot`, `QCharSlot`), zero extended, which its prologue narrows to a
   local of its own type (`QBool qv_b = (QBool)qv_b_word;`), and every call of it, directly or through a closure
   (`closureFnPtrType`), passes one so. So a closure made where a parameter is a `Bool` is called alike where it is
   a `QVal` (§5.1). Exported wrappers (3, below) keep C's `bool` and `QChar`. A call through a closure passes a
   `Real` as its bits in a `QVal` word, in a general register, and reads a `Real` result back from one
   (`types.closureCType`, `closureArg`, `closureResult`): a function or thunk that takes or returns a `Real` keeps
   its native signature, for direct calls, and has an entry of the closure convention, `<code>_entry`, which its
   closures point to:
   ```c
   static Q_UNUSED QVal qf_half_entry(void *_raw_env, QVal qe_a0) {
       return (QVal){ .r = qf_half(_raw_env, qe_a0.r) };
   }
   static Q_UNUSED QClosure qf_half_closure = { (void *)qf_half_entry };
   ```
   The runtime's operator trampolines over `Real`s (`{++}`, `{<<}`) take and return `QVal`s so. Code a closure
   points to returns `Q_OK_VAL` for an `Ok`, as a `QVal`, so that a closure returning an `Ok` is called alike where
   its result is a `QVal`. A function keeps the word the last call of such code returned (`qv_ok_word`) and returns
   it, so that clang, duplicating the return into the blocks before it, makes a call in tail position a tail call;
   one with a `try`, whose `setjmp` would leave the word indeterminate, returns `Q_OK_VAL` itself.
2. **Non-Capturing Functions:** For functions that capture no variables (`captures` is empty), the C printer emits a
   static singleton closure alongside the function:
   ```c
   static QClosure qf_square_closure = { (void *)qf_square };
   ```
   Direct calls invoke `qf_square(NULL, ...)` directly; referencing `square` as a first-class value uses
   `(&qf_square_closure)` without allocating.
3. **Exported Module Functions:** For each exported function of a module `mod`, a non-static wrapper
   `RetType qv_<mod>_<fn>(<descriptors>, <params>)` without an environment parameter is emitted at C file scope so
   other compilation units can call it directly via `extern` declarations ([modules.md](modules.md) §8.2).
   A standard library module's function that the module defines as an external C function, monomorphic, of value
   parameters only, and of scalar and external types, is called by the self-hosted compiler's importers as that C
   function itself (`quest_word_xor_bits(a, b)` for `word.xorBits(a b)`), so the C compiler can inline it. The
   compiler has these functions, and the library's external types, built in: `tools/externals` generates
   `questlang/repr/externals.mod.quest` from `lib/`, a test checks that it is current, and the ABI corpus records
   it, so a change to it needs a new ABI version. Compiling an importer never reads a module's source: the table
   applies only to imports that resolve to `lib/`'s modules (the lowering marks them, `libModulePath` in
   `questlang/modules/paths`), so a program's own module of the same name is called through its wrapper. The call
   stays an ordinary call of the member until the C printer, which names the C function in place of the wrapper
   (`libraryExternal` in `questlang/codegen/c/printer`) when the wrapper has its signature: when the importer holds
   no parameter or result as a `QVal`. A module's external type is that type in the types of the module's
   values as an importer has them, so `process.T` and `value.T` are no bar; the bootstrap compiler's importers hold
   such a type as a `QVal` and call the wrapper.
   The word module's primitives are `static inline` in `runtime/quest_runtime.h`, so such a call
   compiles to its operator. The SSA's builder makes the same calls their instructions ([ssa.md](ssa.md) §4).
4. **Indirect Call Site:**
   ```c
   ((RetType (*)(void *, ParamTypes...))(c_func->fn))((void *)c_func, args...);
   ```
   A direct call of a known closure passes it the same way, `qf_add_x((void *)c_func, args...)`, or `NULL` when it
   captures nothing.

### 6.3. Flat Closures
A capturing closure is a struct of its own, the code pointer first, then the descriptors of the type arguments it
supplies, then the captured variables:
```c
struct QClosure_qf_add_x {
    void *fn;
    QInt c0;
    QReal c1;
};
```
Creating a capturing closure (`make_closure`) allocates one `struct QClosure_qf_<name>` with `quest_alloc` (its
layout `quest_layout_closure_qf_<name>`, whose first word is a scalar, since code is never in the heap), stores `fn`
and the fields, and is that closure. The function's prologue casts `_raw_env` to the struct and reads its captures
(`env->c0`). A closure of a `let rec` group capturing a member of the group is made first and the capture stored after
the group's body, with a barrier. Each unit lays its closures out as it likes (the SSA builder a word a part, C with
its own padding), since another unit reads only `fn`.

Two closures the compilers make have the runtime's types:

- **An adapt plan's** (§3.1's adaptation thunks): `QAdaptClosure { fn, orig }`, layout `quest_layout_adapt_closure`;
  the thunk reads `orig`, the closure it adapts, from its first parameter. The bootstrap gives a known function's
  adapter a static `QAdaptClosure` instead, whose thunk calls the function's closure itself (for an imported member,
  read from its module's record, with `orig` null).
- **A run-time adapter's** (`quest_adapt_<tag>`, §6.4): `QFunAdapterClosure { fn, orig, from, to, direct }`, layout
  `quest_layout_adapter_closure`.

### 6.4. Polymorphic Functions and Runtime Type Descriptors (`QTypeDescriptor`)
While monomorphic functions pass values directly, polymorphic functions (`All(A::K) ...`) require **Intensional Type Analysis (ITA)** (see `docs/type-system.md` §6.11.1) to support Cardelli's `Dynamic` operations (`dynamic.new`, `dynamic.be`) and first-class abstraction barriers without restricting generic wrappers.

#### 1. The Uniform Quantifier Rule
> **Rule:** Every universal type quantifier `(A::K)` in a function or method signature compiles to a preceding `const QTypeDescriptor *descriptor_<A>` parameter in C.

- Direct polymorphic function:
  ```quest
  let id(A::TYPE x:A): A = x
  ```
  Compiles to C:
  ```c
  static QVal qv_id(const QTypeDescriptor *descriptor_A, QVal qv_x) {
      (void)descriptor_A;
      return qv_x;
  }
  ```
- Polymorphic closure signature:
  ```c
  RetType (*fn)(void *env, const QTypeDescriptor *descriptor_A, ..., ParamTypes...);
  ```
- Higher-Order Quantifier Subtyping:
  Because every quantifier corresponds to exactly one pointer parameter `const QTypeDescriptor *` in C regardless of its subkinding bound (`TYPE` vs `POWER(Point)`), a general polymorphic function $\text{All}(A::\text{TYPE}) (A \to \text{Ok})$ has the exact same C signature and calling convention as a bounded function $\text{All}(A <: \text{Point}) (A \to \text{Ok})$, requiring zero adaptation thunks.
- Existential Packages (Weak Sums):
  In static compilation, type formal components `X::K` are erased from runtime tuple structs (`struct QTuple`),
  allocating only for value fields. Path-types `p.X` resolve to `QVal` (if unbounded) or to the native C type of
  `K`'s bound (if `K = POWER(T)`).

#### 2. Types of Polymorphic Instantiation Call Sites
In Cardelli's formal terminology (*Typeful Programming* §3 & §5), applying a polymorphic value to a type argument is
**polymorphic instantiation** (or **type application**):
1. **Closed / Ground Type Instantiation** (*static monomorphic instantiation* in C++/Rust):
   The type argument is a closed ground type (`Int`, `String`). The compiler passes the static global descriptor
   directly: `qf_id(NULL, &quest_type_Int, (QVal){.i = 42LL});`.
2. **Type Variable Instantiation / Forwarding** (*generic call forwarding* in modern generic languages):
   Inside a polymorphic function with a bound type variable in scope, the type parameter is forwarded as the runtime
   descriptor: inside `foo(X::TYPE x:X)` calling `id(:X x)`: `qf_id(NULL, descriptor_X, l_x);`.
3. **Compound Type Instantiation:**
   When the type argument is a compound type (`Array(Int)`, `Tuple x: X end`):
   - Closed compounds use their statically initialized descriptor (`&quest_type_array_<digest>`).
   - Open compounds, which mention type parameters in scope, use their template, instantiated at run time with the
     parameters' descriptors (§6.4.5):
     `quest_instantiate_descriptor(&quest_type_QTuple_QVal_<digest>, 1, ...)`

#### 3. Call-Site Specialization for Unbounded Quantifiers (`A::TYPE`)
While the uniform quantifier rule guarantees modular separate compilation with uniform 8-byte `QVal` representations,
unbounded generic functions called with 16-byte record fat pointers (`QRecordVal`) or 16-byte unboxed variants
(`QVariantVal`) undergo **Selective Call-Site Specialization**:
- **Selective Trigger**: Specialization is only synthesized when at least one concrete type argument involves a
  `Record`, `Variant`, or aggregate containing them, or when the function has a `var` or `out` parameter, or a tuple
  parameter or result, over its type parameters (`should_specialize`, the self-hosted `specialize.shouldSpecialize`).
  Such a tuple's generic layout agrees with the
  native one in memory, but a closure among its components may have another C signature, so the generic function
  converts it at every call (`generic_closures` runs 2.5 times as fast specialized); the tuple is recognized by its
  shape, however its type is written (`Box(A)` for `Let Box = Fun(A::TYPE) Tuple x: A end`, at a cost of 0.1% more
  C over the test programs). Other calls with standard 8-byte types (`Int`, `Bool`, `String`) continue executing via
  the canonical uniform `QVal` implementation without code bloat.
  A function defined as an external C function (`let new(A::TYPE a: A): T = external "quest_value_new"`) is never
  specialized: the C function takes its type parameters' values as `QVal` words, so the call converts to them.
- **IR Cloning & Type Substitution**: When the specialize pass (`ir/specialize.py`, [ir.md](ir.md) §8.1) meets a call
  `f(:Point p)` of a function the unit defines, it clones the function with the type parameter `A` (the quantifier
  of the function's own type, which its parameters and body refer to) substituted by `Point`, in the same `funs`
  statement as the original (a module's clone is also its member `<name>_spec<n>`). The clone's local functions are
  clones too, closure-converted like the originals.
- **Specialized Callees**: Calls are matched to their callees by the callee's variable (never by name), so a local
  function, parameter, or tuple of the same name is a different function. Local polymorphic functions are
  specialized like top-level and module ones; a call through a first-class value is not specialized, and runs the
  generic function.
- **Unboxed Register Passing**: Inside the specialized clone, parameters, locals, and return values of type `A` use
  the concrete `QRecordVal` or `QVariantVal` representation directly in register pairs `(x0, x1)` rather than boxing
  them into `QVal` across the call boundary, while aggregate slots (`Tuple item: Point end`) use their typed 1-word
  slot representation (`QRecordVal *`).
- **First-Class Fallback**: The canonical boxed (`QVal`) version of any generic function is always emitted to serve
  indirect closure calls and first-class function values. Calls of it convert tuples and options over the type
  parameters between native and generic layouts (§5.1, Polymorphic Calls).
- **Open Type Arguments**: A call whose type arguments mention the caller's own type parameters
  (`pack(:Array(Tuple v: A end) ...)` inside a function of `A`) is not specialized, since the clone would have no
  descriptor for `A`; the caller's own specializations specialize such calls in turn.
- **Inlining** (the self-hosted compiler): a polymorphic function inlined at closed type arguments has them
  substituted, so no call, descriptor, or layout conversion is left ([ir.md](ir.md) §8.6).

#### 4. Descriptor Structure and Memory Management
Every type descriptor is an instance of `QTypeDescriptor`:
```c
typedef enum QTypeKind {
    QTYPE_KIND_INT, QTYPE_KIND_REAL, QTYPE_KIND_BOOL, QTYPE_KIND_CHAR,
    QTYPE_KIND_STRING, QTYPE_KIND_OK, QTYPE_KIND_TUPLE, QTYPE_KIND_RECORD,
    QTYPE_KIND_VARIANT, QTYPE_KIND_OPTION, QTYPE_KIND_ARRAY, QTYPE_KIND_FUN,
    QTYPE_KIND_AUTO, QTYPE_KIND_EXCEPTION,
    QTYPE_KIND_OPAQUE,     /* Nominal abstract types and existential package witnesses */
    QTYPE_KIND_BOUND_VAR,  /* A type parameter of an enclosing polymorphic function type */
    QTYPE_KIND_HOLE,       /* A type parameter of generic code in a descriptor template (§6.4.5) */
    QTYPE_KIND_STORED      /* A type stored as generic code stores a type parameter (§6.4.5) */
} QTypeKind;

struct QTypeDescriptor {
    QTypeKind   kind;
    const char *name;
    size_t      size;
    size_t      alignment;
    bool      (*is_subtype)(const QTypeDescriptor *sub, const QTypeDescriptor *super_type);
    const void *extra;
};
```

##### Compound Descriptor Payloads (`.extra`)
- **Records (`QRecordTypeDescriptor`):** Holds `size_t field_count` and an array of `QRecordFieldDescriptor`
  (`name`, `type`, `offset`, `is_var`). Fields are canonically ordered alphabetically by field name so that index $i$
  corresponds directly to the field's position in `QRecordVal.dict`.
- **Tuples (`QTupleTypeDescriptor`):** Holds `size_t element_count` and an array of `QTupleElementDescriptor`
  (`name`, `type`, `offset`), preceded by the tuple type's type components (`Let A = Int`, or an existential's
  `A::TYPE`), which have no slots: `component_count` and an array of `QTupleTypeComponentDescriptor` (`position`, the
  number of value elements before it, and `text`, as echo writes it, `Let A = Int` or `<Hidden>::TYPE`). Only echo
  reads them. Descriptors are shared by types equal but for alias names, so echo writes a type whose type components
  (or whose parts' components) would print differently with alias names by a descriptor of its own, a copy laid out
  the same (`quest_type_<tag>_echo_<digest>`, `echo_descriptor_form`, the self-hosted `staticdata.echoDescriptorForm`).
  A recursive type is unfolded for echo, through
  its alias if it has one, as the interpreter unfolds it; its recursive occurrences refer back to its own echo-only
  descriptor, which they share a digest with. Descriptors the runtime makes have none.
- **Variants & Options (`QVariantTypeDescriptor`):** Holds `size_t case_count` and an array of `QVariantCaseDescriptor`
  (`name`, `payload_type`, `tag_index`, `is_var`).
- **Arrays (`QArrayTypeDescriptor`):** Holds `const QTypeDescriptor *element_type`.
- **Functions (`QFunTypeDescriptor`):** Holds `size_t param_count`, `QFunParamDescriptor *params`,
  `const QTypeDescriptor *result_type`, `QFunAdapter adapt`, and `QFunInvoker invoke`. Each monomorphic function type has its own descriptor
  (`quest_type_fun_<digest>`, a digest of the type's text, since all closures share the C tag `QClosure`); `adapt`
  points to the compiled `quest_adapt_fun_<digest>`, which wraps a closure of a subtype in a thunk with this type's C
  signature that converts arguments and result by descriptor with `quest_convert`. `quest_convert` uses it for
  function values, so `dynamic.be`, `inspect`, and reads of function fields stored at a subtype adapt closures at run
  time. The thunk calls the closure through its own C signature when the closure has it
  (`quest_fun_signature_equivalent`, recorded in the adapter's closure as `direct`), as closures of types related
  by subtyping do; otherwise (one of the two types is laid out generically, §6.4.5) it calls it through the invoker
  of the closure's type, `quest_invoke_fun_<digest>`, which takes the type parameters' descriptors and the arguments
  in their `QVal` forms, calls the closure with that type's C signature, and returns the result's `QVal` form. A
  `var` or `out` argument whose parameter descriptors differ between the two types is passed as a temporary of one
  word, converted in from the location (an `out` argument's pointer starts null) and back into it after the call (an
  `out` argument's only if the closure assigned it): on the direct path one of a type that may be laid out as a
  subtype's (`mayBeStoredAsSubtype`), in the location's own representation; on the uniform path every one, as a
  `QVal` holding its `QVal` form, which the invoker reads as a cell of its own type (a cell's value starts at the
  word's first byte). Where the two descriptors are one, the location is passed as it is, so that the closure's
  writes reach it as they are made, even if it then raises. Every cell is a word, native code's `Bool` or `Char`
  cell as generic code's `QVal` (§6.5), so the cells of a `var` or `out` parameter are held alike on the direct
  path. Runtime subtyping of function
  types is contravariant in value parameters, invariant in `var` parameters, and covariant in `out` parameters and
  the result. Polymorphic function types (`All(A::TYPE x: A) A`) are described the
  same way, plus `quantifier_count` and `quantifier_bounds`: their type parameters are passed as descriptors before the
  values (and adapters pass them through), and within the parameter and result types a type parameter is described
  by `quest_type_bound_vars[i]` (kind `QTYPE_KIND_BOUND_VAR`), where `i` is its de Bruijn index. So types differing
  only in the names of their type or value parameters have equal descriptors (`canonical_fun_type`), and their
  subtyping is the type checkers' (Cardelli's [TIncl Π]): bounds are compared contravariantly, and the parameter and
  result types as above under the type parameters, where a type parameter is a subtype of its bound (the supertype's,
  as the checkers make both quantifiers one fresh variable with it). `quest_is_subtype` keeps a scope of binders per
  side, so that a bound, described under fewer binders, is compared with a type under more. As in full F<: this is
  undecidable; like the checkers, a proof may compare only so many polymorphic function types (20, the checkers' fuel
  over their cost of a quantifier comparison) and otherwise fails.
- **Exceptions (`QExceptionTypeDescriptor`):** Holds `payload_type`; subtyping is invariant in it.

##### Choosing a Descriptor (`descriptor_form`)
Every type the program describes gets its own descriptor, chosen by `descriptor_form` (`codegen/c/types.py`;
`descriptorForm` in the self-hosted `repr/staticdata`), which
both descriptor references (`c_type_descriptor`) and descriptor emission use. A type parameter in scope is described
by the descriptor passed for it. Tags of compound types include a digest of the type's text, because C tags conflate
types with the same representation. Recursive types (`Rec(X) ...`, recursive type operator applications) are
described by their unfoldings, which refer back to them, so their descriptors are cyclic; the emitter defines any
struct that such an unfolding names. Applications of abstract type operators (`list.T(Int)`), type operators passed
for higher-kinded type parameters, and abstract types of package values (`t.A`, distinguished by binding) are opaque,
compared by name; an application is named by its operator and also carries its arguments' descriptors
(`QOpaqueTypeDescriptor`), which must be equal types, so that a template can instantiate them. A type that mentions
type parameters in scope is described by a template (§6.4.5). Inside the module that implements an abstract type, the type is its representation, so a value
given a run-time type there carries the representation's descriptor, which does not match the abstract type's
name outside. A type with no descriptor (such as a type metavariable) is a compile-time error rather than a
descriptor that matches the wrong values.

##### Static Compilation (.rodata) vs. Runtime Synthesis
- **Closed Types in Code:** For each static descriptor the code uses (the unit's static data, which the describe
  pass lists, ir.md §8.4) and those of its parts, the printer emits a `static const` descriptor struct in `.rodata`
  with the `Q_UNUSED` attribute. Forward declarations ensure that self-referential or
  mutually recursive types can cross-reference descriptor addresses as compile-time address constants.
- **Descriptors made at run time:** for the runtime's own tests (`tests/python`), the C runtime has constructors
  (`quest_make_record_descriptor`, `quest_make_variant_descriptor`, `quest_make_fun_descriptor`,
  `quest_make_array_descriptor`, `quest_make_opaque_descriptor`), each of which makes a
  new descriptor. Nothing interns descriptors: two of the same type are equal as `quest_is_subtype` compares them.
  Compiled code does not call these.
- **Opaque Types (`QTYPE_KIND_OPAQUE`):** Represent nominal abstract types (`T::TYPE` in an interface or existential
  package). Subtyping checks compare pointers or canonical nominal names to preserve module encapsulation barriers.
  A module's abstract type is named by its global name, the module's canonical path and the type's name
  (`geo/coord.P`), so same-named modules in different directories have different types. Each module registers
  its abstract types' representations when it is initialized (`quest_register_abstract_type`; an abstract type
  operator's as a template whose holes are its parameters), which `dynamic.extern` and `dynamic.intern` use
  ([dynamic.md](dynamic.md) §3.5). `word.T`, the external type `uint64_t`, is `quest_type_Word`.
  A module's abstract type with a bound (`T::POWER(B)`) is held outside the module as a value of `B`, viewed at
  `B`: it is described by a stored descriptor (`QTYPE_KIND_STORED`) of its opaque type in `B`'s representation,
  and the module's exported functions and values convert between that view and the module's own type at its
  boundary (`quest_convert`).
- **Manifest Types (`Def T = ...`):** Pure compile-time aliases, completely erased at runtime with no separate
  descriptors.

##### Subtyping Verification (`quest_is_subtype`)
Subtyping checks are unified under `quest_is_subtype(sub, super_type)`:
- **Identity & Base Types:** Exact descriptor pointer match or matching primitive kind.
- **Tuples:** Prefix subtyping ($N_{\text{sub}} \ge N_{\text{super}}$ with covariant element types); `Tuple end` is
  thus a supertype of every tuple, and only of tuples.
- **Records:** Width subtyping ($S \subseteq R$ where every supertype field is present in the subtype), permutation
  subtyping (field order is irrelevant), depth subtyping on immutable fields ($T_{\text{sub}} <: T_{\text{super}}$),
  and invariance on mutable `var` fields ($T_{\text{sub}} \equiv T_{\text{super}}$).
- **Variants:** Case inclusion ($R_{\text{sub}} \subseteq R_{\text{super}}$) with covariant immutable payload types
  and invariant mutable payload types.
- **Coinduction:** Cyclic type comparisons are tracked via an active subtyping trail (`quest_subtyping_trail`) to
  prevent infinite recursion on recursive records or variants.

##### Dynamic Value Adaptation (`dynamic.be` and `inspect`)
When extracting a value from a dynamic package (`dynamic.be[:T](d)` or `inspect d when T with x then ...`):
1. The runtime checks `quest_is_subtype(d->type_desc, target_desc)`. If not a subtype, `dynamic.be` raises
   `dynamic.error` (or `inspect` falls through to the next branch or `else`).
2. If exact descriptor match, the payload is returned unchanged.
3. If structural subtyping holds:
   - **Record View (`quest_record_view`):** Keeps the payload and takes the offset table for (target type, the
     payload's layout) from the offset table map (§5.2), so a record packaged as a view of a larger record is read
     correctly. (Records nested in the payload keep their own tables.)
   - **Variant Adaptation (`quest_variant_adapt`):** Dynamically remaps the variant tag using a synthesized tag map
     from source branch names to target branch tag indices, and adapts the payload if needed. Memoized in an adapter
     cache.

#### 5. Types Used at Run Time Inside Generic Code (Descriptor Templates)
Inside a polymorphic function, a type that mentions the function's type parameters, such as `Tuple fst: A snd: Int
end`, is laid out generically, independently of `A`'s type argument: an `A` component is a `QVal` (or for
`A <: B`, the type argument's own value in the representation of `B`), and a closure of type `Fun(:A): String` takes a
`QVal`. The same type at
a particular `A`, say `Tuple fst: Real snd: Int end` or `Fun(:Car): String`, is laid out natively (a `QReal`
component, a closure taking a 16-byte `QRecordVal`). Such types reach run time as the type components of auto values,
in `inspect` `when` clauses, as type arguments of `dynamic.new` and `dynamic.be`, and as any type argument a generic
function passes on ([type-system.md](type-system.md) §6.12).

- **Templates:** the describe pass (`ir/describe.py`, ir.md §8.4) describes such a type by a template: the type with
  each type parameter in scope replaced by a hole (`hole_var`, a reserved type variable `?i` keeping the parameter's
  bound), an `instantiate` operand with the parameters' descriptors. The printer emits the template as a static
  descriptor whose holes are `QTYPE_KIND_HOLE` descriptors (`QHoleDescriptor`: the hole's index and, for a bounded
  parameter, the bound's descriptor as `storage`), declared ahead of the function definitions with the structs and
  function type adapters it needs. The code passes the template and the parameters' descriptors to
  `quest_instantiate_descriptor(template, n, args)`, which copies the template's nodes that reach a hole (templates
  may be cyclic), naming each copy from the template node's name with its holes replaced by the arguments' names, cut
  off at 80 characters as static descriptors' names are (`short_type_name`, the self-hosted `dump.shortTypeName`), so
  that an auto value made by generic
  code prints its witness at its type arguments as the interpreter does, and memoizes the result by template and
  arguments.
- **Stored types:** In an instance, each hole becomes a `QTYPE_KIND_STORED` descriptor (`QStoredDescriptor`) of its
  type argument: a value of that type stored as generic code stores a type parameter, as its `QVal` form, or, when
  `storage` is set, as its own value in the representation of the bound (a module's abstract type's stored
  descriptor is `viewed` at its bound instead). The instance keeps the template's
  offsets, sizes, adapters, and invokers, so it describes both the value's type and the layout it is in. Subtyping
  (`quest_is_subtype`) looks through stored types; every slot is a word whatever its type (§5.1, Slots).
- **Layout equivalence:** `quest_layout_equivalent(a, b)` tells whether values laid out as `a` describes can be used
  as `b` describes, for two descriptors of the same type. A stored `QVal` and a native value agree in a slot always
  (every slot holds a value's `QVal` form, §5.1), in the cell a `var` or `out` parameter points to for scalars,
  pointers, records, and variants (a cell holds a record or variant boxed, and a `Bool` or `Char` in a word, as a slot
  does), and in function parameters and results (registers) only for integers and pointers. A value stored as a
  bounded type parameter agrees with its type argument's own value (whose representation is the bound's); a module's
  abstract type's, viewed at its bound, agrees only with the bound's own layout. Aggregates agree when
  their components do, records when their views' field types do. Recursive descriptors are compared coinductively.
  The compiler makes the same judgement statically for a type laid out by generic code and its instance at known
  type arguments (`generic_layout_agrees` in `repr/generic_layout.py`, `genericLayout.genericLayoutAgrees` in the
  self-hosted compiler), conservatively: when it cannot tell, the value
  is left to `quest_convert`, which returns it unchanged if the layouts agree after all.
- **Conversion:** `quest_convert(v, from, to)` converts a value between layouts as well as between a subtype and a
  supertype. A value whose layout already suits `to` is returned as it is (so tuples keep their identity and `var`
  components their sharing); otherwise tuples and options are viewed through proxies of the originals (§5.8; copied,
  where `to` cannot be proxied), auto payloads are copied with converted components, records are re-viewed from their
  own layout, and closures are wrapped by `to`'s adapter, which calls them through `from`'s invoker. Arrays, exceptions,
  and tuples with `var` components that would have to be copied cannot be without losing updates: converting one whose
  layout differs is a fatal run-time error (`quest_layout_conversion_error`). At a polymorphic call, where both layouts
  are known, the compiler reports it instead (§5.1, Polymorphic Calls). Only closures whose C signatures change (in an
  array of closures returning a `Bool`, say), and a module's abstract types, make such layouts differ.
- **Where values are converted:** where a value is used at a particular type: an `inspect` branch converts the
  components (§8.1), `dynamic.be` converts its result, and record field reads convert fields stored differently
  (§5.2). Values are never converted when made: `auto :Tuple fst: A snd: Int end with ... end` stores its components
  as generic code laid them out, under the instance's descriptor.
- **Serialization:** `dynamic.extern` reads stored types as stored and writes them at their own types.

### 6.5. Mutable Reference Parameters (`out` and `var`) and `@` Lvalues

Following Cardelli's *Typeful Programming* (§4.8), Quest supports passing mutable memory locations to functions via
`var` (read-write) and `out` (write-only) parameters:

#### 1. Native C Representation (`T *`)
- Parameters declared as `var p: T` or `out p: T` compile directly to native C pointers `T *qv_p`, of `T`'s
  location representation: a record or variant boxed, and a `Bool` or `Char` a word (`QBoolSlot *`, `QCharSlot *`),
  as a slot holds them, so that a slot's address is a location and generic code's `QVal` cell agrees with a native
  one. A mutable `Bool` or `Char` variable, whose address may be passed, is held as that word too
  (`layout.shapeLocationCType`, `varCType`; the SSA builder's `locationParts` and `heldParts`).
- In the function body, writes to `qv_p` dereference the pointer (`*qv_p = val;`).
- Reads from `var` parameters dereference the pointer (`*qv_p`).
- Direct reads from `out` parameters are strictly rejected at compile time (strict write-only enforcement).
- When a function takes polymorphic parameters (`var p: A`), the unspecialized signature uses `QVal *qv_p`.

#### 2. Polymorphic `out` and `var` Parameters: Two-Tier Invocation Model
When calling a generic function with polymorphic reference parameters (e.g. `assignPoly(:A @x val)` where `x: T`).
A location holding a record or variant holds it boxed (§5.1, Slots), as the generic parameter's `QVal` does, so its
address is passed as it is (cast to `QVal *`); so is any location whose representation agrees with a `QVal` cell (an
`Int`, a `Real`, a pointer). The tiers below concern the others:
- **Tier 1 (Direct Call Specialization):** Within the same compilation unit, calls with concrete type arguments
  specialize the function (`ir/specialize.py`). The specialized function receives a direct native pointer `T *`, passing the address of
  the native memory location without any boxing or intermediate allocation.
- **Tier 2 (Shadow Cell Fallback Mode):** When calling an unspecialized polymorphic function (such as across separate
  compilation boundaries or through first-class generic closures):
  - The caller declares a shadow cell of the parameter's representation, a `QVal` (`ref_argument` in
    `ir/represent.py`, `represent.refArgument` in the self-hosted compiler).
  - **Copy-in (`var` only):** For `var` parameters, the caller converts the current native value into the shadow cell
    (a `box` plan). For `out` parameters, copy-in is skipped because the callee cannot read the parameter.
  - **Callee Invocation:** Callee receives the shadow cell's address (`QVal *`).
  - **Copy-out Writeback (`var` and `out`):** Immediately after the callee returns, the caller converts the shadow
    cell's value back (an `unbox` plan) and stores it into the location.
  - **Writeback Semantics:** In fallback mode, writes made by the callee are buffered in the shadow cell and committed
    to the target location only upon function return. If the target location is aliased by another reference or accessed
    by another thread during callee execution, in-flight mutations are not visible until the writeback executes.

#### 3. Call Sites and `@` Lvalue Expressions
- Call sites for `var` and `out` parameters strictly require explicit `@` lvalue references or temporary cells `var(e)`.
  Passing bare identifiers without `@` is rejected as a type error.
- Supported lvalue targets for `@`:
  - Variables: `@x` passes `&qv_x`.
  - Record fields: `@r.f` passes pointer to the field within the record heap buffer.
  - Array elements: `@a[i]` passes pointer to the element slot within the flat array buffer.
  - Tuple elements: `@t.1` passes pointer to the tuple component `&tup->_1`.
  - Nested chained paths: `@r.a.b` and `@a[i].f` evaluate prefix paths and take the address of the terminal mutable
    location.
  - Temporary cells: `var(e)` evaluates expression `e` into a stack cell and passes its address (`&_var_cell`).
- **Pointer Forwarding:** When forwarding an existing pointer parameter `y` to another callee expecting a reference
  (`g(@y)`), the compiler detects that `y` is already a pointer and passes `qv_y` directly without taking its
  address (`&`).

#### 4. Closure Capture Restrictions
To prevent dangling stack references and escaping pointers without requiring full static lifetime analysis or boxing
every variable into a heap cell:
- Capturing `out` or `var` parameters inside local closures is prohibited and rejected with a type error.
- Capturing local stack-allocated mutable variables (`let var x = ...` inside a function body) inside escaping closures
  is prohibited and rejected with a type error.
- Top-level module-level `var` variables are global module state and may be accessed from closures.

---

## 7. Exception Handling with `setjmp` and `longjmp`

Quest's `try...when...else` and `raise` are lowered using a global exception handler stack (global, not
thread-local, since Quest has no threads; `runtime/quest_runtime.h`):

```c
#include <setjmp.h>

typedef struct QException {
    const char *name;
} QException;

typedef struct QExceptionState {
    const QException      *exc;
    QVal                   payload;
    const char            *loc;           /* the raise site, "file:line:col", or NULL (docs/exceptions.md §3.3) */
    const QTrace          *trace;         /* frames captured at the raise, or NULL (docs/exceptions.md §5.4) */
    const QTypeDescriptor *payload_type;  /* a payload's type other than Ok, or NULL (docs/exceptions.md §2.1) */
    const char            *payload_text;  /* that type as the raise wrote it */
} QExceptionState;

typedef struct QExceptionHandler {
    struct QExceptionHandler   *prev;
    const QException *const    *catches;    /* what the handler catches (docs/exceptions.md §5.1): these, */
    int64_t                     n_catches;  /* n_catches of them, or Q_CATCH_ALL(_TRACED), or Q_CATCH_UNKNOWN */
    const void                 *resume;     /* NULL for a C handler; a native one's (docs/arm64.md §3.6): */
    void                       *sp;         /* where it resumes, with these stack */
    void                       *fp;         /* and frame pointers */
    jmp_buf                     env_jmp;    /* a C handler's */
} QExceptionHandler;

/* The exception handler chain, and the exception raised: globals, since
   Quest has no threads */
extern QExceptionHandler *quest_current_exception_handler;
extern QExceptionState    quest_current_exception;
```

A C try sets its handler's `resume` to `NULL` and its `env_jmp` with `Q_SETJMP`, and a raise jumps to it with
`Q_LONGJMP`, or resumes a native handler at its `resume` with its `sp` and `fp` (ABI 55): `_setjmp` and `_longjmp` on macOS and
the BSDs, where `setjmp` and `longjmp` save and restore the signal mask with a system call each, and `setjmp` and
`longjmp` elsewhere (glibc's save no mask). Nothing raises from a signal handler, so the mask need not be restored.

### 7.1. Generative Exception Values
Cardelli's Quest specification (§4.9) states:
> *"The `exception` construct generates a new unique exception value whenever it is evaluated..."*

Evaluating `exception name [: Type] end` invokes `quest_alloc_exception("name")`, returning a heap-allocated pointer `const QException *`. Because each allocation produces a distinct memory address, **pointer equality (`==`)** directly provides unique generative identity without requiring an integer exception ID.

Built-in exceptions (e.g. `quest_exc_int_error`, `quest_exc_real_error`, `quest_exc_arrayOp_error`, `quest_exc_string_error`, `quest_exc_variant_error`) are pre-allocated global `QException` singletons whose static addresses provide their immutable identity.

### 7.2. Raising an Exception (`raise E [with payload] end`)
A raise passes the site it is at, as a string literal the printer makes from the raise's source offset, and the
checked operations pass theirs to their failing branch (`quest_int_div_at(a, b, "f.quest:3:11")`). The runtime's own
primitives raise with no site (`quest_raise`, which passes NULL).
A raise first asks whether a handler will catch the exception (`quest_handlers_catch`, from what each handler
records it catches). If none will, the exception is uncaught: the runtime prints it, the site it was raised at, which
the driver reads, and the frames of the live stack (docs/exceptions.md §5), and exits. If one might (a handler whose
patterns are computed when it runs), the raise captures the frames first, in case the handler raises it again.
```c
void quest_reraise(QExceptionState state) {
    switch (quest_handlers_catch(quest_current_exception_handler, state.exc)) {
        case 0:   /* uncaught */
            fputs("Exception: ", stderr);
            quest_write_exception(stderr, &state);   /* the name, and the payload with its type */
            fputc('\n', stderr);
            quest_fail_with(state.loc, state.trace);   /* the site, the frames; exit(1) */
        case -1:  /* might be caught, and raised again */
            if (state.trace == NULL) state.trace = quest_capture_trace();
            break;
    }
    quest_current_exception = state;
    if (quest_current_exception_handler->resume != NULL) quest_resume_native(quest_current_exception_handler);
    Q_LONGJMP(quest_current_exception_handler->env_jmp, 1);
}

void quest_raise_at(const QException *exc, QVal payload, const char *loc) {
    quest_reraise((QExceptionState){ exc, payload, loc, NULL, NULL, NULL });
}

void quest_raise_typed_at(const QException *exc, QVal payload, const QTypeDescriptor *type, const char *text,
                          const char *loc) {
    quest_reraise((QExceptionState){ exc, payload, loc, NULL, type, text });
}
```

### 7.3. Try-Handler Block (`try ... when ... else ... end`)
```c
QExceptionHandler q_handler;
q_handler.prev = quest_current_exception_handler;
q_handler.resume = NULL;                               /* a C handler */
const QException *q_catches[] = { qv_Exc1, qv_Exc2 };  /* the patterns, computed before the try when they can be */
q_handler.catches = q_catches;
q_handler.n_catches = 2;                               /* or Q_CATCH_ALL with an else (Q_CATCH_ALL_TRACED if it */
                                                       /* names the exception), or Q_CATCH_UNKNOWN */
quest_current_exception_handler = &q_handler;

if (Q_SETJMP(q_handler.env_jmp) == 0) {
    /* Protected body evaluated into destination */
    ...
    quest_current_exception_handler = q_handler.prev; /* Pop handler on normal completion */
} else {
    /* Pop handler before executing catch block so nested raises propagate outwards */
    quest_current_exception_handler = q_handler.prev;
    QExceptionState q_caught = quest_current_exception;
    
    if (q_caught.exc == qv_Exc1) {
        /* If branch has binder: bind q_caught.payload */
        /* Evaluate branch body into destination */
    } else if (q_caught.exc == qv_Exc2) {
        /* Handle branch 2 */
    } else {
        /* Else clause, or raise again, from the original site, if no when matches */
        quest_reraise(q_caught);
    }
}
```

A local that is modified between `setjmp` and `longjmp` and is not `volatile` has an indeterminate value after the
`longjmp` (C99 §7.13.2.1), and at `-O2` clang keeps such locals in registers, so an assignment made in the protected
body before a raise was lost. Mutable locals (`let var`) assigned in the protected body of a `try` are therefore
declared `volatile` (`volatile_vars` in `codegen/c/printer.py`, `printer.volatileVars` in the self-hosted compiler), and
so is every local whose address a function with a `try` takes (`@x`), anywhere in it: a callee may assign it through
the address, and once clang inlines the callee the assignment is the function's own. Named exceptions constructed
locally are `volatile` for the same reason.

**An assumption about the C compiler.** The address of a `volatile` local passed for a `var` or `out` argument is
cast to a plain pointer, since the callee's parameter is not `volatile` (a callee does not know whether its caller
has a `try`). Accessing a `volatile` object through a non-`volatile` lvalue is undefined behavior in C (C11
§6.7.3p6), so both C backends rely on what clang does: a local whose address is taken is kept in memory, not in a
register, at least where the address may be used, so a store through the plain pointer reaches the object that the
handler then reads, and the `volatile` declaration keeps the `longjmp` from restoring a stale copy. Declaring every
`var` and `out` parameter `volatile` would remove the assumption at the cost of every access through one, in every
function; copying the argument through a `volatile` temporary around the call would lose the writes a callee makes
before it raises, which is what the `volatile` declaration exists to keep
(`tests/source/language/try_mutable_locals.quest`).

---

## 8. Auto Values and Dynamic Values (`QAuto`)

An auto value, including a dynamic value (`Dynamic.T` is `Auto A::TYPE with a:A end`, see
[dynamic.md](dynamic.md)), is a pointer to its type component's descriptor and its components:
```c
typedef struct QAuto {
    const QTypeDescriptor *type_desc;  /* the type component */
    QVal                   payload;    /* .p: the components, in the stored layout (§8.1) */
} QAuto;
```
- `dynamic.new` and `dynamic.be` are Quest code in `lib/dynamic.mod.quest` (`auto :A with a end` and an `inspect`
  at `A`), compiled like any other library module; inside them `A`'s descriptor is the one passed for the type
  parameter.
- `dynamic.copy`, `dynamic.extern`, and `dynamic.intern` are declared `external` in the module and implemented by
  `quest_dynamic_copy`, `quest_dynamic_extern`, and `quest_dynamic_intern`, which rely on `Dynamic.T`'s stored layout:
  one component, a `QVal`.
- `dynamic.error` is `(&quest_exc_dynamic_error)`, which `inspect` also raises when no branch matches.

### 8.1. Auto Values

An auto value (`Auto A::K with S end`, [type-system.md](type-system.md) §6.12) is a `QAuto *`: `type_desc` is the
descriptor of its type component and `payload.p` points to a tuple struct holding its components. The tuple is
stored in a layout that does not depend on the type component, that of `Tuple S end` with `A` an abstract type of
kind `K` (`auto_payload_type(auto_t)`). As for any abstract type, a component of type `A` is a `QVal`, or the
representation of `B` when `K` is `POWER(B)` (so `Auto A<:Object with a:A end` stores a record boxed, at its own
view); components
of other types that mention `A`, such as `show(:A):String`, take the generic form too (here a closure taking a
`QVal`). Auto types have descriptors of kind `QTYPE_KIND_AUTO` (`QAutoTypeDescriptor`): the bound of the type
parameter, the size of the stored payload, and for each component its name, its type (the type parameter is
`quest_type_bound_vars[0]`, so equal auto types have equal descriptors), and its offset in the payload (every
component is a slot holding its `QVal` form, §5.1). Runtime subtyping of auto types
follows §6.7: a subtype bound and, as for tuples, a prefix of the components with matching names. Serialization
supports auto values with one component. Echo writes an auto value as `auto :T with ... end`, a component whose type
is a type parameter at that parameter's witness: `quest_put_value` keeps a stack of the type components of the auto
values being written, innermost first, and writes a component of type `quest_type_bound_vars[i]` at the `i`th, so in
`auto :Int with 5 auto :String with "s" 6 end end` at `Auto A::TYPE with a: A inner: Auto B::TYPE with b: B a2: A
end end` the inner `a2` is written `6`, as the interpreters write it and as `dynamic.extern` writes such a component
([dynamic.md](dynamic.md) §2.4). A variable with no witness is written `<hidden>`.

- **Construction:** `auto :T with ... end` builds the `Tuple S[T/A] end` struct, converts it to the stored layout
  with the payload's own plan (`auto_payload_plan` in `ir/represent.py`, `represent.autoPayloadPlan` in the self-hosted
  compiler: closure adapters, and conversions of
  components not of the type component's type; a slot already holds its `QVal` form), and calls
  `quest_auto_new(descriptor_T, payload)`. Components holding values of the type component are stored at `T`'s own
  view, as generic code holds a bounded type parameter's values too, so they are stored as they are. A branch at a
  bounded type parameter converts them to its type argument's view, as a branch at any type does.
- **Inspect, exact match:** a branch tests `quest_is_subtype` in both directions. The components are in the layout
  that the code that made the value knew the type component in: natively when it was a particular type, generically
  when generic code made the value with a type that mentions its type parameters (§6.4.5). When the type component's
  descriptor is layout-equivalent to `T`'s (`quest_layout_equivalent`, at run time), the components are as they would
  be for `T`: when every stored component has the slot representation of the corresponding `S[T/A]` component, or is
  a `QVal` (which agrees with any slot, §5.1), the binder is the stored struct itself, cast to the `Tuple S[T/A] end`
  struct, so updates of `var` components are shared with the auto value; otherwise (a closure whose C signature
  differs) the binder is a statically converted copy, which is rejected with an error for signatures with `var`
  components, whose updates would be lost. When the layouts differ, the binder is a copy converted by
  descriptor (as the case's arm, decided by the represent pass, says, by the descriptors the describe pass gave it;
  `auto_arm_converted` in `codegen/c/printer.py`, `printer.autoArmConverted` in the self-hosted compiler): each
  component that mentions `A` is converted from its stored
  type, described with `A` standing for the type component (a template instantiated with the inspect's witness, the
  value's `type_desc`), to its type in `S[T/A]`. For a
  signature with `var` components that is a fatal run-time error; the type checker keeps it from happening for
  types it sees.
- **Inspect, subtype match** (signatures where `A` is only the whole type of immutable components): a branch tests
  `quest_is_subtype(d->type_desc, descriptor_T)`; the binder is a fresh `Tuple S[T/A] end` struct whose `A`
  components are converted from the type component to `T` with `quest_convert` (record views, variant tag maps,
  function adapters, and layout conversions) and whose other components are copied.
- **No match:** without an `else` branch, `quest_raise_dynamic_error()`.
- **Auto subtyping:** converting `Auto A::K1 with S1 end` to `Auto B::K2 with S2 end` re-stores the payload with
  a `copy` from the `S1` layout to the `S2` layout, keeping the type descriptor, when the two stored
  layouts differ; otherwise the pointer is reused.

---

## 9. Memory Management Abstraction & `--nogc` Support

Every heap allocation goes through the runtime's allocators (`runtime/quest_runtime.h`), and every allocation names
the **layout** of the object it makes (docs/collector.md §3.2): a static `QLayout` saying, for each word, whether it
is a pointer, a scalar, or ambiguous (a `QVal` of generic code, whose kind the site does not know), which a precise
collector scans by and which `QUEST_GC_CHECK=layouts` checks against the objects (runtime/quest_gc.c). The allocator
writes a header word naming the layout before the object and returns the address after it, so the structs of this
document are unchanged.

- `quest_alloc(size_t bytes, const QLayout *layout)`: an object of a fixed or array layout, zeroed.
- `quest_alloc_sized(size_t bytes, const QLayout *layout)`: an object of a sized layout (a repeating element over a
  size known only at the call), zeroed, with its byte count recorded in the word before the header.
- `quest_alloc_bytes(size_t bytes)`: pointer-free bytes (string buffers), which the collector never scans, zeroed as
  every allocation is (holes are zeroed as the allocator enters them).
- `quest_alloc_words(size_t n)`: n words of unknown kind, for the runtime's structures that hold values of any type.

A compiler's allocation site names a layout the unit defines (`quest_layout_<tag>`, computed by
`repr/objectLayout` in the self-hosted compiler and `quest/repr/objectlayout.py` in the bootstrap: a tuple's or
a record's struct with the boxes embedded after it, an option's case, a closure) or one of the
runtime's (`quest_layout_adapt_closure`, `quest_layout_adapter_closure`, and `quest_layout_array_pointer`, `_scalar`, and
`_ambiguous` for arrays by their elements' kind); the runtime's own allocations name theirs (`runtime/quest_gc.c`).
`quest_array_new(len, init, layout)` takes the array's.

**Write barriers and root tables** (docs/collector.md §3.5, §3.8). A store of a word that may be a pointer (`ptr` or
`val`) into an object that already exists is followed by `quest_barrier(obj)`, with the object's address where the
site has it (a tuple's component, a closure filled after a `let rec`'s body), or
`quest_barrier_slot(slot)` with the slot's address where the object may be large or has no header at a fixed
distance (an array's element, a record's field through its payload, a `var` or `out` location, which may be on the
stack, a view's slot). The barrier follows the store, with nothing called between the two, since the value stored
may be a call (a string literal's `quest_string_new`, a function's result assigned to a `var` parameter) in which
a collection forgets a barrier that came before it. The stores that make an object (`opMake*`) need none while
nothing is called between its allocation and a store, since the object is young; from the first call on (a string
literal's allocation, a `quest_convert`, a descriptor's instantiation) a collection may have marked it old, so the
printers log the object with `quest_barrier(obj)` before each later call and after the last store (`begin_init`,
`beginInit`), and the SSA's builder does the same for the calls that may collect (the program's functions and the
runtime's that allocate). The runtime's C computes a stored value before the barrier and the store, and around an
operation that builds many objects with stores between their allocations (a descriptor's instance, a dynamic
value's reading and writing, a directory's listing) holds collections off instead (`quest_gc_hold`,
`quest_gc_release`; a raise releases every hold). Each
unit's globals that may hold pointers, and its module records, are listed in a root table
(`qr_roots`, `QRootEntry`s ended by a null slot) that `qr_register_dicts` registers with `quest_register_roots`;
the runtime lists its own statics (`quest_runtime_roots`). Both barriers' fast paths are inline in
`quest_runtime.h`. `quest_barrier`: the header's old byte says a collection has marked the object, its logged byte
that it is in the log already, and an old object not yet logged goes to `quest_barrier_log`, which logs it for the
next minor collection to scan whole. `quest_barrier_slot`: a slot in the heap whose line is marked (an old object's;
a young object's lines are not, and its stores need no barrier) has a card (512 bytes, a byte each in a table
beside the heap), and a clean card goes to `quest_barrier_card`, which marks it and lists it for the next minor
collection to scan by the layouts of the old objects in it, so that a store into a table of a million entries
costs the table one card's scan rather than its own. `QUEST_GC_CHECK=report` prints the objects logged and the
cards marked, `QUEST_GC_CHECK=barriers` finds a store without a barrier at the next minor collection, and
`QUEST_GC_CHECK=roots` scans the data segment for a heap pointer no table or listed root covers.

The collector is the runtime's own (`runtime/quest_gc.c`, [runtime-design.md](runtime-design.md) §3): the header's
`quest_alloc` bumps the cursor of the object's space (`quest_gc_cursor`, `quest_gc_limit`, by the layout's noscan
flag) through the current hole, writes the header, and sets the object's start bit (`quest_gc_start_bits`); when
the hole has no room, `quest_gc_alloc_slow` finds the next, or collects. The SSA's backends select the same
sequence themselves ([ssa.md](ssa.md) §4.1); the inline code compiled into `quest_inline.o` serves the allocations
left as calls (`QUEST_SKIP_PASSES=inlineAllocation`). With `--nogc`, the compiler passes `-DQUEST_NOGC`, under which the collector
never collects.

---

## 10. Shared `runtime/` Directory Structure & Implemented Functions

The runtime files are located at the repository root and shared by every backend (C, arm64, and the JIT):
```
runtime/
├── quest_runtime.h           /* Core ABI, QVal, QProxy, exceptions, the runtime's functions, inline helpers */
├── quest_types.h             /* QTypeDescriptor and its metadata, templates, auto values (in quest_runtime.h) */
├── quest_gc.h                /* The collector's interface: layouts, barriers, roots, allocation (in quest_runtime.h) */
├── quest_runtime_internal.h  /* What the runtime's files share with each other, not with compiled code */
├── quest_runtime.c           /* Strings, arrays, reals, the roots, builtins init, operators as closures */
├── quest_exceptions.c        /* Raising, tracebacks, stack unwinding, the stack overflow guard */
├── quest_print.c             /* Formatting reals, printing values for echo */
├── quest_types.c             /* Base descriptors, subtyping, descriptors made at run time */
├── quest_views.c             /* Record dicts, proxies, conversions, templates, view maps, adaptation */
├── quest_os.c                /* system, os, and process primitives */
├── quest_stdlib.c            /* Writers, readers, conv, strutil, string builders, ascii, reals, words, hashing */
├── quest_gc.c                /* The collector (docs/collector.md) */
├── quest_serialization.h     /* Dynamic serialization & deserialization API */
├── quest_serialization.c     /* dynamic.extern & dynamic.intern (docs/dynamic.md §2) */
├── quest_code.c              /* The JIT's primitives (docs/jit.md) */
├── quest_readline.c          /* io/readline: line editing and history (docs/libraries.md §3.1) */
└── quest_inline.c            /* External definitions of the header's Q_INLINE helpers (docs/arm64.md §7.5) */
```

### 10.1. Implemented Runtime Functions (`runtime/quest_runtime.c` and the files beside it)
- **String Primitives:**
  - `QString *quest_string_new(const char *data, size_t len)`: Allocates `QString` with trailing null byte.
  - `QString *quest_string_concat(const QString *s1, const QString *s2)`: Implements Quest `<>` string concatenation.
  - `bool quest_string_equal(const QString *s1, const QString *s2)`: Compares string length and characters.
  - `QChar quest_string_get_char(const QString *s, int64_t idx)`: Retrieves character at 0-based index.
  - `void quest_string_set_char(QString *s, int64_t idx, QChar ch)`: Mutates character at 0-based index.
  - `QString *quest_string_get_sub(const QString *s, int64_t start, int64_t len)`: Extracts substring slice.
  - `void quest_string_set_sub(QString *dest, int64_t d_start, const QString *src, int64_t s_start, int64_t len)`: Overwrites slice.
- **Array Primitives:**
  - `QArray *quest_array_new(int64_t len, QVal init_val, const QLayout *layout)`: Allocates length-prefixed array with
    initial element values, its layout saying whether the elements are pointers, scalars, or ambiguous.
  - `void quest_check_array_bounds(const QArray *a, int64_t idx)`: Inline guard checking `idx >= 0 && idx < a->length`.
- **Floating-Point Math:**
  - `double quest_real_add/sub/mul(double a, double b)`, `double quest_real_divide(double a, double b)`: Implement
    `++`, `--`, `**`, and `//` inline, raising `real.error` for a result that would be NaN (and, for `//`, a zero
    divisor). Infinities pass through. See [type-system.md](type-system.md) §6.3.2.
  - `double quest_real_pow(double base, double exp)`: Implements Quest `^^` (and `real.exp`) via `pow()`, raising
    `real.error` for a zero base with a negative exponent or a NaN result.
  - `void quest_format_real(double r, char *out, size_t n)` (quest_runtime_internal.h): a real's magnitude as
    `conv.real` writes it (the shortest digits that read back as `r`, fixed notation for `1e-4 <= |r| < 1e16`,
    otherwise an exponent), for displays (`quest_print_value`), which write a sign of `-`. The digits come from
    `quest_shortest_digits`, which tries each length's correctly rounded decimal and, beside a power of two, its
    neighbors. `conv.real` itself is Quest, `util/realconv.toString`, which computes the same digits exactly.
  - `bool quest_val_is(const QTypeDescriptor *t, QVal a, QVal b)`: `is` on `QVal`-represented values; bit equality,
    or IEEE equality when `t` describes `Real` (so `0.0 is ~0.0`).
  - `uint64_t quest_identity_hash(const QTypeDescriptor *t, QVal x)`: `hash.identityHash`; hashes `~0.0` as `0.0` for
    a `Real` so that it agrees with `quest_val_is`. As a polymorphic external it receives its type parameter's
    descriptor first: the C function wrapping an external body passes its descriptors ahead of its value
    parameters, matching the wrapper's own signature.
- **Runtime Panic / Exception Handlers:**
  - `void quest_raise_int_error(void)`, `void quest_raise_real_error(void)`, `void quest_raise_word_error(void)`:
    Triggered on division or modulo by zero for `Int` (`/`, `%`), `Real` (`//`, and `^^` with a zero base and
    negative exponent), and `word.div`/`word.mod` respectively. Uncaught, they print `Exception: int.error\n` (or
    `real.error`, `word.error`) to `stderr` and terminate the process with exit code 1.
  - `void quest_option_ordinal_error(int64_t n, int64_t count)`: Triggered by `option ordinal(n) of T end` when
    `n` is outside `0 <= n < count`. Raises `runtime.ordinalOutOfBounds` (`quest_exc_runtime_ordinalOutOfBounds`) with
    a descriptive `String` payload (`"Option ordinal n out of bounds (0 <= ordinal < count)"`), which
    `when runtime.ordinalOutOfBounds with msg` or `else` catches; uncaught, it prints
    `Exception: runtime.ordinalOutOfBounds with "...":String\n` to `stderr` and exits with code 1.
  - `void quest_raise_array_error(void)`: Triggered on out-of-bounds array access or negative array sizes. Prints
    `Exception: arrayOp.error\n` to `stderr` and terminates the process with exit code 1.
  - `void quest_raise_string_error(void)`: Triggered on out-of-bounds string index or slice bounds. Prints
    `Exception: string.error\n` to `stderr` and terminates the process with exit code 1.
  - `void quest_raise_dynamic_error(void)`: Triggered on dynamic coercion failure (`dynamic.be`) or invalid
    serialization/deserialization. Prints `Exception: dynamic.error\n` to `stderr` and terminates process.
- **Debug & Value Printing:**
  - `void quest_raise_variant_error(void)`: Triggered on failed variant tag assertions (`!tag`). Raises
    `runtime.tagMismatch` (`quest_exc_runtime_tagMismatch`); uncaught, prints `Exception: runtime.tagMismatch\n` to
    `stderr` and terminates the process with exit code 1.
  - `void quest_print_val(QVal val, const char *type_name)`: Formats and prints interactive expression results
    matching Cardelli's typescript format (e.g., `42 : Int`, `15.75 : Real`, `true : Bool`, `"hello" : String`).

---

## 11. Dynamic Serialization (`runtime/quest_serialization.c`)

Quest supports graph serialization and deserialization of dynamically typed values via `dynamic.extern(w d)` and
`dynamic.intern(r)`, in the format of [dynamic.md](dynamic.md) §2:
- **Format Parity:** The output is byte-for-byte that of the interpreter (`dynamic_json.py`): the type table is
  canonical (structurally equivalent nodes merged by partition refinement, the rest numbered depth-first from the
  roots), record fields and cases are written by name (the reader accepts cases in any order, numbering them by name),
  and reals as Python's `repr` writes them.
- **Type Tables from Descriptors:** The writer walks the descriptors of the value's type and of every nested dynamic
  value's type; recursive types, whose descriptors are cyclic, become cycles in the table.
- **Cycle & Multi-Reference Detection:** A pre-scan traversal with an address hash table finds records, arrays, and
  nonempty tuples reached more than once, which are written once with an integer `@id`. Option components are stored
  in the option value itself, so they are never shared.
- **Streaming Single-Value Parser:** `quest_dynamic_intern` streams characters from `QReader`, parsing exactly one JSON
  object/array/value while preserving unread stream characters in `peek_char` so consecutive objects can be read
  sequentially from a single stream.
- **Descriptors from Tables:** The reader allocates a descriptor for every table entry, then fills them in, so they may
  refer to each other cyclically. Static descriptors are not registered or looked up by name; `dynamic.be` compares
  descriptors structurally.
- **Single-Pass Decoding:** An object with an `@id` is allocated and registered before its components are decoded, so
  `@ref`s inside it (cycles) and after it (sharing) resolve to the same block.
- **Struct Layout:** Records and tuples read from a table lay out one 8-byte slot per field (§5.1, Slots), after the
  record header for a record, as compiled structs do; an option is its tag followed by its case's components.

---

## 12. Interface C Headers & Linkage ABI (`.int.h` generation)

When an interface `x.int.quest` is compiled (`quest -c x.int.quest`), the compiler emits a standard C header `x.int.h`
(not `x.h`, which could shadow a C library header such as `<math.h>`; see [build-process.md §3.2](build-process.md)):
- **Include Guard:** Uses standard preprocessor guards `#ifndef QUEST_INTF_<NAME>_H ... #endif`, where `<NAME>` is the
  interface's canonical include-relative path, uppercased, with `/` mapped to `__` as in hierarchical module names
  (docs/name-mangling.md §4.1): `util/math.int.quest` declaring `interface Math` guards with `QUEST_INTF_UTIL__MATH_H`,
  distinct from a top-level `math.int.quest`'s `QUEST_INTF_MATH_H`. The typedef names below likewise use the
  canonical path with `/` mapped to `__` (case preserved) as `<Interface>`, e.g. `quest_sig_util__Math_<Member>`.
- **Runtime Dependency:** Always includes `#include "quest_runtime.h"`.
- **Recursive Interface Includes:** For every imported interface (`import : Dep`), emits `#include "dep.int.h"`.
- **Abstract Type Erasure:** Abstract types (`T::TYPE`) cannot have a fixed scalar size across implementations and
  erase uniformly to `typedef QVal quest_type_<Interface>_T;`. A bounded abstract type (`T::POWER(B)`) does not: outside
  its module it is seen at its bound and held as a value of it, so its typedef is the bound's C type (`QInt` for
  `POWER(Int)`).
- **Manifest Types:** Transparent types (`Def T = ...`) emit concrete C typedefs or struct definitions (e.g.
  `struct quest_rec_<Interface>_<Name>` for records).
- **Function Signature Typedefs:** Exported member functions emit function pointer typedefs
  `typedef <Ret> (*quest_sig_<Interface>_<Member>)(<Params>);`, with uniform parameter conversions
  (integers to `QInt`, reals to `QReal`, strings to `QString *`, records to `QRecordVal`, and unbounded abstract types
  to `QVal`).

---

## See Also
- [name-mangling.md](name-mangling.md): Comprehensive specification of compiler-generated C identifiers.
- [codegen-c.md](codegen-c.md): C Code Generator architecture, AST lowering, and compiler runner.
- [pipeline.md](pipeline.md): Compiler pipeline passes and dual-pipeline CLI driver.
- [runtime-design.md](runtime-design.md): Evidence Passing vs. Fat Pointers and AAPCS64 register ABI.
- [roadmap.md](roadmap.md): The seven steps of the implementation, all complete.
- [collector.md](collector.md): The collector that allocates and reclaims these objects.
- [type-system.md](type-system.md): Quest higher-order subtyping and typing rules.
- [interpreter.md](interpreter.md): Python interpreter architecture and standard library modules.

