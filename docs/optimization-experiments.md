# Optimization Experiments

A notebook of attempts to make compiled Quest faster that did not end in a change, kept so that the next attempt
starts from what the last one found. Each was measured, built and taken back, or designed and set aside; most came from
the plan for closing the median MLton programs' gap (benchmarks.md §38 found the gaps; §40 to §44 measure what was
made). The attempts that succeeded are described where their code is: [ssa.md](ssa.md) §4.1 for the SSA's passes,
[arm64.md](arm64.md) for the backend, [collector.md](collector.md) for the allocation fast path.

Each entry says what was tried or proposed, what it was measured to gain (instructions retired, `tools/perf/counts.py`,
unless it says otherwise), why it went no further, and what would change that. New entries go in the section that
fits, with their date.

## 1. How these were judged

- **The 1% bar.** A change that saves less than 1% of the instructions of every program it was aimed at is not made,
  or is reverted once made. Below that, a count moves with a program's own variation (allocation addresses, hash
  orders), and a loaded machine moves the counts of programs that allocate much by up to 4%.
- **Whole-program-only changes are tabled** (the user, 2026-11-24). Most Quest programs are expected to be built unit
  by unit, so a change that gains only in a whole program leans toward tuning the benchmarks, not the compiler as it is
  used. Such designs are kept here and not built; the whole-program system is still measured, but no change aims at it
  alone.
- **Bytes are not instructions.** Fewer bytes allocated have not given fewer instructions: the nucleic experiment of
  §5.3 allocated 0.90 of its bytes and retired 0.99 to 1.00 of its instructions. A census of bytes bounds a
  representation change's gain but does not show it.
- **Counts are not times either.** Fewer instructions have taken more cycles (benchmarks.md §41: matrix-multiply 1.31
  times as long with 0.93 of the instructions), so whatever is made is also timed.

## 2. Tabled: they gain only in whole programs

### 2.1. Proving where proxies are made

A tuple or option type whose values may be proxies ([runtime-design.md](runtime-design.md) §2.3, `mayBeProxied` in
`repr/layout`) has every read of its tag, payload, or field preceded by a test of the low bit and a cold call. With no
proxy tests at all (a build in which nothing may be a proxy, unsound but exact for programs that make none), through
ssac and arm64: tyan 0.739 and 0.728, logic 0.834 and 0.800, mpuz 0.825 and 0.757, lexgen 0.706 and 0.703 (2026-11-23,
benchmarks.md §40). The tests are 17 to 27% of what tyan, logic, and mpuz retire: the largest single cost of code that
walks lists and trees. Laying the proxy path out of line (arm64.md, cold blocks) took part of it.

Nearly all the tests come from one rule: an option of two or more cases may be a proxy, because its tags number its
cases in the order of their names, and an upcast to a type with more cases renumbers them (an `Option nil end` seen as
a list's `Option cons nil end` has its `nil` move from tag 0 to tag 1), so the upcast makes a proxy. Every list is
such an option.

**The design:** a proxy is made only by a conversion to a supertype (a `view` plan of `ir/represent`), whose target type
the proxy then has, so a value of a type no conversion makes a proxy at is never one. A whole program sees every such
conversion: `whole` runs represent's planning over the unit first, collects the shapes that view plans, `dynamic.be`,
and the runtime's descriptor views (`quest_view_*`) make proxies at, and `mayBeProxied` answers false for every other.
A check mode in which the runtime's proxy constructors abort at a shape the compiler said none is made at, run over the
suite and the tests, guards the proof. Moderate cost, in `ir/represent`, `repr/layout`, and `driver/whole`; no ABI
change.

**Why not:** unit by unit it gains nothing, since a unit cannot see the others' conversions. §3.1 is the only design
that gains unit by unit.

### 2.2. A closure field specialized to the function every construction stores

lexgen's `Dict` holds its comparison `leq` as a field, loaded and called through `blr` in the generic `lookup` and
`enter`. A hand-made lexgen whose `lookup` and `enter` are copied at `String` and at `Int` keys, calling `stringLeq` and
`intLeq` directly, retires 0.907 of the instructions through ssac and 0.936 through arm64 (whole programs at count 48).
The same pattern is in the library: `collections/hashMap` keeps `equal` and `hash` in its `T`, and the sorted maps and
the heap their comparisons. The inliner's specialization ([ir.md](ir.md) §8.6) covers only a self-recursive function's
static parameter passed a known function, not a field.

**The design:**

- **Where:** the self-hosted simplifier, in its rounds on the Core IR, where known functions are inlined and
  polymorphic code is cloned at closed types.
- **Facts** (a new `ir/fieldvalues`): at the start of each round after the first, a walk records, for every tuple made
  with an immutable function-typed component, its label, its value, and the component's type. By then small
  constructors such as `create` are inlined, so the construction is at a closed type. A global function (top-level or
  a module's member) is a known source; a load of the same label adds nothing (the facts are a fixed point, so
  `enter`'s copy of `d.leq` is the fact itself); anything else (a parameter, a local closure, a construction at an open
  type) makes the label unknown. Facts are keyed by label and component type, since tuples are structural: a load whose
  component type is `All(a: String b: String) Bool` sees the constructions with label `leq` whose stored type is a
  subtype of it, `stringLeq` and not `intLeq`.
- **Loads resolved:** a load of such a field at a closed type whose fact is one global function becomes a reference to
  it, so the call is known and the inliner's rules apply. A top-level function's closure is static, so nothing, `is`
  included, can tell.
- **Specialization:** in the generic `lookup` the load's type is open, so as the inliner clones a recursive function
  for a known function argument, it would clone a callee for a call at closed type arguments whose callee loads and
  calls a field of a parameter with a one-function fact at those types. Clones shared and bounded as `specialize`'s are.
- **Soundness:** function-typed fields only, since only the program's code makes closures (not deserialization or
  `dynamic`); `var` fields left out, or each assignment counted as a source; a label an external's type mentions is
  unknown; facts taken after dead-code removal, so that the generic `create` is gone.
- **Limits:** one function per type: two `hashMap`s at one key type with different `equal`s resolve nothing.
- **Gate:** the fact collector first, with a report flag (as `--report-inferable`), counting the loads it would resolve
  over the suite's whole programs and the compiler's own whole build, and those in loops.

**Why not:** every construction must be seen, so whole programs only. A main program's unit could be argued separately
(its structural tuples can come only from imports whose interfaces mention the label, and from `dynamic`), which would
be the way to make it gain unit by unit.

### 2.3. Payload-free cases tested by address

A payload-free case is a constant in each unit's table, so `is` cannot compare addresses across units and a test for
`nil` loads the tag. In a whole program there is one table, so a test for a payload-free case could be the pointer
compared with the constant's address, with no load, where every option of that type the program makes is made by
compiled code (not by `dynamic`, deserialization, or the runtime, which `whole` can see). No layout or ABI change.
About 4 instructions per element of tyan's and lexgen's list walks; not counted further.

**Why not:** whole programs only.

## 3. Waiting for a decision

### 3.1. Tags that no upcast renumbers

The way to §2.1's gain unit by unit: each case's tag is the same in every option type that has it, a 32-bit hash of
its name (with a type's two names that collide numbered apart, and that type keeping today's rule). An upcast then
renumbers nothing, and an option is a proxy only when a payload's components change view.

**Cost:** an ABI change through the runtime (`ordinal`, the payload-free constants' tables, which are indexed by
ordinal and would need a search, `dynamic` and serialization, the barrier's test that a word under 65536 is a tag),
both compilers' C, the SSA builder, and the WebAssembly backend. Every switch on an option's tag would become a search
over sparse constants rather than a jump table (`ssa/passes/tables` needs dense cases), which the compiler itself,
switching over options of 20 to 60 cases, would feel.

**Why not yet:** the user chose neither this nor §2.1 (2026-11-23). The first step, if taken up, is to count what
sparse switches cost, in a hand-made build of the compiler and of the suite, before designing further.

### 3.2. A ref allocated inside its owner

mpuz's `(v, ref false)` is two objects, and reading the flag loads the inner tuple's address first; MLton makes one.
The inner tuple's identity is observable only in ways that sharing an allocation keeps (`is` and `identityHash` use
its own address; a `var` component is shared by whoever holds the tuple), so it could be allocated in its owner's
allocation, as represent already embeds records' and variants' boxes ([c-representation.md](c-representation.md)
§5.1), reached by an interior pointer. When the field is immutable and every owner is made with a fresh inner tuple,
`outer.r.used` becomes one load at a constant offset.

A census of one-word tuples (2026-11-23) found the pattern in bulk only in logic (`Ref`, inside `Term`'s `ref` case:
10.7 million, 3.5% of its bytes) and ratio-regions (`QueueRef`); mpuz makes its ten once per solve but reads them on
every step. The compiler's 16-byte objects are almost all empty arrays. Hand-made variants, whole programs:

| Program | Instructions, arm64 | ssac | Bytes |
|---|--:|--:|--:|
| mpuz (count 32) | 0.940 | 0.896 | |
| logic (count 64) | 0.955 | 0.954 | 0.965 |

**Why not yet:** the suite's conversions now write these as a `var` field of the owner (benchmarks.md §42.1), which
gets the same gain with no compiler change, so no program in the suite has the nested form left. What remains is the
compiler finding the pattern in code written the nested way; the branch `claude/step23-embeds` keeps nested variants
for measuring it. The user to decide.

## 4. Abandoned

### 4.1. The tag in the header, and each case sized to itself

An option's tag would be a property of its case's layout (a case's layouts for one option type consecutive, the tag
computed from the header as `(header & mask) - table` divided by the layout's size), so the object loses its tag word:
a cons cell 24 bytes, as MLton's, rather than 32. Each case's object could then also be its own size, not the largest
case's. A census by layout (`allocations.py --by-layout`, 2026-11-23) gave the bytes saved: 25 to 26% of zebra, tyan,
tailmerge, and DLXSimulator; 19 to 22% of peek, boyer, mlyacc, life, vliw, and model-elimination; 15% of hamlet and
logic; 3.1% of the compiler's own allocation. Sizing each case to itself alone saves about 5% of logic's and
raytrace's bytes, at most 1.5% of any other program's, and 0.6% of the compiler's.

**Why not** (the user, 2026-11-24): the cost is certain and large, the gain uncertain. Every case test that reads a tag
would take four instructions where it takes one; it is the widest change considered (every case's offsets, both
compilers' C, the runtime, the barrier, the arm64, ssac, and JIT backends, proxies, `dynamic`, an ABI bump), and it
needs a table of consecutive layouts per option type, which options made in other units, generically, or by the runtime
make hard to keep. And bytes have not been instructions (§1).

**What would bound it cheaply,** if it comes up again: two throwaway builds, timed: options padded by a word (the
bytes' cost, the inverse of the gain), and every tag read made the four-instruction sequence (the reads' cost).

### 4.2. Functions in shared data: the designs not taken (2026-11-29)

A closure in shared, mutable data (an array's element, a `var` component, a cell) used at a type whose signature
differs, the follow-up of the array-views work. What was built makes every scalar a word where a closure is called
(c-representation.md §5.1, §6.2, §6.5; benchmarks.md §52), leaving records and variants refused (tasklist.md). The
designs considered and set aside, per the review of 2026-11-29:

- **Dual entries, checked at every call** (WebAssembly's design, wasm.md §3.1, ported): each indirect call compares
  the closure's class with its own and takes a native or a uniform entry. Every indirect call would pay the loads, the
  compare and the branch, in every backend.
- **Uniform storage:** a function in shared data held at its uniform signature, wrapped when stored and peeled when
  read at its own view. The rule can't stop at shared data: a wholly abstract `T = Fun(x: Real): Real` hands clients
  uniform closures that the module then takes as native ones, and a bare type variable at a function type must be
  uniform too, so `Tuple a: A end` and `list.T(A)` stop agreeing with their native layouts, and `vector`, `maybe` and
  `hashMap` of such closures allocate on the way in. Keeping each view's trampoline in the stored object has the same
  reach.
- **Descriptor boxes:** each stored function boxed with its type's descriptor and converted when read. Every call of
  a converted closure interprets descriptors, and every store allocates.
- **Proxies of shared data:** an array seen at another view as a tagged proxy of the original. Both sides' accesses
  test the tag, and generic `Array(A)` code would test on every access or be refused such arrays.
- **A class tag on the array,** checked once outside a loop: generic `Array(A)` code stores without knowing `A` is a
  function, so every array store would have to clear the tag.
- **A hashed class** is unsound alone (equal hashes of different signatures), and with a full comparison no faster
  than the invoker's path for the few signatures that need it; **the class as an address** needs units to share one
  symbol's definition, which neither the object writers (no coalesced symbols) nor the JIT's units give.
- **Records and variants as words where a closure is called** would need no check at all, but their `QVal` form is a
  box, so each such call would allocate.

## 5. Under the bar

### 5.1. String comparisons expanded inline

`precedes` and `equal` expanded in the SSA: `equal` as a same-pointer test, then lengths, then the call; `precedes` by
the first bytes when they differ. lexgen's keys all begin with a space, so the first-byte test never decided and cost
lexgen 9%; the same-pointer test saved logic 0.6% through ssac and 0.3% through arm64. Not kept. What was kept is in the
runtime: `quest_string_precedes` compares up to 16 bytes itself before calling `memcmp`.

### 5.2. Small recursive comparison functions inlined

tyan's `mCompare`, called from `P.plus` and returning a `Relation` the caller cases on, is not inlined because it is
self-recursive, and the simplifier inlines a recursive function only when a static parameter is passed a known
function. Inlining it usefully would need two transformations the simplifier lacks: copying a recursive callee into
its caller as a local loop, and case-of-case (a switch on a join's parameter pushed into the jumps that pass it a known
constant). Hand-made tyans bound the gain (whole programs, count 12):

| Variant | ssac | arm64 |
|---|--:|--:|
| `mCompare` returns an Int, which `plus` and `minus` test with `if` | 0.982 | 0.994 |
| the comparison's loop written into `plus` and `minus` | 0.956 | 1.015 |

**Why not:** under 2% for the `Relation`, at most 4.4% for the call through ssac and nothing through arm64, below what
the two transformations would cost to build.

### 5.3. Large tuple results returned in registers

nucleic's `tfoCombine` allocates its 12-real result. Unboxed results take one or two components, each an Int, Bool,
Char, or String, and workers, which would widen that, are not built ([inlining.md](inlining.md) §2). A hand-made nucleic
with the three calls in `dgfBase` fused, so that only the stored `Tfo` is allocated, allocated 0.903 of the bytes but
retired 0.987 of the instructions through ssac and 1.004 through arm64 (whole programs, count 128), where 24 live Reals
spill. **Why not:** under the bar on arm64.

### 5.4. Conjunctions as `ccmp`

A conjunction of comparisons that feeds only a branch, as `ccmp` and one branch rather than `cset`s and an `orr`.
§38 counted 1,563 `cset`/`csel` in logic through arm64; after the later changes it has 608, mostly in cold code, and
its five hottest functions (about 90% of its samples) hold one or two each among 150 to 600 instructions (2026-11-24).
**Why not:** under 1% of logic.

### 5.5. Induction variables strength-reduced, and indices that step together merged

`base + i * 8` for an induction variable `i` as a pointer stepping by 8, and tensor's two or three indices that each
step by one merged into one with offsets. Merged indices are worth at most about 3% of tensor alone (benchmarks.md
§42.3's hand-written loops, which merged them and more), whose index checks stay since the indices' ranges are not
known. Strength reduction trades a multiply for an add where the index is still needed for its bounds check, and arm64
folds the scaling into the address already. **Why not:** not worth building for one program's 3%.

### 5.6. A loop's unread entry parameters left out

A self-recursive loop that passes a static closure it does not read (`mov x12, #0; mov x20, x0; mov x0, x12`): leaving
the entry's unread parameters out of block 0 saved under 1%. Not kept. `ssa/passes/loops` now drops the block
parameters promotion leaves unused, which covers the loops it makes.

### 5.7. Tried in `ssa/passes/loops` and not kept

- **One header for two or more self tail calls:** they are usually nested loops in one function (zern's `lp2`, into
  which `lp1` is inlined), and one header merged them into a shape clang no longer split: 1.09 of zern's ssac
  instructions. Such functions are left to the backends.
- **Immutable globals' loads marked invariant in every function,** for value numbering: tailmerge and hamlet took 1 to
  5% more (longer live ranges). The cell promotion reads a global's load as a base itself instead.
- **Loops rotated for ssac:** clang rotates loops itself, and one rotated before it can compile worse (fib 1.20), so
  rotation of loops with no checks to move is arm64 only.
- **A block merged into its one predecessor that jumps to it,** so that a header's test ends it: tensor 1.04, nothing
  helped.

### 5.8. arm64's back-edge moves

With loops rotated in the SSA, a loop's back edge can still end in moves, when register assignment gives a value
computed in the loop a register other than its parameter's (mandelbrot's inner loop: `zr*zi` reuses the register of
`zr`, so the new `zr` and `zi` are made in two others and moved back with two `fmov`s). Measured 2026-11-25, by
hand-edited assembly and samples: removing mandelbrot's two `fmov`s saved 0.24% of its instructions and no cycles,
since its inner loop is entered very often and runs a few passes each time (its hottest instructions are the loop's
setup, not its back edge); in mpuz, the moves before its 26 back edges take about 0.25% of the samples. **Why not:**
under the bar on both programs the plan named. Removing them would take register assignment that keeps a value out of
a register a later value on the same path is hinted to. Coalescing a jump's arguments with its target's parameters
(2026-11-25, arm64.md §3.8) now removes such moves where the registers are not short, with the rest of what it
gained: mpuz 0.921 of its instructions, mandelbrot 0.958, and bignum's `mulLimbs`, whose carry had been moved on its
back edge (`mov x4, x3`).

### 5.9. The collector's growth target from live lines

After a full collection the heap may grow to twice its blocks in use, and a recyclable block counts as wholly in use
(collector.md §9.6). Measured 2026-11-25 (the performance-tasks plan's step 10, benchmarks.md §49).

- **The compiler.** Its blocks in use are 1.4–1.8 times its live lines, not §16.3's 3.2. The test was stage 2
  compiling the driver at `-j 1` through arm64, three runs of each target:

  | Target | Full collections | Peak resident | Instructions | Cycles | Full pauses |
  |---|--:|--:|--:|--:|--:|
  | 2 × blocks in use (now) | 10 | 6.89 GB | 651 G | 189–196 G | 2.7–3.0 s |
  | blocks in use + live lines | 36 | 6.08–6.24 GB | +1.6–2.5% | +3–5% | 6.5–6.9 s |
  | 2 × live lines, at least blocks in use + a quarter | 94 | 5.29–5.32 GB | +5.2% | +9–11% | 9.3 s |

  The extra collections come in two places. Many are small ones early, at 50–150 MB, where the blocks in use are 2–5
  times the live lines. The rest are the large ones late, where the full pauses add 4–6.5 s.
- **barnes-hut.** §17.2's 451 MB for 3 MB live is gone: its heap now stays at the 64 MB floor (72 MB resident), so no
  target changes it.

**Why not:** the time bar. The gentler target saved 10% of peak memory for 3–5% more cycles.

**What would change that:**
- A heap whose blocks in use far exceed its live lines and that does not sit at the floor.
- Or a target that counts holes only past some size, so the small early heaps keep their room.

### 5.10. An unproxy first made inside a loop, hoisted

The loops pass hoists invariant values but not an `unproxy` (`movable` does not list it, and rotation's walk stops at
one; benchmarks.md §22.2 item 6). Counted 2026-11-25 at `bb49e0c0`, over the 46 programs' SSA after every pass (a
census of natural loops in `--stop-after ssa` dumps): 797 `unproxy`s inside loops, 41 of them of an operand defined
outside the loop, in vliw (21), mlyacc (10), model-elimination (5), hamlet (3), lexgen, and mpuz. Through arm64 an
`unproxy` on the hot path is a test of the operand's low bit and a branch not taken. vliw's functions that hold its 21
take 9.4% of its samples together (`read` 2.2%, `intersect1_spec` 1.6%, `f_49` 1.4%, the rest under 1% each), so the
test, one instruction of each pass of loops of tens, is well under 1% of vliw; mlyacc's take 0.5%, and
model-elimination's and hamlet's none of the samples shown. **Why not:** under the bar on every program that has
one.

### 5.11. Coalescing a move's two registers

The performance-tasks plan's step 9 (2026-11-25) coalesced, before arm64's allocation, a jump's arguments with its
target's parameters, and measured joining a move's two registers the same way, alone and with the jumps
(`QUEST_COALESCE=moves|jumps|both`, since removed). Against `b14d643c`, unit by unit: the moves alone took every
program to between 0.987 and 1.000 of its instructions, and with the jumps nothing beyond the jumps alone (within
0.002); they only made the pass's candidates many times more. **Why not:** under the bar on every program; the
jumps were kept (arm64.md §3.8). A load into a scratch register then moved (`ldr x12, ...; mov x21, x12`, step 9's
first proposed change) is mostly gone with them: 12,580 such pairs over the 46 programs' code at `b14d643c`, 3,703
after; they were 1.1% of the suite's samples before, so what is left is under the bar too.

## 6. Not started

- **Functions in shared data: a class check for records and variants** (2026-11-29, not wanted until a program
  needs it; tasklist.md). A closure's signature class (word, record or variant for each parameter and the result,
  two bits each, and the count: a 64-bit number, `CLASS_INEXACT` for signatures it can't hold) goes in two new
  `QLayout` fields, with its type's invoker: a capturing closure's layout is its function's own; a static closure gets
  a header word naming a static layout, as string literals have; an adapt plan's closure a layout per class; the
  runtime's adapters, made from descriptors, a word of their own behind a layout class that matches nothing. The
  represent pass checks where a function is read from shared data at a risky signature (function-typed array
  elements, `var` components and cells, and a conversion from a type variable or abstract type to a function type),
  by a load of the header, a mask, a load of the class and a compare: two loads that depend on the element's. A
  mismatch called at once calls the invoker with its arguments' `QVal` forms on the stack (a record argument boxed); a
  mismatch kept is wrapped in a trampoline, a different closure under `is`; the invoker checks function-typed
  arguments in turn. Arrays of tuples or options whose function components differ stay refused unless those reads
  check too. To measure first: the check's two loads on a loop that reads and calls closures from an array, against a
  class word in each closure (one load, eight bytes a closure).
- **The start bitmap built at collection.** The allocation fast path sets the object's start bit
  ([collector.md](collector.md) §3.4); instead the collector could walk the objects allocated since the last collection
  and set their bits then, so the allocation sets none. It needs every allocation, the runtime's included, to leave a
  parsable region, a collector change first. The fast path was made cheaper instead (the flags folded into the limit,
  the bit's byte one global away), which left the bit a few instructions; the user's rule is to take this only if the
  bit is still a large part of the path and the walk looks meaningfully cheaper.
- **Cursor and limit loaded as a pair** (one `ldp` from one address), part of the same fast-path work, not done.
- **The WebAssembly allocator's flags folded into its limit,** as the native one's are; not done.
- **Values live only across a cold call saved only on its path:** `tfoCombine`'s reals are stored and reloaded around
  `quest_gc_alloc_slow` on the fast path; the spill code could move to the cold block. Not measured. The same spill
  placement would serve hashMap's `findIndex` (2026-11-25, the performance-tasks plan's step 9): more of its values
  are live across its key's comparison than there are callee-saved registers, so coalescing leaves its probe loop
  alone, and each round it moves its result between `x0` and `x25` and reloads `m` from its slot. A loop's reload of a
  value not redefined in it, made once before the loop where a register is free for it, was step 9's third proposed
  change; not made.
- **A bounds check clang proves away:** bignum's `mulLimbs` checks `r[i + j]` each pass of its inner loop, which
  clang removes from the two loops' bounds (the performance-tasks plan's step 6). The loops pass's, not the
  allocator's; not started.

## 7. Observed, not acted on

- **A reload's speed depends on which register holds its address** (2026-11-25). peek's `find` stores to a cell,
  calls a closure that stores to the same cell, and reloads it. When the loops pass moved a symbol's `toVal` before
  the loop, the cell's pointer moved from `x20` to `x21`, and peek took 1.20 times the cycles with 0.99 of the
  instructions (92.4 s against 75.9 s in the suite), nearly all of them on the reload. The callee restores `x19` and
  `x20` from its stack before it returns, so with the cell in `x20` the reload's address came late, after the callee's
  store; in `x21` it is ready at once, and the reload most likely runs ahead of that store and is replayed (read from
  the profile, not seen directly). Measured by hand-edited assembly: swapping `x20` and `x21` in `find` alone gave back
  the cycles; the moved instructions put back, or the code shifted by one to eight `nop`s, did not. The loops pass no
  longer moves such conversions (they are rematerialized, as the values they convert are), which restored `find`'s
  code, but the hazard itself is not fixed: any change that shifts a loop's registers, here or in another program, can
  set it off again, and nothing in the compiler models it. What would: a register allocator that prefers, for a value
  live across a call and loaded through after it, a register the callee restores; or a measure of how often it costs,
  from counts of cycles against instructions over the suite, before any of that. It came back on 2026-11-25 with
  coalescing (arm64.md §3.8): `find`'s cell moved from `x20` to `x21` again, and peek took 1.19 times the cycles with
  0.974 of the instructions (three rounds on a quiet machine). Swapping `x20` and `x21` in `find` alone, by
  hand-edited assembly, took it to 0.995 of the cycles, so the stall is all of it; coalescing was kept with it.
- **A `while` on a `var` flag through arm64:** mandelbrot's inner loop written that way retired 1.25 times the
  recursive version's instructions through arm64, though 0.88 through ssac (benchmarks.md §42.3, before the loops pass
  rotated loops). Not a cost of the recursive form the suite uses, but of Quest's own loops; to be counted again.
- **imp-for through arm64** retires 324 times ssac's instructions: clang computes the nest's result without looping,
  as it does fib's (benchmarks.md §2.3). Not a cost the compiler should chase.
- **even-odd's last gap through arm64** (2026-11-25): with its self tail call a loop (the performance-tasks plan's
  step 5), its loop is 5 instructions for two calls against ssac's 4, the difference clang's folding of the two
  decrements, each `i - 1` tested against 0 in turn, into one `sub #2` tested against 1 and 0. A fold for this
  program's shape, not a rule; not chased.

## 8. Dynamic in Quest: designs not taken (2026-12-03)

Compiled code's `dynamic.extern` and `dynamic.intern` were moved from C in the runtime to Quest in `lib/dynamic/`
([dynamic.md](dynamic.md) §3.6 describes what was built; benchmarks.md §53 to §57 measure it against the C). These are
the designs set aside on the way, and at the end three parts of the chosen design that were not made.

### 8.1. A Port of the C over a Reflection Interface

The plan's first form. An unsound interface, `runtime/reflect`, of about fifty operations: reading and making
descriptors (`kind`, `part`, `newDesc`, `setPart`, `instantiate`), reading and making values of unknown kind
(`field`, `element`, `caseOf`, `newRecord`, `setSlot`, `newVariant`), and identity (`same`, `identityHash`).
WebAssembly would implement it over `wasm/core`, native targets over C externals, and `runtime/wasm/dynamic`, moved
out and renamed, would run on both. Its argument was that this had been done once, on WebAssembly, so only the
interface was missing.

Not chosen, for what a review of it found:

1. **WebAssembly's serializer is not written to an interface.** It reads `Desc` as a tuple on 116 lines; its
   reader makes an object *from* an `Array(Any)` and fills that same array with plain stores; and `recPayload`,
   `recDict`, `dictIndex`, `unproxy`, and `storedField` are in its body. Moving it onto the interface rewrites its
   whole value layer.
2. **`identityHash` has nothing under it on WebAssembly,** where a reference has no address. The serializer there
   searches linearly for shared objects, descriptors, and ids.
3. **It kept the C's shape.** A read of a descriptor or a slot at every value, each now a call where the C reads
   in line; a tree of the document; nothing kept between calls. It could only be slower than the C.
4. **It didn't say that the hold goes,** which is the change the collector notices (the collector may now run at any
   point of either walk).
5. **"Every step writes the same bytes" could not hold,** since the implementations disagree about malformed
   documents (they were made to agree first, by `tests/differential/dynamic_malformed.quest`), and its last step had no
   number for "close enough".

What was taken from it: the serializer in Quest, and the list of what native code must allow.

### 8.2. One Type Table, and Nothing Else

Share `util/dynamicTypes` between the interpreter and WebAssembly, move WebAssembly's reading onto
`util/json`, and leave the C alone, or have it call a Quest closure for the canonical table in the middle of
`extern` (a function value is a `QClosure *`, and C can call one, though none in the runtime does).

Not chosen as the plan, since it leaves every fault of the C but one. Both halves were made all the same, as the plan's
steps 2 and
9; the WebAssembly half was:

- **Writing:** `addNode` fills the library's `Node`, and `sameShape`, `classOf`, `visit`, `canonicalize`,
  `writeRef`, and `writeTable` go (about 190 lines), with a quadratic table gone with them.
- **Reading:** `intern` reads with `json.read(rd parsingDynamic)`, the module's own JSON goes (about 290 lines),
  and `readTypes` makes descriptors from `readTable`'s nodes. This is what would make WebAssembly refuse `1-2`.

### 8.3. The Interpreters on the Same Serializer

One serializer for the self-hosted interpreter and compiled code. For it: one of everything, and the same answer
in every mode. Not chosen:

- **Making types doesn't fit one interface.** Descriptors are reserved and then filled, so a recursive type is a
  cycle in memory. The interpreter's reader builds `types/model` terms, where recursion is a binder.
- **Values differ in kind.** The interpreter's say what they are; compiled code's are words read by plans of
  offsets, which mean nothing to `values/model`.
- **Two value models in one program.** The self-hosted compiler is compiled code, so its binary would hold both.
  The library's variants choose a module's implementation by target, not by who imports it, so the serializer
  would take its operations as a record of functions, and every slot read would be an indirect call.
- **`.qi` files ride on the interpreter's.** A fault in a shared serializer would break building the compiler.
- **The bootstrap keeps Python** either way.
- **Less cross-checking.** Independent implementations hold each other to the format. That is what found that the
  implementations disagreed about malformed documents.
- **Neither interpreter runs an unsound module,** so `dynamic` stays a builtin there whatever is shared.

The interpreter does share the type table, which is the part that has no value model in it.

### 8.4. Repairing the C

Give `QPtrTable` buckets that grow, hash `quest_tg_ref`'s and `quest_tg_canonicalize`'s searches and the ids, and
fix the faults a review of it found. Perhaps 150 lines, no new interface, no risk to the collector.

Not chosen as the whole answer: it leaves the type's work at every value, the tree, the hold, nothing kept between
calls, and 2,174 lines of C reading untrusted text. The faults were fixed all the same, before the C was measured as the
baseline
(benchmarks.md §53), and this was what would have been done had the writer in Quest been slower.

### 8.5. Plans as Closures, or as Generated Code

- **Closures:** a Quest function a type, built by combinators from its parts'. An indirect call a child where data
  has a load and a branch; a function a walk, so three a type; a cell to tie a recursive type's knot. Neither is
  clearly faster, and data is simpler.
- **Generated code:** the compiler emits a writer and a reader for each type. Faster in kind, with offsets as
  constants. But a dynamic value's type is known where it was packed and not where `extern` is called, and a type
  from a document has no generated code at all, so plans would remain as the fallback. A compiler feature, worth
  considering only if a measurement shows the branch; none has (benchmarks.md §54 to §56).

### 8.6. Reading at an Expected Type

`internAs(:A rd)`: the compiler generates a reader for `A`, the document's table is checked against `A`'s nodes,
and the value is built by ordinary constructors. No unsound code, no plan, and the fastest of all.

Not chosen, since it changes what reading means. `intern` gives a value of the document's own type, which may have
fields `A` doesn't, and `dynamic.be(:A …)` views it at `A` with those fields still there. Read at `A`, they are
dropped. It could be added beside `intern` later.

### 8.7. Designed and not made

- **A loop over a value's last part.** No implementation reads or writes a list of a million cells: each recurses a
  cell. The design had the scan for sharing loop on the last part; `extern` keep the closing brackets it owes on a
  stack of bytes on the heap; and `intern` read into a place, an object and an offset, so that a last part's read was
  given its parent's slot and the parent was left only its closers to check. Not made: the walks recurse a level of
  the value as the C did, and a value nested deep enough ends with `runtime.stackOverflow` (the user,
  2026-12-02), which in compiled code ends the process and is not caught (exceptions.md §6). The place and the stack are work at every value for the sake of the deep ones; they
  would be measured on the benchmark's small values first.
- **A plan's word in each descriptor.** An earlier form put the plan of a descriptor made at run time in the
  descriptor. The compiler's descriptors are `static const`, so the word would have added 8 bytes to every one of
  them for nothing, the runtime would have had to tell the two kinds apart before every write, the descriptor's layout
  would have had to trace the word, and the ABI would have changed. The cache by address, bounded at 4,096 entries,
  needs none of that.
- **Emptying the table caches when an abstract type is registered.** In a session a module may be loaded after a
  value of its type was read, when the type was unlinked, and a table kept from before would give the unlinked
  name's descriptor. Not made as designed, since nothing tells Quest code of a registration: the reader keeps a
  table that has an abstract type without its descriptors, and makes them for each document; the writer keeps a
  type's table text with its plan, and a descriptor's representation does not change once it is made.
