# Benchmarks

Quest has two sets of benchmarks:

- **The MLton suite** (`benchmarks/mlton`): the 46 Standard ML programs of MLton's benchmark suite, each converted to
  Quest, with a runner that checks each conversion's output against the original's and times both. It measures how
  fast Quest programs run against a mature optimizing compiler for a similar language, and it is where Quest's
  performance is tracked (§3).
- **The C backend's measurements** (`tests/perf`): a few small programs that cross polymorphic boundaries or use
  records and variants in hot loops, and the time the backend takes to generate C, for checking that a change to the
  backend does not slow it or its output (`python tests/perf/measure.py`, compared with `tests/perf/baseline.json`).

This document describes the MLton suite, records the baseline taken on 2026-10-28, lists what profiling the slowest
benchmarks found and what could be done about it, compares the C and arm64 backends (§4 to §6), measures the inliner
(§7), options as values, escape analysis, and the JIT (§8 to §10), times every backend and the inliner's settings at one
commit (§11), measures the Jupyter kernel's interrupt checks (§12), times the SSA's backends after the arm64 review
(§13), measures the SSA's loops of accumulated recursion and mutual tail calls (§14), times the library's
arbitrary-precision integers (§15), measures the collector's steps (§16 to §19) and those closing part of the gap to
MLton (§20), compares the C and arm64 backends again and records the switch of the default to arm64 (§21), records the
arm64-built compiler's gap to the C-built one narrowed (§22), times the reuse of a case binder's box (§23), keeps
the arm64 performance review (§24), measures the compiler compiled to WebAssembly, and the MLton suite on it
(§25), measures the strings work (§26), times every backend, WebAssembly included, at one commit (§27),
measures the collections tuned on the compiler (§28), the compiler on `util/json` (§29), scalar replacement
through a loop's parameters (§30), character I/O without a lock per character (§31), one object per closure (§32),
ssac's `volatile` locals (§33) and adapter closures made once (§34), times every backend again, arm64 whole
program included (§35), measures what inlining three library modules into their importers would gain (§36),
makes whole program as fast as unit by unit (§37), counts where the median programs' instructions go against
MLton's (§38), takes one-block large objects from the collector's free list (§39), counts the first fixes for
the median programs (§40), times them, with two regressions the timing found and fixed (§41), inlines three
library modules into their importers (§43), makes loops in recursive form loops in the SSA (§44), times the
ssac-built compiler against the arm64-built one (§45), decides null tests of new objects (§46), and profiles the
ssac-built and arm64-built compilers (§47). Later sections are named by their headings; the last
is the C serializer of dynamic values, before its move to Quest (§53).

> **tensor changed on 2026-11-06 (§1.4).** Both its original and its conversion now use each operation's result and
> no longer print timings. Until then MLton removed the work, so tensor's times before that date, MLton's 0.03 s in
> the 2026-10-28 baseline above all, measure a different program from the one in the tree, and MLton's must be taken
> again before tensor's ratio means anything.

## 1. The MLton suite

`benchmarks/mlton/README.md` describes the suite: where the originals come from, how they were converted, how the
conversions are checked, and the two programs (fxp and merge) left out. In short:

- Each `NAME.quest` is a conversion of `sml/NAME.sml`, keeping its algorithms, data structures, and order of
  operations. A program does its work n times, n being its first argument.
- `expected/` holds the originals' output (standard output, exit status, and the files they write) as MLton-compiled
  programs produce it at count 1. A conversion must match it byte for byte.
- MLton's counts (`COUNTS` in `run.py`) make each original run for 30 to 45 seconds on its authors' machine in 2022.

### 1.1. Running

`run.py` builds the conversions with a Quest compiler (`./quest`, the self-hosted one, unless `--compiler` names
another, such as `./questboot`) and the originals with `mlton`, and runs each program in a scratch directory holding a
copy of `DATA/`.

| Command | What it does |
|---|---|
| `run.py check [NAME...]` | Runs each conversion at count 1 and compares its output with `expected/` |
| `run.py time [NAME...]` | Times each conversion at MLton's count times `--scale`, or at `--count` |
| `run.py report FILE...` | Summarizes times recorded with `--results` (§1.2) |
| `run.py reference [NAME...]` | Rebuilds the originals and records their output in `expected/` again |

Options of `time` (and, where they apply, `check`):

| Option | Effect |
|---|---|
| `--compiler PATH` | The Quest compiler that builds (or interprets) the conversions |
| `--backend B` | Builds the conversions with backend `B` (`c`, `ssac`, or `arm64`; [arm64.md](arm64.md)), into a build directory of its own; `time` reports each build's seconds |
| `--interpret` | Runs each conversion in the compiler's tree-walking interpreter (`--stop-after interpret`) instead of building it |
| `--jit` | Runs each conversion on the compiler's JIT (`--jit`, [jit.md](jit.md)) instead of building it, each run compiling it again |
| `--mlton` | Also times the original, and prints the ratio |
| `--mlton-only` | Times only the original |
| `--scale S`, `--count N` | Runs at MLton's count times S (default 1), or at N |
| `--runs R` | Times each program R times (default 1); the median is reported |
| `--timeout T` | Seconds a run may take (default 3600); a run that takes longer ends that program's runs |
| `--results FILE` | Appends each program's times to FILE as a JSON line |
| `--clean` | Removes `benchmarks/mlton/.build/` before building anything (also for `check` and `reference`) |

A run at count 1 is also checked against `expected/`, and one that prints the wrong output is recorded with the first
line of its standard error and ends that program's runs. Builds (not timed) go to `benchmarks/mlton/.build/`.

That build tree's unit caches don't notice a change to the compiler, so a run after one can link units the old
compiler built. Pass `--clean` to the first command of any measurement (or check) taken after the compiler has changed;
the commands below do.

### 1.2. Reports

`run.py report` reads the JSON lines that `--results` wrote, from any number of files, and prints a Markdown table for
each Quest system (a compiler, or a compiler's interpreter): each benchmark's count, MLton's median time and the
system's at that count, their ratio, and the geometric mean of the ratios. `--exclude NAME,...` adds a second mean
without those benchmarks. A run that timed out shows as `>T`, its ratio a lower bound, and makes the mean a lower
bound; one that printed the wrong output shows as failed and counts in no mean. A later entry for a benchmark,
system, and count replaces an earlier one, so a benchmark can be timed again and appended.

### 1.3. The topline metric

**The geometric mean, over all the benchmarks, of the ratio of the self-hosted compiler's time to MLton's**, each
timed at the same count. Lower is better; 1 means as fast as MLton. A geometric mean weights a factor of two the same
on every benchmark, however long it runs. Four benchmarks' ratios say less about either compiler than about which one
removed work the other did (§2.3), so the mean without them is reported beside it. tensor was one of them until
2026-11-06 (§1.4).

### 1.4. Changes to the suite

- **tensor, 2026-11-06: the results are used, and the timings are not printed.** The original (`sml/tensor.sml`)
  timed each operation, 20 or 4 repetitions of it on a square tensor of 100 to 500 a side, and printed the average
  milliseconds and nothing else; each result went unused. MLton removed the work: the original took 0.02 s of
  processor time at the suite's quarter count of 2, and every time it printed was 0. The conversion did all the work,
  as Quest's compilers do not remove a call whose result is unused, so tensor's ratio was 3,337 in the 2026-10-28 baseline and 554 to 1,234 in the last suite.
  Both now add each result's element [1,2] to a sum per operation and print the sums in place of the times (40, 20,
  and 20 for `+`, `*`, and `/`, and 4 times the size for the contractions `+*` and `*+`), and `expected/tensor.out`
  was recorded again. MLton then takes 7.92 s at count 2 (load 13.7), the contractions about 120 to 150 ms a call at
  500 a side, as many as before: it does each call, and hoists none out of the loop. Against that, the last suite's
  Quest times (§19 for C and arm64, §17 for ssac, processor time) put tensor at about 4.1 through C, 1.8 through ssac,
  and 2.1 through arm64. **Times of tensor before this change, Quest's and MLton's, are of the old program:** compare
  only times taken after it, and take MLton's again (`run.py time --mlton-only --scale 0.25 tensor`, appended to the
  results reported, replaces the 2026-10-28 baseline's) before reporting tensor's ratio.

## 2. Baseline (2026-10-28)

### 2.1. How it was taken

| | |
|---|---|
| Machine | Apple M1 Max (8 performance and 2 efficiency cores), 64 GB, macOS 26.6.2 |
| MLton | 20241230 |
| C compiler | Apple clang 21.0.0, at `-O2`, as both Quest compilers invoke it |
| Collector | Boehm-Demers-Weiser 8.2.12 (Homebrew `bdw-gc`) |
| Quest | `7551249b` (ABI 49, with `_setjmp` exceptions); the conversions as of `47b5a20c` |

The self-hosted compiler is `./quest` (stage 2, seeded from the bootstrap), and the bootstrap `./questboot`. When these
times were taken, they were `./questc` and `./quest`, and the baselines and the tables below name the systems so
(`questc`, `questc interpret`, and `quest interpret`, the bootstrap's). Each system ran each benchmark three times, and
each time is the median of the three.

- **Compiled:** MLton and `./quest` at a quarter of MLton's counts (`--scale 0.25`), so that most of MLton's runs take
  2 to 14 seconds, one benchmark at a time (MLton's three runs, then Quest's) on an otherwise idle machine.
- **Interpreted:** `./questboot --stop-after interpret` (the bootstrap's interpreter, in Python) and
  `./quest --stop-after interpret` (the self-hosted one, compiled) at count 1, the least a program can do, with a
  10-minute timeout, against MLton at count 1. Their times include parsing and type checking the program, and MLton's
  at count 1 are dominated by process startup for the benchmarks whose single iteration is short, so these ratios are
  rough; at ratios in the hundreds or thousands, the difference does not matter. The two interpreters ran side by
  side.

The times are in `benchmarks/mlton/baselines/2026-10-28/`, one file per command below, so that a later
measurement can be reported beside them. To take them again (into a directory of your choosing, here `new/`):

```bash
cd benchmarks/mlton
./run.py time --clean --mlton --compiler ../../quest --scale 0.25 --runs 3 --timeout 1800 --results new/compiled.jsonl
./run.py time --mlton-only --count 1 --runs 3 --results new/mlton-count1.jsonl
./run.py time --interpret --compiler ../../quest --count 1 --runs 3 --timeout 600 --results new/quest-interpret.jsonl
./run.py time --interpret --compiler ../../questboot --count 1 --runs 3 --timeout 600 --results new/questboot-interpret.jsonl
./run.py report new/*.jsonl --exclude fib,tailfib,tak,tensor
```

The topline alone takes about two and a half hours (the first command); the interpreters take several more.

### 2.2. Summary

| System | Geometric mean of time / MLton's | Benchmarks that ran |
|---|---|---|
| Self-hosted compiler (`./quest`) | **5.05**; 6.49 without fib, tailfib, tak, and tensor | all 46 |
| Self-hosted interpreter (`./quest --stop-after interpret`) | 557 on the 8 that both interpreters finish; >1246 on the 17 that finish or time out | 9 finish, 8 time out, 29 fail |
| Bootstrap interpreter (`./questboot --stop-after interpret`) | 2453 on the 8 that both interpreters finish; >2052 on the 20 that finish or time out | 8 finish, 12 time out, 26 fail |

The self-hosted compiler's programs take about five times MLton's time. The interpreters cannot run most of the suite
(§2.4); where both run, the self-hosted interpreter is 4.4 times as fast as the bootstrap's (2.8 to 5.2).

### 2.3. The self-hosted compiler

Times in seconds; n is a quarter of MLton's count.

| Benchmark | n | MLton | questc | Ratio |
|---|--:|--:|--:|--:|
| barnes-hut | 8192 | 4.18 | 19.25 | 4.61 |
| boyer | 3072 | 5.14 | 39.99 | 7.77 |
| checksum | 3072 | 9.59 | 344.21 | 35.9 |
| count-graphs | 3 | 4.22 | 27.29 | 6.47 |
| DLXSimulator | 2 | 4.37 | 22.03 | 5.04 |
| even-odd | 6 | 3.74 | 0.94 | 0.25 |
| fft | 4 | 3.83 | 5.92 | 1.55 |
| fib | 8 | 14.17 | 0.51 | 0.036 |
| flat-array | 12288 | 7.79 | 44.74 | 5.74 |
| hamlet | 96 | 9.91 | 30.42 | 3.07 |
| imp-for | 1024 | 3.89 | 61.60 | 15.8 |
| knuth-bendix | 768 | 8.56 | 79.44 | 9.28 |
| lexgen | 384 | 3.18 | 9.24 | 2.90 |
| life | 8 | 7.55 | 26.82 | 3.55 |
| logic | 64 | 6.46 | 29.13 | 4.51 |
| mandelbrot | 2 | 2.96 | 33.14 | 11.2 |
| matrix-multiply | 48 | 4.84 | 25.23 | 5.21 |
| md5 | 3 | 7.27 | 92.27 | 12.7 |
| mlyacc | 768 | 5.59 | 15.97 | 2.85 |
| model-elimination | 1 | 7.24 | 42.98 | 5.94 |
| mpuz | 32 | 4.29 | 53.19 | 12.4 |
| nucleic | 1024 | 4.42 | 8.74 | 1.98 |
| output1 | 3 | 6.49 | 53.72 | 8.28 |
| peek | 48 | 2.24 | 334.39 | 149.3 |
| pidigits | 1024 | 0.82 | 35.10 | 42.8 |
| psdes-random | 6 | 11.31 | 112.84 | 9.98 |
| ratio-regions | 384 | 0.95 | 20.35 | 21.4 |
| ray | 384 | 6.07 | 23.16 | 3.81 |
| raytrace | 24 | 6.20 | 11.08 | 1.79 |
| simple | 256 | 10.24 | 18.20 | 1.78 |
| smith-normal-form | 48 | 4.03 | 764.13 | 189.5 |
| string-concat | 64 | 1.72 | 11.49 | 6.68 |
| tailfib | 128 | 2.74 | 0.01 | 0.003 |
| tailmerge | 6144 | 5.17 | 50.64 | 9.79 |
| tak | 8 | 12.82 | 0.61 | 0.047 |
| tensor | 2 | 0.03 | 86.81 | 3337 |
| tsp | 4 | 3.74 | 12.40 | 3.32 |
| tyan | 96 | 5.15 | 16.88 | 3.28 |
| vector-rev | 24 | 3.49 | 11.23 | 3.22 |
| vector32-concat | 12 | 2.33 | 5.22 | 2.24 |
| vector64-concat | 8 | 1.88 | 3.57 | 1.90 |
| vliw | 256 | 5.02 | 15.96 | 3.18 |
| wc-input1 | 4096 | 8.95 | 80.30 | 8.97 |
| wc-scanStream | 8192 | 5.30 | 197.02 | 37.2 |
| zebra | 16 | 2.49 | 64.81 | 26.0 |
| zern | 4096 | 3.12 | 9.59 | 3.07 |

Four ratios measure which compiler removed work rather than how fast either runs it:

- **fib, tak, and tailfib**: each iteration computes the same pure function of the same constants, and clang computes
  it once and hoists it out of the loop: the conversions take the same time at count 1, 8, and 64. Per call, Quest is
  still faster on fib (0.70 seconds for fib 41 against MLton's 1.78), whose recursion clang partly turns into a loop
  and whose additions MLton checks for overflow.
- **tensor**: its operations produce results nothing uses, and MLton removes the work; the conversion does all of it.
  The suite changed tensor on 2026-11-06 so that both use the results (§1.4).

even-odd is genuinely faster in Quest (0.16 seconds an iteration against MLton's 0.64): clang turns the mutual
recursion into a loop. The time scales with the count.

### 2.4. The interpreters

Times in seconds at count 1. A failure is the interpreter's error: **stack overflow** is `stack.overflow`, raised
when more than 1000 calls are active (§3.9), which the conversions' recursive loops reach at once; **type application
bug** is the mis-evaluation of §3.9; raytrace catches every exception, as its original does, so its overflow shows only
as the image it does not write. The bootstrap interpreter reaches the 10-minute timeout on life, md5, and tsp before
it reaches the depth that overflows the self-hosted one. Ratios against MLton at count 1 overstate the gap where MLton's
time is mostly process startup (0.01 seconds).

| Benchmark | MLton | questc interpret | Ratio | quest interpret | Ratio |
|---|--:|--:|--:|--:|--:|
| barnes-hut | 0.01 | 0.17 | 27.0 | 0.79 | 124.3 |
| boyer | 0.01 | 9.23 | 884.9 | 25.75 | 2468 |
| checksum | 0.01 | stack overflow |  | stack overflow |  |
| count-graphs | 1.42 | >600 | >422.4 | >600 | >422.4 |
| DLXSimulator | 2.22 | stack overflow |  | stack overflow |  |
| even-odd | 0.64 | stack overflow |  | stack overflow |  |
| fft | 1.02 | stack overflow |  | stack overflow |  |
| fib | 1.78 | >600 | >337.8 | >600 | >337.8 |
| flat-array | 0.01 | 17.12 | 2090 | 77.52 | 9465 |
| hamlet | 0.22 | type application bug |  | type application bug |  |
| imp-for | 0.01 | 82.75 | 7396 | 402.94 | 36011 |
| knuth-bendix | 0.02 | stack overflow |  | stack overflow |  |
| lexgen | 0.02 | stack overflow |  | stack overflow |  |
| life | 0.95 | stack overflow |  | >600 | >629.7 |
| logic | 0.09 | stack overflow |  | stack overflow |  |
| mandelbrot | 1.47 | stack overflow |  | stack overflow |  |
| matrix-multiply | 0.10 | stack overflow |  | stack overflow |  |
| md5 | 2.43 | stack overflow |  | >600 | >247.1 |
| mlyacc | 0.02 | type application bug |  | type application bug |  |
| model-elimination | 7.23 | type application bug |  | type application bug |  |
| mpuz | 0.14 | >600 | >4396 | >600 | >4396 |
| nucleic | 0.01 | 12.41 | 1320 | 49.58 | 5276 |
| output1 | 2.17 | stack overflow |  | stack overflow |  |
| peek | 0.05 | >600 | >11880 | >600 | >11880 |
| pidigits | 0.01 | 1.12 | 175.1 | 5.89 | 918.6 |
| psdes-random | 4.24 | stack overflow |  | stack overflow |  |
| ratio-regions | 0.01 | 0.18 | 27.8 | 0.85 | 131.5 |
| ray | 0.02 | stack overflow |  | stack overflow |  |
| raytrace | 0.27 | no output file |  | no output file |  |
| simple | 0.05 | stack overflow |  | stack overflow |  |
| smith-normal-form | 0.09 | stack overflow |  | stack overflow |  |
| string-concat | 0.03 | stack overflow |  | stack overflow |  |
| tailfib | 0.03 | 116.75 | 3875 | 591.86 | 19642 |
| tailmerge | 0.01 | stack overflow |  | stack overflow |  |
| tak | 1.62 | >600 | >369.6 | >600 | >369.6 |
| tensor | 0.01 | >600 | >41174 | >600 | >41174 |
| tsp | 1.09 | stack overflow |  | >600 | >549.6 |
| tyan | 0.06 | 174.73 | 2957 | >600 | >10154 |
| vector-rev | 0.16 | >600 | >3743 | >600 | >3743 |
| vector32-concat | 0.20 | stack overflow |  | stack overflow |  |
| vector64-concat | 0.24 | stack overflow |  | stack overflow |  |
| vliw | 0.03 | type application bug |  | type application bug |  |
| wc-input1 | 0.04 | stack overflow |  | stack overflow |  |
| wc-scanStream | 0.04 | stack overflow |  | stack overflow |  |
| zebra | 0.16 | >600 | >3637 | >600 | >3637 |
| zern | 0.01 | stack overflow |  | stack overflow |  |

## 3. Where the time goes, and what to do about it

Twenty benchmarks were profiled with macOS `sample`: those with the worst ratios (above 10, leaving out tensor, whose
ratio is MLton's doing, and md5, studied through its C and §3.3's experiment instead) and ten others. Their
generated C was read, and the promising remedies were tried by hand on copies of the runtime or of the generated C,
each checked to print what `expected/` holds. The findings, roughly in order of how much they would move the topline:

### 3.1. Allocation goes through libgc's general entry

Every allocation calls `GC_malloc` in the libgc dylib, which finds its thread's free lists with `pthread_getspecific`,
through two dyld stubs. In peek, zebra, wc-scanStream, tailmerge, ratio-regions, count-graphs, mpuz, mandelbrot, and
imp-for, the allocation entry alone (`GC_malloc_kind`, `pthread_getspecific`, the stubs) is a quarter to a half of all
samples, and collection (`GC_mark_from`, `GC_build_fl`, `GC_reclaim_generic`) another 10 to 25 percent. MLton
allocates by bumping a pointer, and collects a small nursery. The share of each profile's samples in allocation and
collection (libgc, its thread lookup, and clearing new memory), and in the causes of §3.4 and §3.5:

| Benchmark | Allocation and collection | Thread-local access | `_setjmp` | stdio locking |
|---|--:|--:|--:|--:|
| tailmerge | 90% | | | |
| ratio-regions | 87% | | | |
| logic | 81% | | | |
| wc-scanStream | 77% | | | |
| mandelbrot | 75% | | | |
| zebra | 73% | | | |
| hamlet | 70% | | | |
| peek | 69% | | | |
| barnes-hut | 65% | | | |
| knuth-bendix | 61% | 9% | 4% | |
| count-graphs | 56% | 5% | 3% | |
| boyer | 50% | 8% | 4% | |
| imp-for | 50% | | | |
| mpuz | 49% | | | |
| checksum | 28% | | | |
| pidigits | 12% | | | |
| flat-array | | | 70% | |
| output1 | | | | 93% |
| wc-input1 | | | | 85% |
| smith-normal-form | | | | |

This is the largest single cost in the suite, in the middle of the table (hamlet, logic, barnes-hut) as much as at
its end.

- **A per-size free-list cache in the runtime** (tried): `quest_alloc` pops an object from a list for its size class
  (16-byte granules up to 256 bytes), refilled by `GC_malloc_many`, which libgc provides for this; only larger
  objects call `GC_malloc`. The common case becomes a few inline instructions. Measured (count, seconds before and
  after): peek 12, 89.6 to 53.5; zebra 8, 34.8 to 26.4; wc-scanStream 4096, 102.9 to 75.7; tailmerge 3072, 29.6 to
  21.0; ratio-regions 192, 2.95 to 2.05; knuth-bendix 384, 44.1 to 33.6; mandelbrot 1, 17.7 to 11.6; imp-for 512, 32.5
  to 27.6; nucleic 1024, 9.6 to 8.7. The cache must be per thread if Quest gains threads, and its objects are kept
  alive until used.
- Linking libgc statically removes the stubs. A generational or bump-allocating collector is the larger step that
  would close the rest of the gap.

*Done* differently (2026-11-04 to 2026-11-05, §16 to §19): Quest's own collector ([collector.md](collector.md))
replaced libgc, allocating by bumping a pointer through a block's holes.

### 3.2. Local functions allocate their closures, and call themselves through them

A local function that captures variables is a heap-allocated environment plus a heap-allocated closure, created each
time its definition is evaluated, even when it is only ever called directly and never escapes. mandelbrot creates one
for its innermost loop at every point of the grid; checksum and md5 create one for a three-line helper at every word
read; imp-for's `forLoop` allocates three objects each call. And a recursive local function calls itself through its
own closure (`((T (*)(...))(l_loop->fn))(l_loop->env, ...)`), so clang cannot turn the recursion into a loop.

- **Non-escaping closures on the stack, or lambda-lifted** (tried by hand on mandelbrot): with the environment and
  closure of `loop3` on `loop2`'s stack, mandelbrot at count 1 went from 18.1 to 11.2 seconds. Lambda lifting (passing
  the captured variables as arguments) does the same without the stack frame.
- **Self tail calls of known functions as jumps** (tried by hand on mandelbrot): with the stack closure, `loop2`'s
  tail call to itself was no longer a tail call (the closure's address is taken), so each point added a stack frame;
  compiling the self tail call as a jump to the top of the function took it from 11.2 to 3.7 seconds (MLton: 1.47).
  The IR knows which calls are calls of the function itself; making them direct calls (`qf_loop(env, ...)`) already
  lets clang make the loop when nothing else stands in the way, and a jump does it always. Calling the function
  directly alone, with the heap closure, gained 4 percent.
- **One allocation per closure**: the closure and its environment can be one object (the code pointer as the
  environment's first word), halving closure allocations everywhere.

*Done* in part: the inliner and contification (§7, [ir.md](ir.md) §8.6) turn such local loops into loops (mandelbrot
0.15 of its time through C), the arm64 backend makes self tail calls jumps ([arm64.md](arm64.md) §3.7), and escape
analysis (§9) removes allocations that do not leave their function, and a closure and its environment are one
object (§32).

### 3.3. Nothing is inlined across modules

The library's small operations (`word.add`, `word.andBits`, `word.shift`, `ascii.val`, `string.getChar`, `real.int`)
are calls into other translation units, often two deep (`qv_word_shift` calls `quest_word_shift_val`), and a function
exported by a module is called through its closure in a global (`qv_util__maybe_none` calls `g_none_3->fn`). checksum
makes about eight calls per byte. Building a whole program and the runtime with `-flto` (tried): md5 at count 1 went
from 33.1 to 19.8 seconds, checksum at count 64 from 7.7 to 5.4. Defining the primitive operations as `static inline`
functions in the runtime header, and calling an imported module's functions directly rather than through their
closures, would get most of this without LTO. Quest has no inliner of its own, which also hurts higher-order code
such as imp-for, where MLton inlines `forLoop` and its arguments into straight loops.

**Done in part (ABI 50, and 51 for the table):** the self-hosted compiler now calls a standard library function that its
module defines as an external C function directly, from a table of them built into the compiler, rather than through the
module's wrapper and closure, and the word module's primitives are `static inline` in the runtime header
([c-representation.md](c-representation.md) §6.2). Measured against the compiler before it, alternately, at a tenth of
the suite's counts on a loaded machine (two runs each):

| Benchmark | Before (s) | After (s) |
| --- | --: | --: |
| md5 | 32.3, 34.0 | 9.5, 9.6 |
| checksum | 167.4, 163.6 | 74.3, 67.5 |
| psdes-random | 61.5, 74.8 | 33.5, 26.9 |
| DLXSimulator | 14.1, 14.1 | 14.9, 13.3 |

md5 gained more than LTO gave it. The compiler's own build (`-j 8`, from nothing) went from 37 and 36 seconds to 26
and 26. Calls of exported Quest functions (`qv_util__maybe_none`) still go through closures, and nothing is inlined
that is not a runtime primitive. The self-hosted compiler (2026-10-31, §7) since calls exported functions directly,
and inlines across modules in whole programs ([ir.md](ir.md) §8.6).

### 3.4. Character I/O locks the stream for every character

`reader.getChar` and `reader.more` call `fgetc`, and `writer.putChar` calls `fputc`, each of which locks and unlocks
the stream (and reads `errno`): two thirds of wc-input1's and output1's samples. Using `getc_unlocked` in the reader
(tried) took wc-input1 at count 2048 from 42.5 to 8.5 seconds, about twice MLton's time. `putc_unlocked` in the
writer should do the same for output1.

Done in §31: wc-input1 13 and output1 8 times as fast.

### 3.5. Each try costs a `_setjmp`

Since `7551249b`, a try no longer makes system calls, but `_setjmp` saves every callee-saved register, through a dyld
stub. flat-array has a try in its innermost loop and spends 69 percent of its time in `_setjmp`; knuth-bendix, boyer,
and model-elimination raise and catch constantly. Options:

- A smaller jump buffer saved inline (the frame and stack pointers and the resume address, letting the compiler save
  only the registers live across the try): clang's `__builtin_setjmp` does this, but not for arm64 (tried), so it
  would be a few lines of assembly per target.
- Not installing a handler when the body cannot raise, and compiling a raise whose handler is in the same function as
  a jump (which inlining, §3.3, would make common).
- The exception state is `_Thread_local`, which on macOS is a call to `_tlv_get_addr` at every try and raise (7
  percent of knuth-bendix's samples). With plain globals (tried): knuth-bendix 44.3 to 40.1 seconds, boyer 10.9 to
  10.1, model-elimination 47.2 to 46.1. Quest programs have one thread.

*Done* for native code: an arm64 `try` stores where to resume instead of calling `_setjmp` ([arm64.md](arm64.md)
§3.6). C's `try` still calls `_setjmp`. The exception state stayed thread-local in both until §48 made it global.

### 3.6. Payload-free option cases allocate

`option none of T end` allocates an object holding only its tag every time (`maybe.none` in peek and zebra, `nil` in
every list). A case with no payload could be one shared constant per option type, if nothing observes the identity of
an option value. *Done* in part (2026-11-01, [extensions.md](extensions.md), "Options as Values", §8): such cases are
constants compared by case; `maybe.some`'s box remains (holding it as a pointer was dropped on 2026-11-19).

### 3.7. Arbitrary-precision integers are slow in the suite's library

pidigits (43 times MLton's time) and smith-normal-form (190 times) spend almost all their time in `support/intinf`,
the suite's own bignums in Quest: base 10^9 limbs in arrays of 64-bit `Int`, every result a new array. MLton's
`IntInf` is GMP, with 64-bit limbs and hand-written loops, and keeps values that fit in a word unboxed, so most of
smith-normal-form's arithmetic never reaches GMP. The generated loops are already tight (clang divides by the base by
multiplying by its reciprocal: making `base` a literal changed nothing, tried); the gap is the representation. A
native bignum in the runtime (GMP, or 32-bit limbs with 64-bit intermediate products) with a small-value fast path
would close most of it, for these two benchmarks only. *Done* differently (2026-11-04, §15): the library's
`util/bignum`, in Quest on 64-bit limbs with `word.mulHi`, replaced `support/intinf`, and the two programs take 14 and
17 times MLton's time through C.

### 3.8. Not opportunities

- Real arithmetic checks each result for NaN; removing the checks from mandelbrot's loops changed nothing (tried).
- Top-level immutable bindings are C globals, but clang folds a global stored only with a constant (§3.7).

### 3.9. The interpreters

When the baseline was taken, neither interpreter implemented tail calls. Both stop a program that has more than 1000
calls active with `stack.overflow` (`MAX_CALL_DEPTH`, `primitives.maxCallDepth`), as a portable stand-in for the
native stack. The conversions keep the originals' recursive loops, so most of the suite overflowed when interpreted
(§2.4). When the baseline was taken, both interpreters
also mis-evaluated a function whose type parameters are followed by an empty value-parameter list (`let f(A::TYPE)():
Int = 3`, called as `f(:Int)()`), which stopped hamlet, mlyacc, model-elimination, and vliw (the tables' "type
application bug"). Since that was fixed, hamlet, mlyacc, and vliw overflow in both interpreters, and model-elimination
reaches the 10-minute timeout.

**With tail calls** (2026-11-24, `53b867f6`; [interpreter.md](interpreter.md) §3.3), every interpreter runs a call
in tail position without adding to the calls active. Each conversion was run once at count 1, with a 2-minute timeout
rather than §2.4's 10 minutes, so the timeouts here are not comparable to §2.4's:

| Interpreter | Finish | Time out (2 min) | Overflow | At the baseline (finish / time out / fail, 10 min) |
|---|--:|--:|--:|---|
| Self-hosted (`./quest --stop-after interpret`) | 17 | 22 | 7 | 9 / 8 / 29 |
| Bootstrap (`./questboot --stop-after interpret`) | 11 | 32 | 3 | 8 / 12 / 26 |

- **Now finish in the self-hosted interpreter:** checksum, lexgen, mlyacc, string-concat, tailmerge, tyan,
  wc-input1, wc-scanStream, and zern. barnes-hut, boyer, flat-array, imp-for, nucleic, pidigits, ratio-regions, and
  tailfib finished before, and imp-for and tailfib now in under a tenth of their time (18.9 and 37.4 seconds).
- **Still overflow, from recursion that is not a tail call:** DLXSimulator, hamlet, knuth-bendix, logic, ray, simple,
  and vliw. The bootstrap interpreter, about ten times slower, times out on four of these first.

Every other program runs until the timeout, so running the whole suite interpreted now needs time rather than a
deeper limit.

### 3.10. The conversions

Three conversions parsed hexadecimal word constants from strings each time they ran (`hex("d76aa478")`), where MLton
folds the literal at compile time; md5 spent three quarters of its time parsing them (52.8 times MLton's time, 12.7
after `47b5a20c` wrote them in decimal). peek's original keeps a property list as a list of exceptions, each declaring
a fresh exception constructor; Quest's exceptions are not values a list can hold, so the conversion uses closures that
fill a cell instead, which allocates more than the original does.

## 4. The backends compared (2026-10-30)

Linear scan ([arm64.md](arm64.md) §3.8) asked for dated run and compile times for both backends; these are the
first. They show what the arm64 backend's code cost before interval splitting (§3.8 of arm64.md, as built: one
range per value, spilled whole; promotion and tail calls in).

### 4.1. How they were taken

The machine, MLton, clang, and collector are §2.1's. Quest was `074bc251` (ABI 55, native `try` for arm64, the C
backend still `_setjmp`); the conversions were §2.1's. Both systems are `./quest`, the conversions built with
`--backend c` and `--backend arm64`, at a quarter of MLton's counts, **one run each** (not three), the C pass first
and then arm64, one benchmark at a time. The machine was not otherwise busy, but this session was editing files
meanwhile. MLton's times are the 2026-10-28 baseline's (§2), which were taken at the same counts. The times are in
`benchmarks/mlton/baselines/2026-10-30/`:

```bash
cd benchmarks/mlton
./run.py time --clean --backend c --scale 0.25 --timeout 1800 --results new/quest-c.jsonl
./run.py time --backend arm64 --scale 0.25 --timeout 1800 --results new/quest-arm64.jsonl
./run.py report baselines/2026-10-28/compiled.jsonl new/quest-*.jsonl --exclude fib,tailfib,tak,tensor
```

### 4.2. Summary

| System | Geometric mean of time / MLton's | Run time, all 46 | Build time, all 46 |
|---|---|---|---|
| `./quest --backend c` | **5.24**; 6.12 without fib, tailfib, tak, and tensor | 44.0 min | 31.1 s (median 0.3 s) |
| `./quest --backend arm64` | **11.62**; 11.77 without them | 80.8 min | 27.4 s (median 0.3 s) |
| `./quest` on 2026-10-28 (C, §2.2), for comparison | 5.05; 6.49 without them | | |

The arm64 backend's programs take 2.22 times as long as the C backend's (geometric mean of the ratios, from 1.11 for
imp-for and output1 to 32.6 for tailfib). Its builds take 0.93 times as long. Both build times include compiling the
libraries the program uses: the C build of DLXSimulator, the first, also built the units every later build reused
(2.1 s, against 1.9 s for arm64). Most of a build is the front end and linking, so the backend's share is small in
either.

Where arm64 is furthest behind is where clang does the most:

- **fib, tak, tailfib, even-odd** (4.8 to 32.6 times the C backend): small recursive functions, which clang inlines,
  unrolls, or turns into loops.
- **md5, psdes-random, checksum** (3.5 to 6.3): word arithmetic in tight loops, where every value spilled is a load
  and a store, and clang's instruction selection (shifts and rotates folded into operands) does more per
  instruction.
- **smith-normal-form, peek, pidigits** (1.4 to 2.0): dominated by the arbitrary-precision library and allocation
  (§3.1, §3.7), so the backend matters less.

The C backend's 5.24 against 5.05 on 2026-10-28 is mixed:

- **Faster:** md5 (0.29 of its earlier time, from §3.10's decimal constants), psdes-random (0.44), checksum (0.45),
  string-concat (0.61), and tyan (0.83) are faster since then.
- **Slower:** tailfib went from 0.01 s to 0.26 s, which is most of the topline's change. fib, tak, flat-array, and
  even-odd are 1.3 to 1.5 times slower.
- **The rest:** the other 36 are within 15 percent of their earlier times, which one run per benchmark cannot tell
  from noise.

Without the four benchmarks §1.3 sets aside, the mean improved, from 6.49 to 6.12.

The arm64 numbers are the baseline against which interval splitting, rematerialization, and allocation in `try`
functions (arm64.md §3.8) are measured (§4.3).

### 4.3. With splitting

Quest was `22e03678`: interval splitting, rematerialization, and allocation in `try` functions (arm64.md §3.8, with
splitting), with an edge's cycles of moves broken through `x10` rather than a copy area. The run was taken as in
§4.1, after `--clean`, with the machine otherwise idle. Its times are
`benchmarks/mlton/baselines/2026-10-30/quest-arm64-split.jsonl`.

| System | Geometric mean of time / MLton's | Run time, all 46 |
|---|---|---|
| `./quest --backend arm64`, before splitting (§4.2) | 11.62; 11.77 without fib, tailfib, tak, and tensor | 80.8 min |
| `./quest --backend arm64`, with splitting | **11.01**; 11.13 without them | 76.5 min |

Its programs take 0.94 times as long as before splitting, and 2.09 times as long as the C backend's (from 2.22). Its
builds took 24.9 s for all but the first, DLXSimulator, whose 57.5 s included rebuilding `./quest`'s stages.

- **Faster:** flat-array (0.49 of its time before), matrix-multiply (0.70), tailfib (0.79, the cycle of moves in its
  loop now five register moves, not eight memory operations), boyer and hamlet (0.81), count-graphs (0.89),
  psdes-random (0.90).
- **The rest:** within 10 percent of before. tak is the slowest relative to before (1.10).

The furthest behind C are as in §4.2: tailfib (26.1 times C), fib (17.6), tak (10.8), md5 (6.0), even-odd (4.8), and
the word-arithmetic loops vector32-concat, checksum, and psdes-random (3.5 to 3.7).

A first run of this measurement, at `b75ee0fa`, overlapped a release build in another worktree. It showed imp-for,
tailfib, checksum, and logic 1.35 to 1.74 times slower than before splitting. Their code was unchanged, and an A/B
of eleven benchmarks at `--scale 0.05` on an idle machine put all but three within 3 percent. Measurements need the
machine to themselves.

## 5. Choosing the default backend (2026-10-30)

Step 12 asks for the measurements from which the default backend is decided. The user decides; this section gives the
numbers and a recommendation. Releases are built with C until then. (arm64 became the default on 2026-11-12: §21.4.)

### 5.1. The compiler as each backend compiles it

`./quest` with `QUEST_BACKEND=c`, `ssac`, or `arm64` builds stage 2, the compiler, through that backend (stage 1, the
seed's, compiled by C). Each stage 2 then compiled the driver (`questlang/driver/main.quest`, 124 units) from an empty
build directory, once each, on an otherwise idle machine, at `e804792b` with the SSA's join fix:

| Compiler compiled by | Through arm64, `-j 8` | Through arm64, `-j 1` | Through C, `-j 8` | Against C's compiler |
|---|--:|--:|--:|--:|
| `c` (clang `-O2` on the C printer's C) | 24.6 s | 52.6 s | 26.4 s | 1 |
| `ssac` (clang `-O2` on the SSA's C) | 35.4 s | 64.7 s | 37.8 s | 1.23–1.44 |
| `arm64` (the native backend) | 53.6 s | 82.9 s | 59.2 s | 1.58–2.24 |

The output's backend matters little (the C output adds clang's time in every row alike); what differs is the compiler
running. Every stage 2 writes the same artifacts as the C-compiled one (the fixed point, which `tools/check` checks
through each backend), so the rows differ only in speed.

### 5.2. Programs

From §4, at a quarter of MLton's counts, the MLton suite's programs compiled by the arm64 backend take 2.09 times as
long as by the C backend (geometric mean against MLton 11.01 and 5.24). Building them takes 0.93 times as long: most
of a build is the front end and linking. The suite through `ssac` is yet to be timed (an overnight job, the
measurement step 15 needs; first timed in §6.3).

### 5.3. Recommendation

**Keep `c` the default for now.** The arm64 backend's code runs about twice as long as clang's, in the compiler and in
the suite, and saves only a few percent of build time, while `c` is the backend everything else is measured against. The
gap is the instruction selection, jump threading, and inlining that clang does and arm64.md §6 and the
backend-improvements plan (since done; arm64.md §3.17) listed. Revisit when arm64's code is within about 1.2 times C's
on both measures, or when building time matters more than running time (the REPL, the test suite's many small programs),
where arm64's builds skip clang's compile of the C: an assembly unit needs only the assembler.

## 6. The backend improvements (2026-10-31)

The backend-improvements plan's steps 8 to 10 (the arm64 backend's instructions as data ([arm64.md](arm64.md) §3.17),
the allocator on machine functions, the compiler's speed, and the `val` type) and the arm64 backend before register
allocation, measured as one batch at the plan's end.

### 6.1. How they were taken

Each version was built in a detached worktree of its own: step 8's base `c08fea94`, after step 8 `373ecce3`, after
each of step 9's two changes `0e8ca0cd` and `20f0d4ed`, the plan's end `88d7970b`, and the arm64 backend before
register allocation, `2aad8279` and `73e7aaf9` (tail calls, and linear scan's first commit), each with the builder's
part of `59743032` (the Ok-argument fix) applied. Each job waited until no test suite, check, or other benchmark ran
and the load average had been under 6 for two minutes. The suite's runs are `run.py time --clean --scale 0.25
--timeout 1800`, one run each, against the 2026-10-28 baseline's MLton times; this session was editing and testing
meanwhile, at two jobs, during the last three suites, and `tools/check` (the whole machine) overlapped `73e7aaf9`'s
from tsp on, so its times are high. The times are in `benchmarks/mlton/baselines/2026-10-31/`.

### 6.2. Compile times

The C-built stage 2 of each version building the driver through arm64 from an empty build directory (`-j 8`, three
runs), and printing the driver's SSA (`--stop-after ssa --dump-after ssa`, one unit at a time):

| Version | Driver through arm64 (s) | The driver's SSA printed (s) |
|---|--:|--:|
| step 8's base, `c08fea94` | 25.5, 26.5, 26.0 | 11.1, 10.8, 10.5 |
| after step 8, `373ecce3` | 23.7, 23.8, 29.2 | 12.1, 11.8, 11.8 |
| step 9: the allocator's search by position, `0e8ca0cd` | 22.4, 23.1, 22.8 | 10.4, 10.1, 10.2 |
| step 9: the printer's lists joined, `20f0d4ed` | 23.9, 22.5, 22.6 | 10.2, 10.4, 10.4 |
| the plan's end, `88d7970b` | 22.0, 22.0, 22.2 | 10.2, 10.2, 10.0 |

- **Step 8** saved about 2.5 s of the build (its 29.2 s run aside), but printing the SSA got about 1 s slower.
- **Step 9's allocator change** pays: about 1 s of the build and 1.7 s of printing, which more than takes back step
  8's. **Its printer change** is within noise either way, and stays as the clearer code.
- **The compiler as arm64 compiles it** (`QUEST_BACKEND=arm64`, building the driver through C, `-j 8`) took 56.1,
  56.1, and 56.0 s at step 8's base and 52.9, 53.5, and 53.3 s at the end: its code is about 5 percent faster.

### 6.3. Programs

| System | Geometric mean of time / MLton's | Over the 42 all finished | Run time |
|---|--:|--:|--:|
| arm64 before register allocation, `2aad8279` | 21.26 (40) | 21.95 | 118.9 min (41) |
| arm64 before register allocation, `73e7aaf9` (loaded, §6.1) | | 25.11 | 136.6 min (42) |
| arm64 at step 8's base, `c08fea94` | 11.33 | 10.33 | 79.5 min |
| arm64 at the plan's end, `88d7970b` | **10.22** | 9.28 | 75.6 min |
| ssac at the plan's end, `88d7970b` (first timed) | **7.42** | 6.58 | 65.2 min |
| C, `074bc251` (§4.2), for comparison | 5.24 | | 44.0 min |

Before register allocation, lexgen, model-elimination, and zebra do not compile (their `else with` handlers came
later) and smith-normal-form timed out.

- **Steps 8 to 10 made arm64's programs 0.90 times as long** (geometric mean of the ratios, all 46): tailfib 0.63,
  even-odd 0.67, tsp 0.74, flat-array and life 0.77, fib 0.84, and most of the rest 0.85 to 0.95. Four got slower:
  string-concat 1.38, md5 1.11, checksum 1.06, and imp-for 1.00, the word-arithmetic and string loops, where
  selection now folds immediates and offsets the old code did not but the allocator spills differently.
- **Register allocation** (linear scan, arm64.md §3.8, with exceptions and tail calls after it) made them 0.42 times as
  long as at `2aad8279`, over the 40 both finished.
- **ssac**, the SSA printed as C for clang, takes 0.73 times arm64's time at the end and 1.42 times C's: clang
  inlines and turns into loops what neither the SSA nor arm64 does (fib 12.6 times ssac's in arm64, tailfib 18.4,
  tak 8.6, even-odd 3.5), while arm64 is ahead on flat-array (0.46 of ssac's time, its try without `_setjmp`).
- **Against C**, arm64 is furthest behind on md5 (6.7), checksum and psdes-random (3.6), vector32-concat (3.4), and
  the small recursive functions; the inliner ([ir.md](ir.md) §8.6) is to close most of the gap that is not
  instruction selection.

## 7. The inliner (2026-10-31)

The inlining plan's steps 1 to 6 ([ir.md](ir.md) §8.6 and §8.7; exported functions called directly, the simplifier,
inlining, contification, and in part unboxed tuple results and inlining across a whole program's modules), measured at
`36244e7b` against the last measurements before them: C at `074bc251` (§4.2) and arm64 at `88d7970b` (§6.3).

### 7.1. How they were taken

The machine, MLton's times, and the counts are §4.1's: `run.py time --clean --scale 0.25 --timeout 1800`, one run
each, with `--backend c`, then `--backend c --whole-program`, then `--backend arm64`. Each job waited until no test
suite, check, or other benchmark ran and the load average had been under 6 for two minutes, and nothing else ran
meanwhile. The times are in `benchmarks/mlton/baselines/2026-10-31/`: `quest-c-36244e7b.jsonl`,
`quest-c-whole-36244e7b.jsonl`, `quest-arm64-36244e7b.jsonl`, and `compile-times.jsonl`.

### 7.2. Programs

| System | Geometric mean of time / MLton's | Without fib, tailfib, tak, and tensor | Run time, all 46 |
|---|--:|--:|--:|
| C, `074bc251` (§4.2) | 5.24 | 6.12 | 44.0 min |
| C, `36244e7b` | **3.74** | 4.24 | 35.9 min |
| C, `36244e7b`, `--whole-program` | **3.71** | 4.21 | 35.5 min |
| arm64, `88d7970b` (§6.3) | 10.22 | 10.56 | 75.6 min |
| arm64, `36244e7b` | **7.79** | 7.95 | 60.4 min |
| ssac, `88d7970b` (§6.3), for comparison | 7.42 | 8.94 | 65.2 min |

- **C's programs take 0.71 times as long** (geometric mean of the ratios, all 46). Most gained where the inliner
  removes a higher-order or polymorphic call in a loop and contification makes the loop: imp-for 0.09 of its time
  before, mandelbrot 0.15, mpuz 0.20, matrix-multiply 0.23, checksum 0.32, psdes-random 0.39, life 0.47, and zern,
  hamlet, ratio-regions, count-graphs, and md5 0.55 to 0.62. Only zebra got slower (1.14).
- **arm64's take 0.76 times as long,** the same benchmarks gaining most (imp-for 0.17, mpuz and mandelbrot 0.29,
  matrix-multiply 0.46), DLXSimulator the one slower (1.15). arm64 now runs about as fast as ssac did at `88d7970b`
  (1.05 times its time, and ahead without the four, 7.95 against 8.94), and still 2.08 times C's: the small recursive
  functions (tailfib 16.8, fib 8.7, tak 7.4), whose recursion neither inlining nor contification removes and clang
  does, and the word arithmetic (md5 7.1, checksum 6.7, psdes-random 5.2), which is instruction selection.
- **The whole-program build** takes 0.99 times as long as separate compilation, which is within noise for all but
  two. even-odd takes 0.61 of the separate time, its mutually recursive functions in one unit with the library's.
  ratio-regions takes **1.68 times as long** (12.1 s against 20.3 s, and 12.4 and 12.2 against 19.2 and 19.5 in two
  reruns), the time it took before the inliner. It allocated 46.6 million objects against 29.3 million: built whole,
  contification made `raoRatioRegion`, called once and never calling itself, a loop at the top level before the
  inliner could splice it in, so its matrices were the loop's variables rather than the module's globals, and the
  closures `preflowPush`'s inner loop passes to `lists.app` captured them, allocating an environment, a closure, and
  an adapter each per iteration rather than using static closures. Contification now leaves a function that never
  calls itself and is not recursive to the inliner ([ir.md](ir.md) §8.6, contification); `49452427` had already hidden
  it here. These whole-program times predate `49452427`, which makes a whole program's abstract types transparent so
  that the library's members inline across them; they are retaken in §8.2.
- **Building** the 46 took 42.1 s through C (median 0.4 s), 72.1 s whole (median 0.9 s: each build compiles the
  library with the program), and 34.4 s through arm64.

### 7.3. Compile times

Each commit's C-built stage 2 building its own commit's driver (`questlang/driver/main.quest`) from an empty build
directory, `-j 8`, three runs, alternating:

| Compiler | Through C (s) | Through arm64 (s) |
|---|--:|--:|
| `88d7970b`, before the inliner | 27.0, 25.9, 25.7 | 21.4, 21.4, 21.6 |
| `36244e7b` | 27.1, 26.9, 26.9 | 22.5, 22.5, 22.5 |

The optimizer costs about 1 s of the build, 3 to 5 percent, which includes compiling its own modules: the later
driver is larger.

## 8. Options as values (2026-11-01)

Options as values ([extensions.md](extensions.md); an option of a case without components is compared by its case
and is a shared constant; a single-word option is compared by its component) and the C printer's two payload fixes
(an option made from its payload tuple's components, and `o!tag.field` read in place,
[c-representation.md](c-representation.md) §5.3), measured through C against the commit before them. What they buy is
allocation: §3.6's objects for `nil` and `none`, and the tuples copied into and out of options' payloads.

### 8.1. How they were taken

As §7.1: `run.py time --clean --scale 0.25 --timeout 1800 --backend c`, one run each, each job waiting until no test
suite, check, or other benchmark ran and the load average had been under 6 for two minutes. Each compiler was its
commit's stage 2 with its own `lib/` and `runtime/` (`QUEST_HOME`), so that all ran in one tree:

- **A,** `c62476f7`, main before the change (contification and narrowed globals, §7.2).
- **B,** steps 1 and 2 on A (`1a5f1b55`, pushed rebased as `83dbd27a`).
- **C,** B with the C printer's fixes (`7ef34e42`, pushed rebased as `193a3f11`).

A, B, and C separately, then A and C with `--whole-program`. The commits were measured before being rebased onto
`3fc7b821` and later, so none of these include that commit's traceback cache (§8.3). The times are in
`benchmarks/mlton/baselines/2026-11-01/`, named by the commits measured: `quest-c-c62476f7.jsonl`,
`quest-c-1a5f1b55.jsonl`, `quest-c-7ef34e42.jsonl`, `quest-c-whole-c62476f7.jsonl`, and
`quest-c-whole-7ef34e42.jsonl`.

### 8.2. Programs

| System | Geometric mean of time / MLton's | Without fib, tailfib, tak, and tensor | Run time, all 46 |
|---|--:|--:|--:|
| C, A | 3.86 | 4.38 | 36.9 min |
| C, B | 3.64 | 4.12 | 34.2 min |
| C, C | **3.50** | 3.94 | 31.7 min |
| C, A, `--whole-program` | 3.65 | 4.12 | 35.3 min |
| C, C, `--whole-program` | **3.41** | 3.83 | 31.3 min |

Times as a fraction of A's (below 1 is faster), for the benchmarks that moved most:

| Benchmark | B | C | C whole / A whole |
|---|--:|--:|--:|
| peek | 0.73 | **0.41** | 0.40 |
| ratio-regions | 0.67 | 0.66 | 0.70 |
| wc-scanStream | 0.95 | 0.68 | 0.70 |
| zebra | 0.81 | 0.72 | 0.72 |
| boyer | 0.88 | 0.80 | 0.90 |
| model-elimination | 0.81 | 0.80 | 0.88 |
| hamlet | 0.89 | 0.82 | 0.85 |
| mlyacc | 0.84 | 0.82 | 0.95 |
| knuth-bendix | 0.84 | 0.83 | 0.85 |
| logic | 0.85 | 0.83 | 0.93 |
| **geometric mean, all 46** | **0.94** | **0.91** | **0.94** |

- **Steps 1 and 2 take 0.94 times as long.** The gains are in programs built on lists and optional values, where
  `nil` and `none` no longer allocate: ratio-regions went from 29.3 million allocations to 22.4 million, and
  knuth-bendix, model-elimination, logic, mlyacc, boyer, and hamlet gained 11 to 19 percent. None got slower
  outside noise (tailfib, at 0.25 s, 1.10; tailmerge 1.06; tsp 1.04).
- **The C printer's fixes take a further 0.96,** almost all of it in three programs: peek (0.57 of B's time; 960
  million allocations to 400 million), wc-scanStream (0.71), and zebra (0.89), which read options' payloads in their
  inner loops. Nothing got slower outside noise (vector32-concat 1.08 separately, 0.92 whole).
- **Whole programs** gain about as much (0.94). At A, building whole takes 0.94 times as long as building separately,
  and ratio-regions is no longer slower whole (§7.2: 11.4 s against 12.8 s).
- **What remains** is mostly `maybe.some`, which step 3 would have removed (it was dropped, §3.6): at B, 800
  million of peek's 960 million allocations and 168 million of zebra's 341 million were in `maybe.some`.

### 8.3. zebra and the traceback cache

zebra raises and catches exceptions constantly, and is what showed that attributing a traceback's frames had become
slow: with line tables in the binary (arm64.md §3.16), `dladdr` scanned every symbol, the debug map's entries
included, for each frame of each raise. `3fc7b821` caches each return address's function start. Measured alone,
as §8.1, with that commit's compiler (A plus the cache and a documentation commit):

| Compiler | zebra (s) | / MLton's |
|---|--:|--:|
| A, `c62476f7` | 76.6 | 30.8 |
| B | 61.8 | 24.8 |
| C | 54.9 | 22.1 |
| `3fc7b821` | **44.4** | **17.8** |

The cache alone takes zebra to 0.58 of A's time, more than options as values do (0.72). They are independent (one
removes allocations, the other the cost of each raise), so with both zebra should take about 0.42 of A's time. The
time is `quest-c-zebra-3fc7b821.jsonl`.

## 9. Escape analysis (2026-11-01)

Escape analysis ([ssa.md](ssa.md) §4.2), which makes the allocations that do not leave their function stack
slots in the SSA, measured by allocations rather than time: the allocations are what it changes, and its effect on
them is large and exact, so the suite's times are left to a later retake (§11). Counted by `allocations.py` at `--scale
0.25` (ratio-regions n=384, peek n=48, zebra n=16), with `eb84b59b`'s compiler, the pass skipped
(`QUEST_SKIP_PASSES=escape`) and run; C's counts, which the pass does not change, are with the C printer's payload
fixes (§8).

| Benchmark | ssac and arm64, without the pass | With it | Ratio | C, with the C printer's fixes |
|---|--:|--:|--:|--:|
| peek | 23.04 billion | **9.60 billion** | 0.42 | 9.60 billion |
| zebra | 2.72 billion | **1.12 billion** | 0.41 | 1.38 billion |
| ratio-regions | 811 million | **782 million** | 0.96 | 811 million |

`ssac` and `arm64` allocate exactly alike, with the pass and without it, as they share the SSA.

- **The payload tuples are gone:** `maybe.unwrap`'s (3.84 billion of peek's, 660 million of zebra's), half of
  `maybe.some`'s (the tuple it copies into the option), and half of `lists.cons`'s, `append`'s, `fromArray`'s,
  `relabel`'s, and `enqueue`'s.
- **Against the C printer's fixes,** the SSA allocates no more on any of the three, and less on zebra (1.12 billion
  against 1.38), since the pass also removes the payload tuples of `cons` and `append`, which the fixes' patterns do
  not match ([c-representation.md](c-representation.md) §5.3).
- **What remains** in peek and zebra is mostly `maybe.some`'s box (9.6 billion and 672 million), which escapes by
  being returned, and which holding it as a pointer (dropped on 2026-11-19) would have removed; in ratio-regions,
  90 percent is `preflowPush`'s 706 million, which the pass does not touch.

## 10. The JIT (2026-11-01)

The time the JIT ([jit.md](jit.md)) takes to compile, load, and run an input, against the interpreter's time to
run it, measured on the REPL transcripts and on four programs, with a stage 2 the C backend built.

### 10.1. How they were taken

Each command was run three times, in a scratch directory, and the least wall time kept; the time of an empty session
(`quest --jit -i` and `quest -i` with no input: 8 ms and 7 ms) is subtracted. Inputs are counted as the transcript's
lines that begin a phrase, roughly. Another worktree's tests were running on the machine, so the times are rough.

### 10.2. The transcripts

| Transcript | Inputs | JIT (ms) | Per input (ms) | Interpreter (ms) |
|---|---:|---:|---:|---:|
| args | 2 | 3 | 1.5 | 3 |
| declared_modules | 8 | 6 | 0.7 | 1 |
| earlier_function_error | 5 | 6 | 1.3 | 1 |
| incomplete_at_end | 2 | 1 | 0.4 | 0 |
| multiline | 12 | 7 | 0.6 | 3 |
| phrases | 11 | 6 | 0.5 | 1 |
| rethrow | 5 | 8 | 1.5 | 2 |
| rollback | 15 | 10 | 0.7 | 1 |
| syntax_errors | 6 | 1 | 0.2 | 1 |

An input takes 0.2 to 1.5 ms through the JIT: lowering, the passes, the SSA, selection and allocation, encoding,
loading, and running, the first three dominating. That is several times the interpreter's time for these small
inputs, and well under what a person notices.

### 10.3. Programs

| Program | Lines | JIT (ms) | Interpreter (ms) |
|---|---:|---:|---:|
| `language/thunks` | 98 | 35 | 11 |
| `language/cardelli_operators` | 48 | 6 | 1 |
| `03_functions_closures` | 11 | 2 | 1 |
| `stdlib/sort_operations` | 147 | 36 | 39 |

A file is one input, so the JIT compiles all of it before running it. It costs more than interpreting a program
that does little (`thunks` compiles many generic functions and their thunks), and about the same where the program
does some work (`sort_operations`); a program that runs long would gain what compiled code gains over the
interpreter. Whether the JIT becomes the default was decided from these: it is, for the REPL, `-e`, and files (jit.md
§1).

## 11. Every backend, and the inliner's settings (2026-11-02)

The whole suite through every backend at one commit, `9a08223f` (ABI 63), after the arm64 performance review's first
two batches (§24.3), escape analysis (§9), and options as
values (§8); the six programs that review follows, timed again on an idle machine; and the inliner's settings, each
varied alone ([inlining.md](inlining.md) §1).

### 11.1. How they were taken

As §7.1: `run.py time --clean --scale 0.25 --timeout 1800`, one run each, with `--backend c`, `--backend c
--whole-program`, `--backend ssac`, `--backend arm64`, `--backend arm64 --whole-program`, and `--jit`, in that order,
each waiting until the load average had been under 6 for two minutes. Another worktree's work kept the load at 1.1 to
2.2 throughout, on one or two of the machine's cores. The compiler was the release cut at `9a08223f`, a normal (not
whole-program) build, so the JIT ran in a driver the C backend built; its times include compiling each program, which
it does on every run. Then the six through `tools/perf/variants.py` and `tools/perf/timeit.py --rounds 5`, and the
inliner's settings through C at `--scale 0.05`, each with `QUEST_INLINE` set and `--clean`. The times are in
`benchmarks/mlton/baselines/2026-11-02/`: `quest-c-9a08223f.jsonl`, `quest-c-whole-9a08223f.jsonl`,
`quest-ssac-9a08223f.jsonl`, `quest-arm64-9a08223f.jsonl`, `quest-arm64-whole-9a08223f.jsonl`,
`quest-jit-9a08223f.jsonl`, and `quest-c-inline-SETTING-9a08223f.jsonl`.

### 11.2. Programs

| System | Geometric mean of time / MLton's | Without fib, tailfib, tak, and tensor | Run time, all 46 |
|---|--:|--:|--:|
| C, `7ef34e42` (§8.2) | 3.50 | 3.94 | 31.7 min |
| C | **3.54** | 4.00 | 31.7 min |
| C, `--whole-program` | **3.34** | 3.75 | 30.8 min |
| ssac, `88d7970b` (§6.3) | 7.42 | 8.94 | 65.2 min |
| ssac | **3.48** | 4.08 | 37.9 min |
| arm64, `36244e7b` (§7.2) | 7.79 | 7.95 | 60.4 min |
| arm64 | **5.17** | 5.30 | 44.9 min |
| arm64, `--whole-program` | **4.86** | 4.97 | 41.0 min |
| JIT | **6.11** | 6.39 | 46.6 min |

Each backend's time against C's (below 1 is faster), for the programs furthest from it, and the geometric means:

| Benchmark | C (s) | C whole | ssac | arm64 | arm64 whole | JIT |
|---|--:|--:|--:|--:|--:|--:|
| tailfib | 0.25 | 1.00 | 1.07 | 16.65 | 16.51 | 16.04 |
| fib | 0.74 | 1.02 | 1.05 | 9.08 | 9.12 | 8.86 |
| tak | 0.81 | 1.02 | 1.03 | 7.48 | 7.41 | 7.22 |
| md5 | 17.10 | 0.96 | 3.94 | 6.83 | 5.88 | 3.69 |
| checksum | 49.94 | 0.97 | 3.65 | 6.39 | 4.29 | 4.12 |
| psdes-random | 19.93 | 1.01 | 4.09 | 4.77 | 3.85 | 4.24 |
| even-odd | 1.20 | 0.64 | 1.02 | 3.38 | 3.38 | 3.25 |
| string-concat | 7.03 | 1.00 | 1.36 | 2.78 | 1.73 | 1.99 |
| zern | 5.25 | 0.93 | 0.94 | 2.63 | 2.63 | 2.97 |
| mpuz | 10.10 | 1.01 | 1.13 | 2.01 | 1.84 | 1.99 |
| vector64-concat | 3.50 | 1.03 | 1.02 | 1.80 | 1.80 | 2.44 |
| vector32-concat | 5.13 | 1.12 | 0.99 | 1.77 | 1.79 | 2.20 |
| hamlet | 15.28 | 0.87 | 0.96 | 1.40 | 1.14 | 7.81 |
| ratio-regions | 8.67 | 0.90 | 0.99 | 1.08 | 1.04 | 3.09 |
| flat-array | 64.44 | 0.92 | 3.88 | 1.04 | 1.10 | 1.12 |
| count-graphs | 17.31 | 0.96 | 2.27 | 0.91 | 0.89 | 1.17 |
| boyer | 33.34 | 0.91 | 1.71 | 0.86 | 0.84 | 1.00 |
| tensor | 80.18 | 0.99 | 0.18 | 0.23 | 0.23 | 0.23 |
| imp-for | 5.98 | 1.00 | 0.04 | 0.95 | 0.94 | 0.93 |
| **geometric mean, all 46** | | **0.94** | **0.98** | **1.46** | **1.37** | **1.73** |
| without fib, tailfib, tak, and tensor | | 0.94 | 1.02 | 1.32 | 1.24 | 1.60 |

- **The SSA's backends have caught up.** ssac takes 0.47 of its time at §6.3 and now runs as fast as C (0.98), ahead
  of it on 24 of the 46; arm64 takes 0.66 of its time at §7.2, and 1.46 of C's. C itself is where §8.2 left it.
- **On the six, arm64 is level with C:** the geometric mean of their ratios is 1.04 here, and 1.06 in five rounds
  of `timeit.py` (§24.3, the baseline). The rest of arm64's
  distance from C is in a few programs. Without the four, three (md5, checksum, and psdes-random) are 46 percent of
  it, by the sum of the logarithms of the ratios, and with even-odd, string-concat, zern, and mpuz, 80 percent; the
  other 35 take 1.08 of C's time.
- **md5, checksum, and psdes-random are slow in the SSA, not the code generator:** ssac takes 3.7 to 4.1 times C's
  time on them, as arm64 does 4.8 to 6.8. What the C path keeps and the SSA loses is not yet known (they are word
  arithmetic in loops); fixing it speeds up ssac, arm64, and the JIT alike. flat-array, count-graphs, and boyer are
  slow through ssac only (1.7 to 3.9), and arm64 is faster than C on them; §33 finds why.
- **zern, string-concat, mpuz, and the vector concatenations are the code generator's:** ssac takes about C's time
  and arm64 1.8 to 2.8 times it. even-odd (3.4 through arm64, 1.0 through ssac) is a second of mutual tail calls,
  as the four are small recursions that clang transforms; §14 takes it up.
- **Whole programs** take 0.94 of a separate build's time through C and 0.94 through arm64, which gains most where
  the library's members inline into the program's loops: checksum 0.67, peek 0.67, string-concat 0.62, zebra 0.82.
- **The JIT** takes 1.18 of arm64's time (geometric mean), since it compiles the program on each run: hamlet, the
  largest, takes 5.6 times arm64's time, and ratio-regions 2.9. Where the run is long, it is near arm64, and it is
  faster on md5, checksum, and psdes-random (0.54 to 0.89 of arm64's), most likely because their calls into the
  library go to the driver's copies, which the C backend built ([jit.md](jit.md) §3.4).

### 11.3. The inliner's settings

Each of §7's settings ([ir.md](ir.md) §8.6) varied alone from the defaults, the suite's time with each as a fraction
of its time with the defaults (geometric mean of the 46), and the programs that moved more than 8 percent:

| Setting | Default | Time / default's | Programs that moved most |
|---|--:|--:|---|
| `size=0` | 30 | 1.051 | checksum 2.50, md5 1.53, life 1.26, hamlet 1.26 |
| `size=15` | | 1.013 | life 1.79 |
| `size=60` | | 1.008 | |
| `size=120` | | 1.004 | |
| `rounds=1` | 6 | 1.060 | psdes-random 1.57, md5 1.56, life 1.43, matrix-multiply 1.43, mpuz 1.38 |
| `rounds=3` | | 1.007 | life 1.15 |
| `rounds=12` | | 1.002 | string-concat 1.09 |
| `polymorphic=0` | 30 | 1.004 | |
| `polymorphic=60` | | 1.000 | ratio-regions 0.92 |
| `function=0` | 10 | 1.016 | tsp 1.12, vliw 1.11 |
| `function=30` | | 1.034 | peek 1.41, tsp 1.10, ratio-regions 0.88 |
| `constant=0` | 5 | 1.029 | model-elimination 1.29, mpuz 1.10 |
| `constant=20` | | 1.021 | tsp 1.12 |
| `growth=25` | 50 | 1.024 | mlyacc 1.10, hamlet 1.09 |
| `growth=100` | | 0.999 | tailmerge 0.86 |
| `budget=250` | 1000 | 1.006 | |
| `budget=4000` | | 0.999 | ratio-regions 0.91 |

output1, which writes a file, took 1.38 and 1.51 of its time with `constant=0` and `function=30`, which ran while
another worktree's load rose to 3.6, and about its default time with every other setting; it is left out of those
two rows' means.

**The defaults stay.** No setting is faster than them by more than 0.1 percent, so none was retaken at `--scale 0.25`.
Each default is near the best of its range:

- **size (30):** inlining nothing larger than 0 loses checksum's and md5's inner loops, and 15 loses life's (1.79);
  60 and 120 gain nothing, so 30 is where the gains stop, with room either way.
- **rounds (6):** one round leaves the calls that inlining exposes (psdes-random, md5, life, matrix-multiply,
  mpuz); three is nearly enough (life 1.15), and twelve gains nothing, the simplifier having reached its fixed point.
- **polymorphic (30):** neither 0 nor 60 changes the suite's time. The bonus matters only for a callee that a
  closed type argument makes small enough, which in the suite is ratio-regions, gaining 8 percent at 60 and losing
  4 at 0; kept, as it costs nothing.
- **function (10) and constant (5):** both directions are slower. Without them, functions that take a known function
  or constant (tsp's and vliw's iterators, model-elimination's) are not inlined; with three or four times the bonus,
  larger callees are, and peek, tsp, and model-elimination grow and slow.
- **growth (50 percent) and budget (1000):** limits rather than levers: halving the growth costs 2 percent (mlyacc
  and hamlet stop inlining), and doubling it or raising the budget to 4000 changes nothing, so they rarely bind.

## 12. The Jupyter kernel's interrupt checks (2026-11-03)

Under `--kernel`, the code the JIT compiles checks the interrupt flag at each function's entry and loop head
([jupyter-kernel.md](jupyter-kernel.md) §5). Nothing else compiles them, so only a kernel's cells pay. Each of the six
of the arm64 performance review (§24) ran as one cell, at `--scale 0.25`'s count, in a fresh
session with the checks and in one with `QUEST_SKIP_PASSES=interrupts`, alternating, three rounds, the best of each.
A cell's time includes compiling the program, so the time of the same cell at a count of 0 was subtracted. The load
average was 3 to 5.

| Program | With checks | Without | Ratio |
|---|--:|--:|--:|
| life | 15.70 s | 15.26 s | 1.03 |
| ray | 19.04 s | 21.08 s | 0.90 |
| mlyacc | 13.51 s | 13.11 s | 1.03 |
| zebra | 28.24 s | 27.69 s | 1.02 |
| nucleic | 10.80 s | 10.61 s | 1.02 |

- **The checks cost 2 to 3 percent** in four of the five. Ray was faster with them, in every round, which nothing
  here explains (code placement, perhaps); taken as noise, the cost is about 2.5 percent.
- **Hamlet can't be measured this way.** Its cell at a count of 0 took 97 to 152 seconds, more than its count adds,
  and varied more than the checks could cost.
- The cost is a cell's alone, and small next to what interrupting without losing the session is worth, so the checks
  stay on in kernel mode.

## 13. The SSA's backends after the review's batches (2026-11-03)

The suite through C, ssac, and arm64 at `42ba562c`, after the arm64 performance review's batches 4 to 7
(§24.3): block layout, register-offset and paired loads and
stores, the library's inlined externals as instructions in the SSA and other externals called directly from it, and
value numbering ([ssa.md](ssa.md) §4.1).

### 13.1. How they were taken

As §11.1: `run.py time --clean --scale 0.25 --timeout 1800`, one run each, with `--backend c`, `--backend ssac`, and
`--backend arm64`, in that order, each waiting until the load average had been under 4 for two minutes (the
desktop's own load kept it near 3, so §11's threshold of 6 would have waited for nothing). The load was 1.5 to 3.2
throughout. The compiler was `./quest` at `42ba562c`, stage 2 built by C. The times are in
`benchmarks/mlton/baselines/2026-11-03/`: `quest-c-42ba562c.jsonl`, `quest-ssac-42ba562c.jsonl`, and
`quest-arm64-42ba562c.jsonl`.

### 13.2. Programs

| System | Geometric mean of time / MLton's | Without fib, tailfib, tak, and tensor | Run time, all 46 |
|---|--:|--:|--:|
| C, `9a08223f` (§11.2) | 3.54 | 4.00 | 31.7 min |
| C | **3.47** | 3.92 | 31.5 min |
| ssac, `9a08223f` (§11.2) | 3.48 | 4.08 | 37.9 min |
| ssac | **2.79** | 3.20 | 31.6 min |
| arm64, `9a08223f` (§11.2) | 5.17 | 5.30 | 44.9 min |
| arm64 | **3.63** | 3.66 | 34.0 min |

Each backend's time against C's at the same commit (below 1 is faster), ordered by arm64's, with §11's ratios beside
them:

| Benchmark | C (s) | ssac | arm64 | ssac, §11 | arm64, §11 |
|---|--:|--:|--:|--:|--:|
| tailfib | 0.25 | 1.00 | 9.12 | 1.07 | 16.65 |
| fib | 0.76 | 1.03 | 8.89 | 1.05 | 9.08 |
| tak | 0.81 | 1.02 | 7.48 | 1.03 | 7.48 |
| even-odd | 1.22 | 1.00 | 3.36 | 1.02 | 3.38 |
| peek | 107.23 | 1.03 | 1.52 | 1.01 | 1.62 |
| vector32-concat | 5.08 | 1.04 | 1.51 | 0.99 | 1.77 |
| vector64-concat | 3.64 | 0.90 | 1.43 | 1.02 | 1.80 |
| psdes-random | 20.06 | 1.03 | 1.34 | 4.09 | 4.77 |
| wc-scanStream | 127.69 | 0.95 | 1.31 | 1.09 | 1.43 |
| smith-normal-form | 764.78 | 1.00 | 1.30 | 1.00 | 1.30 |
| pidigits | 35.22 | 1.00 | 1.24 | 0.99 | 1.41 |
| zebra | 21.54 | 1.01 | 1.21 | 1.03 | 1.46 |
| matrix-multiply | 5.88 | 0.99 | 1.19 | 0.95 | 1.42 |
| zern | 5.06 | 0.98 | 1.11 | 0.94 | 2.63 |
| mandelbrot | 4.88 | 0.99 | 1.00 | 1.03 | 1.34 |
| mpuz | 10.04 | 0.46 | 0.85 | 1.13 | 2.01 |
| md5 | 16.59 | 0.76 | 0.84 | 3.94 | 6.83 |
| tyan | 12.33 | 0.86 | 0.83 | 1.10 | 1.31 |
| hamlet | 14.24 | 0.80 | 0.81 | 0.96 | 1.40 |
| count-graphs | 16.57 | 2.13 | 0.76 | 2.27 | 0.91 |
| boyer | 32.93 | 1.64 | 0.75 | 1.71 | 0.86 |
| flat-array | 61.77 | 3.51 | 0.71 | 3.88 | 1.04 |
| string-concat | 7.04 | 0.25 | 0.40 | 1.36 | 2.78 |
| checksum | 49.44 | 0.16 | 0.27 | 3.65 | 6.39 |
| tensor | 79.94 | 0.18 | 0.21 | 0.18 | 0.23 |
| imp-for | 5.88 | 0.04 | 0.90 | 0.04 | 0.95 |
| **geometric mean, all 46** | | **0.80** | **1.04** | 0.98 | 1.46 |
| without fib, tailfib, tak, and tensor | | 0.82 | 0.93 | 1.02 | 1.32 |

- **arm64 has caught C:** 1.04 of its time over all 46, down from 1.46, and 0.93 without the four; it is faster than
  C on 26 of the 46, and takes 0.70 of its own time at §11. Without fib, tailfib, tak, and even-odd (the small
  recursions clang transforms), it takes 0.87 of C's.
- **ssac is now the fastest backend,** 0.80 of C's time and 2.79 of MLton's, faster than C on 31 of the 46. arm64
  takes 1.30 of ssac's time, and 1.11 without those four.
- **md5, checksum, psdes-random, string-concat, and mpuz were the externals:** §11 found them slow in the SSA, not
  the code generator. With the library's inlined word operations as instructions in the SSA, and other externals
  called directly, they take 0.04 to 0.40 of their §11 times through both ssac and arm64, and all but psdes-random
  are now faster than C. zern (2.63 to 1.11), hamlet (1.40 to 0.81), and tyan (1.31 to 0.83) gained on arm64 alone,
  from the code generator's batches.
- **What is left for arm64** is mostly the four small recursions (tailfib, though 9.12 from 16.65, fib, tak, and
  even-odd), which are 72 percent of what it loses to C where it is slower, by the sum of the logarithms of the
  ratios. Of the rest, peek, the vector concatenations, wc-scanStream, smith-normal-form, pidigits, zebra, and
  matrix-multiply take 1.2 to 1.5 of C's time; ssac takes about C's time on all of them, so they are the code
  generator's.
- **ssac is still slow on flat-array (3.51), count-graphs (2.13), and boyer (1.64),** where arm64 is faster than
  C; this is in ssac's C, not the SSA (§33: its `volatile` locals).
- **C moved by 0.98,** within noise except tailmerge, at 1.25 of its §11 time; a second run took 54.6 seconds, and
  every run before §11 took 50 to 54, so §11's 44.1 was the outlier.

## 14. Loops of accumulated recursion and of mutual tail calls (2026-11-03)

§13 left arm64's distance from C mostly in four small recursions. Two are not the code's: clang calls `tak(33 22 11)`
once for the whole count, seeing that it returns the same value each time, and folds tailfib's `fib(44)` to a
constant, so that its main does nothing but call `bench.count()`; arm64 makes the same loops of their tail calls. The
other two were: fib, whose `fib(n - 1) + fib(n - 2)` clang turns into one call and a loop adding into an accumulator,
and even-odd, whose `even1` and `odd1` clang makes one loop. Two passes of the SSA now do the same ([ssa.md](ssa.md)
§4.1): `ssa/passes/accumulate` and `ssa/passes/tailJumps`.

### 14.1. What they change

A count, not kept, of the functions each pass changed, over the 46 programs (whole programs, through arm64) and the
compiler's driver:

| | `accumulate` | `tailJumps` (copies made) |
|---|--:|--:|
| The 46 | 1 (fib's `fib`) | 15: hamlet 11, even-odd 2, logic 1, knuth-bendix 1 |
| The driver | 0 | 5 |

### 14.2. Times

`tools/perf/variants.py` and `tools/perf/timeit.py --rounds 5` at its default thirty-second of the suite's counts,
whole programs, with both passes and with `QUEST_SKIP_PASSES=accumulate,tailJumps`; the load average was 2.1 to 2.7.
Each time is the least user time of the five rounds, and the ratio is to C's:

| Program | C | arm64 before | arm64 after | ssac before | ssac after |
|---|--:|--:|--:|--:|--:|
| fib | 0.50 s | 0.81 (1.62) | 0.57 (1.15) | 0.50 (1.00) | 0.53 (1.07) |
| even-odd | 0.08 s | 0.62 (7.81) | 0.31 (3.91) | 0.08 (1.00) | 0.00 (0.03) |
| hamlet | 1.74 s | 1.49 (0.85) | 1.55 (0.89) | 1.50 (0.86) | 1.47 (0.84) |
| logic | 2.37 s | 1.83 (0.77) | 1.82 (0.77) | 1.81 (0.76) | 1.83 (0.77) |
| knuth-bendix | 6.78 s | 5.77 (0.85) | 5.77 (0.85) | 7.86 (1.16) | 7.99 (1.18) |

- **fib through arm64 takes 0.70 of its time,** one call a level instead of two; through ssac, clang had already done
  the same to the C, and gains nothing.
- **even-odd through arm64 takes half its time:** one loop of two steps, without a frame pushed and popped at each.
  It is still 3.9 times C's, whose whole program (at this count, one even and one odd of 500,000,000) clang reduces
  further; through ssac, given one function, clang now folds the loop away.
- **hamlet, logic, and knuth-bendix do not move.** hamlet's arm64 difference was noise: nine rounds of timeit made it
  1.01, and its cycles were 5,097 and 5,096 million, its instructions retired 0.2 percent more. Its copies are of
  small functions of its elaborator's, pattern matcher's, and pretty printer's traversals.
- **Compile times do not move:** the driver's build through arm64 took 59.3 to 59.9 seconds with the passes and
  without, twice each.

Scaled by these ratios, §13's 8.89 times C's time for fib through arm64 would be about 6.2, and even-odd's 3.36 about
1.7; the rest of fib's is the count clang hoists. The suite was not retaken, as no other program changed.

## 15. The library's arbitrary-precision integers (2026-11-04)

pidigits and smith-normal-form use `util/bignum` (`lib/util/bignum.mod.quest`) in place of the suite's own
`support/intinf`, which is deleted (§3.7). The new library holds a value as its two's complement on 64-bit limbs in an
`Array(word.T)`, does Int arithmetic when both operands have one limb, and multiplies limbs with `word.mulHi`, one
`umulh` on arm64. The programs' algorithms are unchanged.

### 15.1. How they were taken

`run.py time --scale 0.25 --timeout 1800`, one run each, the two programs alone, with `--backend c` (and `--clean`),
`ssac`, and `arm64`, each waiting until the load average had been under 4 for two minutes. The collector is still
libgc, which is not generational. The library allocates each result at its largest possible length and copies it
when it turns out shorter, counting on a generational collector to make that cheap, so these times are to be taken
again under the new collector ([collector.md](collector.md)); §27 times both under it.

- `fd1f5a71`: the library. The load was 2.3 to 4.9.
- `fd1fedee`: `quest_array_new` skips the fill of an array whose initial word is zero. The memory is zeroed already,
  and the library allocates every result as such an array. Other worktrees' builds raised the load to 89 during C's
  smith-normal-form, whose time (141.3 s) is left out, and to 11.9 by the end of arm64's.

The times are in `benchmarks/mlton/baselines/2026-11-04/`, `quest-{c,ssac,arm64}-{fd1f5a71,fd1fedee}.jsonl`.

### 15.2. Times

Seconds, with §13's times at `42ba562c` for the suite's library, and each time over MLton's (pidigits 0.82 s,
smith-normal-form 4.03 s):

| Program | Backend | `support/intinf` (§13) | `util/bignum` | Faster | / MLton | Without the fill |
|---|---|--:|--:|--:|--:|--:|
| pidigits | C | 35.22 | 11.26 | 3.1x | 13.7 | 10.06 |
| | ssac | 35.20 | 11.98 | 2.9x | 14.6 | 11.52 |
| | arm64 | 43.63 | 18.26 | 2.4x | 22.3 | 17.61 |
| smith-normal-form | C | 764.78 | 70.05 | 10.9x | 17.4 | (load) |
| | ssac | 766.0 | 66.49 | 11.5x | 16.5 | 67.20 |
| | arm64 | 991.5 | 360.17 | 2.8x | 89.4 | 370.97 |

These two programs alone move §13's geometric means of time over MLton's from 3.47 to about 3.21 through C, from 2.79
to 2.58 through ssac, and from 3.63 to 3.48 through arm64.

- **smith-normal-form spends 95 percent of its time in `mulLimbs`'s inner loop** (`sample`), through C and arm64
  alike. The numbers grow to many limbs, and the multiplications are the bulk of the work.
- **arm64 is 5.1 times slower than C on smith-normal-form,** in the same loop. Each carry is
  `bit(word.lt(sum operand))`. clang compiles it to `adds` and `csel`; arm64's select makes it a compare and branch,
  which mispredict about half the time, as a carry is about as likely as not. The loop also loads `zeroW` and `oneW`,
  which are module globals, at each use. A carry computed from the operands' top bits instead (Hacker's Delight,
  section 2-13, without a comparison) took arm64's smith-normal-form to 144.6 s but C's to 115.9 s and pidigits'
  through C to 14.23 s, so the library keeps the comparison. An if-conversion in the SSA, making
  `if b then 1 else 0` a `csel` or `cset`, is what it calls for (§15.4).
- **pidigits spends about 18 percent of its time allocating and collecting** through C (`sample`): `GC_mark_from` 8
  percent, `quest_array_new` 5, zeroing 3, the rest in libgc. Skipping the fill gained 4 to 11 percent; smith-normal-
  form, which allocates far less for its work, did not move.

### 15.3. What the plan left out

- **Atomic allocation of arrays without pointers** (`Array(Int)`, `Array(Real)`, `Array(word.T)`, and the like), which
  libgc then does not scan: `GC_mark_from`'s 8 percent of pidigits is its ceiling there. Every array is allocated by
  `quest_array_new` with `quest_alloc`, scanned, and the element type is not known at that call. (No compiler emits
  `quest_alloc_atomic`, though [collector.md](collector.md) §1 lists `Array(Int)` among its uses.) The collector's
  step 1, which gives every allocation a layout, is where an array of scalars gets one without pointers; the plan
  leaves it to that. (Step 1 did, `fc39f38f`: `quest_layout_array_scalar`, `runtime/quest_gc.h`.)
- **`word.copy`**, a `memmove` of limbs: the library's copies take linear time against the multiplications' and
  divisions' quadratic time, and the profiles put the time in those loops, so it was not added.

### 15.4. If-conversion

`ssa/passes/selects` ([ssa.md](ssa.md) §4.1) makes a branch whose arms only pass values to one block a `select`, which arm64
makes a `csel` (or a `cset` of 1 and 0) on the flags of the branch's comparison, and ssac a `?:`. An arm may move up to
two instructions into the branch's block, if they cannot trap or write: `util/bignum`'s carries load the module's
globals `oneW` and `zeroW` in their arms, and the pass did nothing to them until loads of static data at a symbol
could move (smith-normal-form through arm64 took 362.2 s, pidigits 17.97 s). Taken as §15.1, one run each, the load
3.2 to 4.9, the times in `quest-{ssac,arm64}-selects.jsonl` (the second line of each program):

| Program | Backend | Before (§15.2, without the fill) | With selects | Faster |
|---|---|--:|--:|--:|
| pidigits | ssac | 11.52 | 11.24 | 1.02x |
| | arm64 | 17.61 | 14.41 | 1.22x |
| smith-normal-form | ssac | 67.20 | 66.89 | 1.00x |
| | arm64 | 370.97 | 115.95 | 3.20x |

- **arm64's `mulLimbs` loop** has a `cmp` and a `csel` for each carry, and no branch on it. smith-normal-form through
  arm64 is now 1.7 times C's 70.05 s, from 5.1.
- **ssac does not move:** clang already made the same branch a `csel`.
- **What remains of arm64's distance** in the loop is mostly the four loads of `oneW` and `zeroW` an iteration, which
  C folds (`zeroW` to `xzr`, `oneW` loaded once before the loop). Both loops check `r` for null and its bounds at each
  access.

### 15.5. Constant globals

`ssa/passes/constants` ([ssa.md](ssa.md) §4.1) makes a global the unit stores once with a constant, before anything that could
read it, read-only data holding the constant, and each of its loads the constant itself. `util/bignum`'s `oneW`,
`zeroW`, and `onesW` are such globals: arm64's `bignum.mod.s` loads none of them now, where it loaded them in every
iteration of each loop using them. The library's initialization calls its imports' initializations and registers its
types first, which the pass had to know reach none of the library's code. Taken as §15.1, one run each, the load 3.5
to 5.9, the times in `quest-{ssac,arm64}-constants.jsonl`:

| Program | Backend | With selects (§15.4) | With constants | Faster |
|---|---|--:|--:|--:|
| pidigits | ssac | 11.24 | 10.98 | 1.02x |
| | arm64 | 14.41 | 13.22 | 1.09x |
| smith-normal-form | ssac | 66.89 | 63.57 | 1.05x |
| | arm64 | 115.95 | 107.85 | 1.08x |

smith-normal-form through arm64 is 1.5 times C's 70.05 s, from 1.7; through ssac it is now faster than C.

## 16. The collector (2026-11-04)

The suite on the collector of [collector.md](collector.md) §8.3 against §13's Boehm times: the stop-the-world
mark-region collector of `runtime/quest_gc.c` with its bump allocation, the inline allocation sequence of
`ssa/passes/allocations` ([ssa.md](ssa.md) §4.1) in the SSA's backends, and the noscan space for layouts of scalars alone.

### 16.1. How they were taken

As §13.1 (`run.py time --clean --scale 0.25 --timeout 1800`, one run each, `--backend c`, `ssac`, and `arm64`, in that
order), then arm64 again under `QUEST_SKIP_PASSES=inlineAllocation`, which leaves each allocation a call of
`quest_alloc` for the runtime's slow path. The compiler was `./quest` from the working tree that became step 3's commit,
stage 2 built by C, with ssac still calling the runtime's `quest_alloc` out of line (§16.2 says what inlining it there
changed, measured apart). The machine was loaded throughout by another build and its check (load averages 4 to 19 at the
starts of the runs, against §13's 1.5 to 3.2), so `run.py` now records each run's processor time (user and system, from
`getrusage` of the child) beside its wall time, and the tables give both. A wall ratio divides by §13's wall time under
its lighter load; the processor ratio divides the after side's processor time by the same before wall time, since §13
recorded none, so the two bracket the truth and the processor one is the fairer where they differ. Neither is a clean
measurement; the suite is to be retaken on an idle machine after step 4 (§17). The times are in
`benchmarks/mlton/baselines/2026-11-04/`: `quest-c-step3.jsonl`, `quest-ssac-step3.jsonl`, `quest-arm64-step3.jsonl`,
and `quest-arm64-calls-step3.jsonl`. A wall time under a second is the first run of a fresh binary rather than the
program (tailfib's 0.23 s is 0.00 s of processor time), so the four small programs' wall ratios say nothing, and their
processor ratios little.

### 16.2. Programs

The ratio of step 3's time to §13's, by wall time and by processor time, ordered by the best ratio in the row:

| Benchmark | C | C, CPU | ssac | ssac, CPU | arm64 | arm64, CPU |
|---|--:|--:|--:|--:|--:|--:|
| wc-scanStream | 0.39 | 0.39 | 0.55 | 0.55 | 0.52 | 0.52 |
| tensor | 0.40 | 0.40 | 1.05 | 1.03 | 1.01 | 0.99 |
| barnes-hut | 0.48 | 0.47 | 0.68 | 0.67 | 0.66 | 0.62 |
| logic | 0.49 | 0.48 | 0.59 | 0.58 | 0.60 | 0.57 |
| simple | 0.51 | 0.50 | 0.62 | 0.60 | 0.66 | 0.63 |
| DLXSimulator | 0.53 | 0.52 | 0.70 | 0.68 | 0.74 | 0.72 |
| ratio-regions | 0.57 | 0.54 | 0.79 | 0.64 | 0.64 | 0.61 |
| even-odd | 0.98 | 0.79 | 0.99 | 0.81 | 0.57 | 0.50 |
| vliw | 0.59 | 0.56 | 0.76 | 0.73 | 0.68 | 0.66 |
| hamlet | 0.60 | 0.58 | 0.74 | 0.71 | 1.11 | 0.76 |
| tyan | 0.61 | 0.59 | 0.70 | 0.66 | 0.76 | 0.74 |
| mlyacc | 0.61 | 0.58 | 0.74 | 0.69 | 0.71 | 0.68 |
| tailmerge | 0.61 | 0.61 | 0.71 | 0.70 | 0.68 | 0.67 |
| psdes-random | 0.99 | 0.98 | 0.76 | 0.69 | 0.64 | 0.62 |
| count-graphs | 0.66 | 0.65 | 0.92 | 0.91 | 0.85 | 0.80 |
| model-elimination | 0.66 | 0.65 | 0.79 | 0.78 | 0.68 | 0.67 |
| knuth-bendix | 0.67 | 0.66 | 0.78 | 0.77 | 0.71 | 0.70 |
| boyer | 0.67 | 0.66 | 0.97 | 0.95 | 0.87 | 0.85 |
| nucleic | 0.69 | 0.66 | 0.82 | 0.77 | 0.80 | 0.77 |
| zebra | 0.70 | 0.69 | 0.82 | 0.81 | 0.78 | 0.77 |
| life | 0.72 | 0.70 | 0.85 | 0.83 | 0.84 | 0.82 |
| ray | 0.72 | 0.70 | 1.01 | 0.95 | 0.95 | 0.92 |
| raytrace | 0.73 | 0.71 | 0.86 | 0.83 | 0.88 | 0.82 |
| peek | 0.74 | 0.74 | 0.93 | 0.86 | 0.83 | 0.83 |
| lexgen | 0.77 | 0.74 | 0.91 | 0.88 | 0.93 | 0.88 |
| string-concat | 0.98 | 0.94 | 0.80 | 0.64 | 0.85 | 0.77 |
| tsp | 0.85 | 0.83 | 1.00 | 0.96 | 0.92 | 0.90 |
| fib | 0.98 | 0.67 | 1.03 | 0.72 | 0.85 | 0.72 |
| vector-rev | 0.98 | 0.95 | 0.90 | 0.86 | 0.98 | 0.96 |
| vector32-concat | 0.97 | 0.92 | 0.90 | 0.86 | 1.02 | 0.99 |
| tailfib | 0.92 | 0.01 | 0.93 | 0.02 | 1.00 | 0.90 |
| vector64-concat | 0.92 | 0.86 | 1.06 | 0.94 | 1.00 | 0.96 |
| flat-array | 0.93 | 0.92 | 1.05 | 1.05 | 1.02 | 0.99 |
| imp-for | 1.85 | 1.81 | 0.94 | 0.01 | 1.68 | 1.11 |
| zern | 0.96 | 0.92 | 0.97 | 0.92 | 0.99 | 0.95 |
| tak | 0.97 | 0.70 | 0.97 | 0.70 | 1.02 | 0.97 |
| pidigits | 0.98 | 0.97 | 0.99 | 0.98 | 0.97 | 0.97 |
| checksum | 1.00 | 1.00 | 1.08 | 1.04 | 1.52 | 1.10 |
| mpuz | 1.01 | 0.98 | 1.03 | 0.98 | 1.03 | 1.00 |
| mandelbrot | 1.01 | 0.96 | 1.04 | 0.99 | 1.08 | 1.01 |
| output1 | 1.02 | 1.02 | 1.16 | 1.05 | 1.05 | 1.05 |
| wc-input1 | 1.04 | 1.04 | 1.05 | 1.05 | 1.03 | 1.02 |
| md5 | 1.03 | 1.01 | 1.03 | 1.01 | 1.03 | 1.02 |
| smith-normal-form | 1.04 | 1.04 | 1.25 | 1.07 | 1.13 | 1.07 |
| matrix-multiply | 1.39 | 1.33 | 1.04 | 1.00 | 1.07 | 1.03 |
| fft | 1.07 | 1.02 | 1.12 | 1.07 | 1.24 | 1.17 |
| **geometric mean** | **0.79** | **0.69** | **0.89** | **0.69** | **0.88** | **0.82** |
| against MLton, before → after | 0.69 → 0.54 |  | 0.55 → 0.49 |  | 0.72 → 0.63 |  |

- **The allocation-heavy programs halve on C:** wc-scanStream 0.39, tensor 0.40, barnes-hut 0.48, logic 0.49, simple
  0.51, DLXSimulator 0.53, and the rest of the eleven that §3.1 found dominated by allocation and collection are at 0.57
  to 0.74. Against MLton, the suite's geometric mean goes from 0.69 to 0.54 of MLton's time through C, 0.55 to 0.49
  through ssac, and 0.72 to 0.63 through arm64 (`benchmarks/mlton/baselines/2026-10-28/compiled.jsonl`).
- **C gained more than the SSA's backends on the same programs** (wc-scanStream 0.39 against ssac's 0.55 and arm64's
  0.52). ssac's reason was that its printer declares every runtime symbol it calls as an opaque external and so called
  `quest_alloc` out of line, the header's inline copy in `quest_inline.c`, where C's printer gets the header's inline
  sequence from clang. The SSA's inline allocation pass now runs before ssac's printer as before arm64's: logic and
  wc-scanStream through ssac, the calls against the sequence, timed by hand at a quarter of the suite's counts (64 and
  2,048), twice each, were 10.5 and 10.6 s against 9.5 and 10.2 for logic and 16.7 and 16.8 against 11.6 and 11.7 for
  wc-scanStream, so 0.93 and 0.70; the ssac column above is without the pass.
- **Two losses are code placement, the rest the load's.** imp-for (C 1.85, arm64 1.11 by processor time) allocates 1.1
  billion one-word boxes and little else (collector.md §8.1's table), and matrix-multiply (C 1.39) allocates almost
  nothing (183 MB in 8 s: three collections, 0.6 ms of pauses). Both compile to the same C as before but for the
  allocation, and timed back to back against the Boehm release compiler's builds of them (`3ad3867e`, the commit before
  step 1, in its own tree) they took 10.4 s against 5.6 and 7.8 against 5.7. Neither time is the allocation sequence's.
  Compiled against variants of the header (`quest_alloc` in `runtime/quest_runtime.h`: the test of the checking flags,
  the cursor and limit of the object's space, the bump, the header's store, and a read-modify-write of the object's
  start bit), both programs run the same instructions in their inner loops whatever the variant, and their times swing
  with where clang places `main`'s loops, into which everything is inlined: without the start bit's five instructions,
  matrix-multiply takes 5.1 s (Boehm's build 5.7) and imp-for 7.4; without the flags' test, imp-for takes 14.7; with
  every loop aligned to 64 bytes (`-falign-loops=64`), imp-for takes 10.5 to 11.8 with the start bit or without it, and
  matrix-multiply 8.0 and 5.3 as before, so the loops' own alignment is not the whole of it (the same instructions at
  other addresses, on the same data, take 0.8 and 1.3 ns per inner iteration); and gathering the collector's five
  globals into one struct, so that the sequence takes one address instead of five, changes nothing (10.5 and 8.2). So
  these two ratios measure code placement, which the C backend does not control, and the sequence's own cost against
  `GC_malloc`'s call is at most what imp-for's best placement shows: 1.8 s more over 1.1 billion allocations, 1.6 ns
  each, against the collections it buys on the programs above. fft (1.02 to 1.17), checksum (arm64 1.10),
  smith-normal-form (1.04 to 1.07), and output1 (1.02 to 1.05) are within what the load did to the other programs by
  processor time, except that fft's arm64 loss is the inline sequence's (below).
- **Inline against calls on arm64:** the sequence pays where allocation is the cost and costs a few percent where it
  is not, and the geometric mean over the 46 is 0.99 by processor time (1.02 by wall, three programs hit by the load),
  so the pass is kept:

| Benchmark | calls (s) | inline (s) | inline / calls, wall | calls, CPU (s) | inline, CPU (s) | inline / calls, CPU |
|---|--:|--:|--:|--:|--:|--:|
| tailmerge | 25.71 | 19.89 | 0.77 | 25.47 | 19.59 | 0.77 |
| psdes-random | 20.50 | 17.20 | 0.84 | 20.26 | 16.75 | 0.83 |
| zebra | 24.29 | 20.44 | 0.84 | 24.01 | 20.15 | 0.84 |
| wc-scanStream | 99.34 | 87.77 | 0.88 | 99.00 | 87.41 | 0.88 |
| ratio-regions | 6.51 | 5.81 | 0.89 | 6.28 | 5.55 | 0.88 |
| vliw | 7.49 | 6.98 | 0.93 | 7.21 | 6.68 | 0.93 |
| barnes-hut | 10.75 | 10.32 | 0.96 | 10.45 | 9.70 | 0.93 |
| DLXSimulator | 12.49 | 11.72 | 0.94 | 12.25 | 11.42 | 0.93 |
| simple | 10.46 | 10.05 | 0.96 | 10.22 | 9.61 | 0.94 |
| peek | 142.12 | 135.28 | 0.95 | 141.84 | 134.82 | 0.95 |
| logic | 11.78 | 11.48 | 0.98 | 11.54 | 10.99 | 0.95 |
| tyan | 8.14 | 7.80 | 0.96 | 7.91 | 7.57 | 0.96 |
| pidigits | 43.48 | 42.51 | 0.98 | 43.17 | 42.24 | 0.98 |
| mlyacc | 8.17 | 8.11 | 0.99 | 7.80 | 7.69 | 0.99 |
| life | 9.42 | 9.32 | 0.99 | 9.18 | 9.08 | 0.99 |
| nucleic | 6.70 | 6.50 | 0.97 | 6.32 | 6.26 | 0.99 |
| vector64-concat | 5.25 | 5.20 | 0.99 | 5.03 | 4.98 | 0.99 |
| vector-rev | 10.89 | 10.83 | 0.99 | 10.64 | 10.60 | 1.00 |
| wc-input1 | 80.35 | 80.25 | 1.00 | 80.06 | 79.97 | 1.00 |
| string-concat | 2.46 | 2.40 | 0.97 | 2.17 | 2.17 | 1.00 |
| tensor | 16.97 | 16.99 | 1.00 | 16.72 | 16.75 | 1.00 |
| tak | 6.13 | 6.16 | 1.00 | 5.90 | 5.92 | 1.00 |
| model-elimination | 18.99 | 19.06 | 1.00 | 18.73 | 18.78 | 1.00 |
| boyer | 21.24 | 21.57 | 1.02 | 21.02 | 21.08 | 1.00 |
| zern | 5.52 | 5.54 | 1.00 | 5.29 | 5.31 | 1.00 |
| tailfib | 2.23 | 2.24 | 1.00 | 2.01 | 2.01 | 1.00 |
| ray | 11.71 | 11.69 | 1.00 | 11.27 | 11.31 | 1.00 |
| raytrace | 8.74 | 9.24 | 1.06 | 8.48 | 8.59 | 1.01 |
| vector32-concat | 7.75 | 7.85 | 1.01 | 7.51 | 7.61 | 1.01 |
| tsp | 11.37 | 11.55 | 1.02 | 11.09 | 11.31 | 1.02 |
| fib | 4.96 | 5.72 | 1.15 | 4.71 | 4.83 | 1.03 |
| md5 | 14.10 | 14.47 | 1.03 | 13.86 | 14.22 | 1.03 |
| output1 | 53.15 | 54.67 | 1.03 | 52.88 | 54.34 | 1.03 |
| mpuz | 8.56 | 8.80 | 1.03 | 8.33 | 8.56 | 1.03 |
| smith-normal-form | 1021.12 | 1119.57 | 1.10 | 1019.40 | 1056.55 | 1.04 |
| flat-array | 41.96 | 44.30 | 1.06 | 41.72 | 43.27 | 1.04 |
| mandelbrot | 4.97 | 5.27 | 1.06 | 4.75 | 4.93 | 1.04 |
| count-graphs | 9.86 | 10.71 | 1.09 | 9.62 | 10.01 | 1.04 |
| matrix-multiply | 7.10 | 7.44 | 1.05 | 6.87 | 7.19 | 1.05 |
| even-odd | 2.15 | 2.35 | 1.09 | 1.92 | 2.05 | 1.06 |
| knuth-bendix | 30.79 | 32.43 | 1.05 | 30.15 | 32.12 | 1.07 |
| lexgen | 6.81 | 7.34 | 1.08 | 6.48 | 6.96 | 1.07 |
| checksum | 13.66 | 20.26 | 1.48 | 13.42 | 14.72 | 1.10 |
| imp-for | 5.50 | 8.89 | 1.62 | 5.27 | 5.89 | 1.12 |
| hamlet | 8.08 | 12.74 | 1.58 | 7.78 | 8.69 | 1.12 |
| fft | 5.44 | 6.37 | 1.17 | 5.21 | 6.03 | 1.16 |
| **geometric mean** (46) | | | **1.02** | | | **0.99** |

### 16.3. The compiler's own build

The driver (`questlang/driver/main.quest`) built from an empty build directory with `-j 8`, twice each, alternating:
the Boehm release compiler `3ad3867e` in its own tree against `./quest` here, under `/usr/bin/time -l`, at load 3
to 4.

| Compiler | Wall (s) | User + system (s) | Largest resident set (GB) |
|---|--:|--:|--:|
| `3ad3867e`, Boehm | 28.3, 28.0 | 142.8, 141.9 | 1.26 |
| Step 3 | 23.3, 23.3 | 109.0, 109.6 | 3.77 |

The build takes 0.83 of the wall time and 0.77 of the processor time, and three times the memory. The collector's
statistics (`QUEST_GC_STATS=1`) of the same build in one process (`-j 1`): 23 collections, 5.0 s of pauses in all
and 994 ms the longest, 42.2 GB allocated, 9.9 GB the most in blocks at once, 848 MB the most live at once, in 1,784
MB of lines; 20.3 million objects live at the end, 84 MB of them large. The memory is the trigger's: a block with one
live line counts as in use, the target is twice the blocks in use after a collection, and after the compiler's
collections the blocks in use are 3.2 times the live lines and 6.6 times the live bytes (a `-j 8` worker's
sixteenth: 223 MB live in 458 MB of lines in 1,485 MB of blocks), so a worker's heap reaches 2.2 GB for 223 MB of
data. Live lines against live bytes, the fragmentation that recycling cannot recover and that step 7 would, is 2.1
here; step 4 records it again with minor collections, which reclaim the young blocks before they scatter, and
should count a recyclable block's holes as free when it sets the target.

## 17. Generations (2026-11-05)

The suite on the collector of [collector.md](collector.md) §8.4 against §16's step 3 times: sticky mark bits, minor
collections every nursery of blocks taken (64 MB, adapting to what survives), the object barrier logging and the slot
barrier marking cards, and the full collections as before.

### 17.1. How they were taken

As §16.1 (`run.py time --clean --scale 0.25 --timeout 1800`, one run each, `--backend c`, `ssac`, and `arm64`, in that
order), by `./quest` from the working tree that became step 4's commit, stage 2 built by C from a clean stage build (ABI
70), after `tools/check` had passed on the same tree. The machine was idle but for another session's single benchmark
run (load averages 1.2 to 3.5 at the starts of the runs); both wall and processor times are given, and the ratios of
each to §16's own, which were taken under a heavier load: where the two differ by much (imp-for, hamlet, and checksum
through arm64), it is §16's wall time that the load stretched, and the processor ratio is the one to read. The suite was
taken twice. The first taking, with the nursery at 8 MB, is what §17.2's second paragraph and its table come from, and
it changed the default to 64 MB; the table below is the second, at 64 MB. The times are in
`benchmarks/mlton/baselines/2026-11-05/`: `quest-c-step4.jsonl`, `quest-ssac-step4.jsonl`, and
`quest-arm64-step4.jsonl`; the first taking's are beside them as `-step4-nursery8.jsonl`, and ssac's with its
allocations left as calls (`QUEST_SKIP_PASSES=inlineAllocation`) as `quest-ssac-calls-step4.jsonl`. The ssac column
carries the inline allocation sequence too, which §16.2 measured apart from the suite on two programs, since ssac's
suite in §16 was taken without it; §17.2's last paragraph separates the two.

### 17.2. Programs

The ratio of step 4's time to step 3's, by wall time and by processor time, ordered by the best ratio in the row:

| Benchmark | C | C, CPU | ssac | ssac, CPU | arm64 | arm64, CPU |
|---|--:|--:|--:|--:|--:|--:|
| hamlet | 1.06 | 1.06 | 1.14 | 1.15 | 0.60 | 0.85 |
| imp-for | 0.94 | 0.95 | 1.07 | – | 0.61 | 0.88 |
| checksum | 0.97 | 0.97 | 0.94 | 0.95 | 0.66 | 0.89 |
| wc-scanStream | 0.97 | 0.97 | 0.68 | 0.68 | 0.97 | 0.97 |
| ratio-regions | 1.04 | 1.04 | 0.74 | 0.86 | 1.01 | 1.01 |
| smith-normal-form | 0.96 | 0.96 | 0.80 | 0.93 | 0.89 | 0.94 |
| peek | 0.97 | 0.97 | 0.81 | 0.87 | 0.85 | 0.85 |
| tailmerge | 0.96 | 0.96 | 0.84 | 0.84 | 0.95 | 0.95 |
| fib | 1.04 | 1.03 | 1.01 | 1.00 | 0.85 | 0.96 |
| output1 | 0.98 | 0.98 | 0.85 | 0.93 | 0.96 | 0.96 |
| tsp | 0.99 | 0.99 | 0.85 | 0.87 | 0.98 | 0.98 |
| simple | 0.98 | 0.98 | 0.86 | 0.85 | 0.96 | 0.98 |
| fft | 1.01 | 1.00 | 0.99 | 0.98 | 0.86 | 0.86 |
| DLXSimulator | 0.99 | 0.99 | 0.86 | 0.85 | 0.95 | 0.95 |
| logic | 0.98 | 0.98 | 0.87 | 0.86 | 0.92 | 0.94 |
| nucleic | 0.98 | 0.97 | 0.87 | 0.88 | 0.97 | 0.96 |
| count-graphs | 1.01 | 1.00 | 1.04 | 1.03 | 0.87 | 0.90 |
| barnes-hut | 1.07 | 1.07 | 0.88 | 0.87 | 0.95 | 0.98 |
| mlyacc | 0.99 | 0.98 | 0.89 | 0.87 | 0.95 | 0.94 |
| tyan | 0.98 | 0.98 | 0.89 | 0.90 | 0.98 | 0.98 |
| vector64-concat | 1.00 | 0.99 | 0.89 | 0.93 | 0.98 | 0.98 |
| life | 0.99 | 0.98 | 0.90 | 0.89 | 0.95 | 0.95 |
| ray | 0.98 | 0.97 | 0.90 | 0.92 | 0.99 | 0.98 |
| even-odd | 1.02 | 1.01 | 1.01 | 0.98 | 0.91 | 0.93 |
| raytrace | 0.98 | 0.98 | 0.97 | 0.96 | 0.92 | 0.95 |
| lexgen | 0.99 | 0.99 | 0.99 | 0.98 | 0.93 | 0.91 |
| mandelbrot | 0.99 | 0.98 | 0.96 | 0.95 | 0.93 | 0.95 |
| matrix-multiply | 0.97 | 0.98 | 0.96 | 0.96 | 0.94 | 0.94 |
| vector-rev | 0.95 | 0.95 | 1.00 | 1.00 | 0.94 | 0.93 |
| flat-array | 0.98 | 0.98 | 0.94 | 0.94 | 0.94 | 0.96 |
| model-elimination | 0.97 | 0.97 | 1.33 | 1.33 | 0.95 | 0.95 |
| wc-input1 | 0.96 | 0.96 | 0.95 | 0.95 | 0.97 | 0.97 |
| md5 | 0.97 | 0.97 | 0.99 | 0.99 | 0.95 | 0.95 |
| mpuz | 0.98 | 0.97 | 0.98 | 0.97 | 0.95 | 0.95 |
| psdes-random | 0.97 | 0.97 | 1.22 | 1.33 | 0.95 | 0.97 |
| knuth-bendix | 0.96 | 0.96 | 1.00 | 1.00 | 0.95 | 0.96 |
| vector32-concat | 1.02 | 0.99 | 0.96 | 0.94 | 0.96 | 0.95 |
| zebra | 0.96 | 0.96 | 1.08 | 1.08 | 1.23 | 1.23 |
| tensor | 0.98 | 0.98 | 0.96 | 0.96 | 0.98 | 0.98 |
| string-concat | 0.96 | 0.96 | 1.01 | 0.98 | 1.02 | 0.98 |
| pidigits | 0.97 | 0.97 | 0.98 | 0.98 | 0.98 | 0.98 |
| zern | 0.97 | 0.97 | 0.98 | 0.98 | 0.99 | 0.98 |
| tak | 1.05 | 1.03 | 1.04 | 1.01 | 0.98 | 0.98 |
| boyer | 0.99 | 0.99 | 1.05 | 1.06 | 0.98 | 0.97 |
| vliw | 1.00 | 0.98 | 1.14 | 1.15 | 0.99 | 0.99 |
| tailfib | 1.10 | – | 1.14 | – | 1.00 | 0.99 |
| **geometric mean** | **0.99** | **0.98** | **0.95** | **0.96** | **0.93** | **0.95** |
| against MLton, before → after | 0.54 → 0.54 |  | 0.49 → 0.47 |  | 0.63 → 0.59 |  |

- **Level with step 3 through C, ahead of it through the SSA's backends.** The geometric means are 0.99 by wall time and
  0.98 by processor time through C, 0.95 and 0.96 through ssac, and 0.93 and 0.95 through arm64; against MLton the suite
  goes from 0.54 to 0.54 of MLton's time through C, 0.49 to 0.47 through ssac, and 0.63 to 0.59 through arm64. Some of
  the gain is step 3's load (C's code is the same but for the barriers, and its processor ratio of 0.98 is about what
  that load cost), and arm64's three best wall ratios (hamlet, imp-for, checksum, 0.60 to 0.66) are 0.85 to 0.89 by
  processor time. Two programs still lose through C, barnes-hut (1.07) and hamlet (1.06), for the reason of the next
  paragraph, less of it. arm64's zebra (1.23) is one run's: the same binary run three more times took 20.2, 24.9, and
  20.7 s, so it has two speeds, by where a run's stack and heap land, and the faster is 0.99 of step 3's.

- **The nursery's size is what the first taking measured.** With the 8 MB the design gave it, the suite lost to step 3
  through C: 1.03 by both times over the 46 (`quest-c-step4-nursery8.jsonl`; 0.97 and 0.95 through ssac and arm64), and
  1.10 to 1.17 on the programs that allocate most. The same binaries of the ten that lost most, run again at other sizes
  and with minor collections off (`QUEST_GC_NURSERY`; processor seconds, one run each, the 8 MB column the mean of two):

| Benchmark | 8 MB (s) | 16 MB | 32 MB | 64 MB | none | 64 MB / 8 MB | none / 8 MB |
|---|--:|--:|--:|--:|--:|--:|--:|
| barnes-hut | 10.52 | 9.89 | 9.99 | 10.06 | 9.07 | 0.96 | 0.86 |
| mlyacc | 8.56 | 8.00 | 7.53 | 7.46 | 7.48 | 0.87 | 0.87 |
| DLXSimulator | 14.74 | 14.31 | 13.28 | 13.02 | 12.91 | 0.88 | 0.88 |
| boyer | 24.49 | 23.82 | 23.02 | 22.14 | 21.98 | 0.90 | 0.90 |
| tailmerge | 36.17 | 36.30 | 36.34 | 32.97 | 32.61 | 0.91 | 0.90 |
| wc-scanStream | 54.74 | 54.38 | 53.27 | 50.25 | 49.90 | 0.92 | 0.91 |
| vliw | 7.21 | 6.96 | 7.36 | 6.71 | 6.61 | 0.93 | 0.92 |
| tyan | 7.77 | 7.69 | 7.56 | 7.31 | 7.19 | 0.94 | 0.92 |
| hamlet | 9.32 | 8.96 | 8.66 | 8.99 | 8.99 | 0.96 | 0.96 |
| ratio-regions | 5.34 | 5.35 | 5.06 | 5.42 | 5.37 | 1.01 | 1.01 |
| **geometric mean, against 8 MB** | | **0.97** | **0.95** | **0.93** | **0.91** | | |

The loss is the minor collections', not the barriers', and it is not their pauses: barnes-hut's collections pause 0.40 s
in all at 8 MB (1,725 minor, 12 full) and 0.33 s with full ones alone (89), of 10 s. It is where allocation goes
afterwards. A minor collection leaves its survivors where they are, one or two percent of the nursery's bytes in small
objects scattered over nearly every block it filled, and the marks are sticky until the next full collection, so
allocation, which takes a block's holes before a free block, hops between ever smaller holes: barnes-hut's 34 GB went
into 32.7 million holes of 1.0 KB on average at 8 MB, 12.9 million of 2.7 KB at 64 MB, and 2.1 million of 16 KB with
full collections alone (`QUEST_GC_STATS` counts the holes), and by a profile (`profile.py`) the slow path took four
times the samples at 8 MB that it took with none, and the program's two hot functions 13 and 8 percent more. What full
collections alone cost instead is memory: barnes-hut's heap reaches 451 MB for 3 MB of live data, since a block with one
live line counts as in use and the target is twice the blocks in use, against 67 MB at 8 MB and 211 MB at 64. The
default is now 64 MB, the heap's least size (so a heap whose blocks in use stay under half of that has full collections
alone), which takes most of the loss back here and all of it on the compiler's build (§17.3). The rest is what moving
the young survivors would recover ([collector.md](collector.md) §9.1).

- **ssac's losses are the inline allocation sequence's, and so are its gains.** model-elimination (1.33) and
  psdes-random (1.22) do not move with the nursery, and a profile shows no barrier in them. ssac's suite has the
  sequence for the first time here, and against its own build with the allocations left as calls
  (`QUEST_SKIP_PASSES=inlineAllocation`), by processor time:

| Benchmark | calls (s) | inline (s) | inline / calls, wall | calls, CPU (s) | inline, CPU (s) | inline / calls, CPU |
|---|--:|--:|--:|--:|--:|--:|
| wc-scanStream | 65.80 | 45.33 | 0.69 | 65.14 | 44.96 | 0.69 |
| simple | 8.56 | 7.41 | 0.87 | 8.31 | 7.15 | 0.86 |
| peek | 95.86 | 83.06 | 0.87 | 95.59 | 82.79 | 0.87 |
| logic | 11.03 | 9.60 | 0.87 | 10.76 | 9.34 | 0.87 |
| tailmerge | 19.33 | 17.05 | 0.88 | 19.04 | 16.78 | 0.88 |
| DLXSimulator | 11.56 | 10.32 | 0.89 | 11.26 | 9.98 | 0.89 |
| ratio-regions | 5.56 | 5.03 | 0.90 | 5.30 | 4.77 | 0.90 |
| barnes-hut | 9.92 | 8.99 | 0.91 | 9.63 | 8.71 | 0.90 |
| mlyacc | 6.94 | 6.44 | 0.93 | 6.49 | 5.92 | 0.91 |
| nucleic | 5.93 | 5.49 | 0.93 | 5.67 | 5.24 | 0.92 |
| life | 7.98 | 7.43 | 0.93 | 7.74 | 7.19 | 0.93 |
| md5 | 12.35 | 12.95 | 1.05 | 12.11 | 12.70 | 1.05 |
| count-graphs | 30.52 | 33.54 | 1.10 | 30.23 | 33.03 | 1.09 |
| zebra | 17.32 | 19.17 | 1.11 | 17.03 | 18.88 | 1.11 |
| boyer | 49.26 | 55.23 | 1.12 | 48.99 | 54.67 | 1.12 |
| hamlet | 8.21 | 9.57 | 1.17 | 7.90 | 9.27 | 1.17 |
| vliw | 7.39 | 8.81 | 1.19 | 7.05 | 8.50 | 1.21 |
| model-elimination | 26.81 | 37.22 | 1.39 | 26.55 | 36.93 | 1.39 |
| psdes-random | 13.96 | 19.34 | 1.39 | 13.70 | 19.09 | 1.39 |
| **geometric mean** (46) | | | **1.00** | | | **1.00** |

The other 25 are within 0.94 to 1.04, and the geometric mean over the 46 is 1.00 by either time. The sequence is the
same SSA that arm64 compiles to a gain on these programs (§16.2: psdes-random 0.83, model-elimination 1.00), printed as
C with every load and store through a `char *` and compiled without strict aliasing, and what clang makes of it varies
as it did for C's own allocation in §16.2 (psdes-random takes 19 s through C too, and 14 s through ssac with calls);
marking the slow path's branch unlikely changes nothing. ssac keeps the pass: it costs nothing on the whole, and it is
the path arm64 and the JIT take, which ssac is there to test.

### 17.3. The compiler's own build

The driver (`questlang/driver/main.quest`) built from an empty build directory with `-j 8` under `/usr/bin/time -l`,
twice at each nursery, alternating, on an idle machine (load 1.2); §16.3's step 3 line (full collections alone) for
comparison:

| Collector | Wall (s) | User + system (s) | Largest resident set (GB) |
|---|--:|--:|--:|
| Step 3 (§16.3) | 23.3, 23.3 | 109.0, 109.6 | 3.77 |
| Step 4, nursery 8 MB | 24.6, 24.5 | 117.5, 116.8 | 1.22 |
| 32 MB | 23.5, 23.4 | 111.9, 111.3 | 1.34 |
| 64 MB, the default | 22.6, 22.6 | 106.6, 106.4 | 1.39 |
| 128 MB | 21.9, 21.9 | 102.8, 102.9 | 1.65 |
| no minor collections | 22.6, 22.6 | 106.1, 106.3 | 3.50 |

At the default the build takes 0.97 of step 3's wall time and processor time in 0.37 of its memory; at 8 MB it took 1.05
and 1.07 in 0.32, which is what the first taking found, and with no minor collections it is step 3's collector but for
the barriers, which cost it nothing that shows. The times fall steadily as the nursery grows, for the reason §17.2
gives, and the memory rises past 64 MB, so the default is there.

The collector's statistics (`QUEST_GC_STATS=each`) of the same build in one process (`-j 1`) at the default: 9 full
collections, pausing 1.75 s in all and 876 ms at the longest; 271 minor collections, pausing 2.32 s in all and 27 ms at
the longest (the nursery adapts upward on the compiler: 160 MB a minor collection, on average), with 1.75 GB surviving
them of the 43.4 GB allocated, 4.0 percent; 247,000 objects logged and 589,000 cards marked; 2.57 GB the most in blocks
at once (step 3: 9.9 GB); and 1,067 MB live at the end in 2,259 MB of lines, 2.1 bytes of lines for a live byte, as in
step 3. The allocation went into 87 million holes, half a kilobyte each. With the 8 MB nursery the same build had 1,949
minor collections pausing 3.06 s (10 ms the longest) and 9 full ones pausing 2.30 s. The longest pause is still a full
collection's, most of a second, which is step 6's to shorten (§19.3: 12 ms).

A REPL session, the transcripts of `tests/repl` replayed twenty times through `./quest -i` (4.4 GB allocated in 2.1 s):
22 minor collections pausing 38.5 ms in all and 8 full ones pausing 14.7 ms, 3.4 ms the longest of either; 13.1 MB live
at the end in 28.5 MB of lines, 2.2 to one; 241 MB the most in blocks. With the 8 MB nursery it had 184 minor
collections pausing 166 ms and 2 full ones, in 121 MB.

## 18. Stack maps (2026-11-05)

The arm64 backend on the collector of [collector.md](collector.md) §8.5 against §17's step 4: each frame of native
code scanned by the map of its call, the words live across it and no others ([arm64.md](arm64.md) §3.13), and dead
values' slots no longer cleared.

### 18.1. How they were taken

As §17.1, `--backend arm64` alone (the change is the arm64 backend's and the collector's stack scan; C's code and its
frames, scanned whole, are as they were), by `./quest` from the working tree that became step 5's commit (ABI 72), after
`tools/check` had passed on it. The machine was idle (load averages 1.7 to 2.1). The times are in
`benchmarks/mlton/baselines/2026-11-05/quest-arm64-step5.jsonl`.

### 18.2. Programs

The ratio of step 5's time to step 4's through arm64, for the programs at 0.98 or under and at 1.03 or over by
processor time:

| Benchmark | step 4 (s) | step 5 (s) | step 5 / step 4, wall | step 4, CPU (s) | step 5, CPU (s) | step 5 / step 4, CPU |
|---|--:|--:|--:|--:|--:|--:|
| zebra | 25.04 | 20.44 | 0.82 | 24.71 | 20.12 | 0.81 |
| mpuz | 8.39 | 7.62 | 0.91 | 8.14 | 7.37 | 0.91 |
| barnes-hut | 9.80 | 9.41 | 0.96 | 9.52 | 9.14 | 0.96 |
| life | 8.87 | 8.65 | 0.98 | 8.61 | 8.40 | 0.98 |
| hamlet | 7.64 | 7.48 | 0.98 | 7.37 | 7.19 | 0.98 |
| wc-scanStream | 85.29 | 83.50 | 0.98 | 84.94 | 83.15 | 0.98 |
| fft | 5.46 | 5.38 | 0.98 | 5.20 | 5.12 | 0.98 |
| tailfib | 2.25 | 2.47 | 1.10 | 1.99 | 2.22 | 1.11 |
| psdes-random | 16.42 | 19.98 | 1.22 | 16.16 | 19.72 | 1.22 |
| **geometric mean** (46) | | | **1.00** | | | **1.00** |

- **Level with step 4:** the geometric mean over the 46 is 1.00 by either time, and the 37 programs not shown are within
  0.99 to 1.02. The maps cost a running program nothing, being read only at a collection, and what the backend no longer
  does, clearing a dead value's slot, was a store in a few loops: mpuz, a fifth of whose `assign` samples were those
  stores (§24.3), takes 0.91 of its time. zebra's 0.82 is step 4's run at the slower of its two
  speeds (§17.2). tailfib's 1.11 is two seconds of a loop whose code is the same, twelve bytes further on (the three
  instructions that register the frame table come before it in the unit): built by both compilers and run twice each, it
  took 2.96 and 2.99 s against 3.04 and 3.22.

- **psdes-random's 1.22 is a pair of stores.** The same binary takes 19.8 to 20.2 s run after run, and step 4's
  compiler's code for it 16.1 s against the same runtime, so it is the code. With the object's own address the base of
  both of a tuple's stores (collector.md §8.5: the allocation's base is no longer a pointer), the backend's pairing
  merges them into one `stp`, where step 4 had two stores from two bases, and the loop that follows loads one of the two
  words alone, which the processor does not forward from a pair's store. ssa.md §4.1 records the same hazard from the
  loads' side, on the same program. The commit after this one leaves such a pair of stores apart ([arm64.md](arm64.md)
  §3.5), and psdes-random takes 16.3 s.

### 18.3. The compiler's own build

The compiler built by the arm64 backend (`./quest compile --backend arm64 questlang/driver/main.quest`), building the
driver in one process (`-j 1`) under `QUEST_GC_STATS=1`: step 4's, step 5's, and step 5's with the tables unread
(`QUEST_GC_MAPS=0`), which scans every frame whole and has no clears either:

| Compiler | Wall (s) | Live at most (MB) | Largest resident set (GB) |
|---|--:|--:|--:|
| Step 4's | 70.0 | 1,083 | 2.87 |
| Step 5's | 70.4, 69.7 | 1,063, 1,061 | 2.85, 2.84 |
| Step 5's, tables unread | 69.7, 69.7 | 1,145, 1,136 | 2.90, 2.88 |

- **The live data is 2 percent less than with step 4's clears, and 7 percent less than whole frames without them,**
  which is what the maps are worth to this program's memory: its frames held few dead pointers once step 4's backend
  cleared the slots, and the maps do a little better than the clears did (a dead register's saved copy and a slot dead
  across this call but stored later are skipped too). The time is the same. Each run scans about 8,400 frames by their
  tables and 3,450 whole (the runtime's and the collector's own, and the functions that enter a `try`), 16 and 6 a
  collection.

- **The tables are 822 KB, 13 percent of the code's size,** in `__TEXT,__const` (2.10 MB to 2.92 MB), and the code is
  125 KB smaller without the clears (6.47 MB to 6.35 MB), so the binary grows 3.5 percent (21.5 MB to 22.3 MB). Nothing
  reads the tables until a collection walks a frame of their unit.

## 19. Incremental marking (2026-11-05)

The collector of [collector.md](collector.md) §8.6 against §18's step 5: a full collection that the heap's growth asks
for marks in slices between which the program runs, and allocations during it take the slow path.

### 19.1. How they were taken

As §17.1, `--backend c` and `--backend arm64`, by `./quest` from the working tree that became step 6's commit (ABI 73),
after `tools/check` had passed on it. The machine was idle but for another session's single benchmark run (load averages
1.6 to 2.9). The suite was taken twice: the first taking, with every full collection the heap asked for a cycle, is what
§19.2's second paragraph comes from, and it added the condition the second was taken with. The times are in
`benchmarks/mlton/baselines/2026-11-05/`: `quest-c-step6.jsonl` and `quest-arm64-step6.jsonl`, and the first taking's
with `-every` in their names. Step 5 changed nothing of C's, so C's column is against §17's step 4.

### 19.2. Programs

Through C, step 6's time against step 4's, for the programs at 0.97 or under and at 1.03 or over by processor time:

| Benchmark | step 4 (s) | step 6 (s) | step 6 / step 4, wall | step 4, CPU (s) | step 6, CPU (s) | step 6 / step 4, CPU |
|---|--:|--:|--:|--:|--:|--:|
| imp-for | 10.30 | 9.01 | 0.87 | 10.05 | 8.75 | 0.87 |
| life | 8.79 | 8.54 | 0.97 | 8.53 | 8.29 | 0.97 |
| even-odd | 1.22 | 1.20 | 0.99 | 0.97 | 0.94 | 0.97 |
| peek | 77.05 | 80.89 | 1.05 | 76.78 | 80.57 | 1.05 |
| **geometric mean** (46) | | | **1.00** | | | **1.00** |

Through arm64, against step 5's:

| Benchmark | step 5 (s) | step 6 (s) | step 6 / step 5, wall | step 5, CPU (s) | step 6, CPU (s) | step 6 / step 5, CPU |
|---|--:|--:|--:|--:|--:|--:|
| psdes-random | 19.98 | 16.26 | 0.81 | 19.72 | 16.00 | 0.81 |
| tailfib | 2.47 | 2.34 | 0.95 | 2.22 | 2.06 | 0.93 |
| ray | 11.83 | 11.62 | 0.98 | 11.32 | 11.03 | 0.97 |
| mlyacc | 7.70 | 7.93 | 1.03 | 7.28 | 7.48 | 1.03 |
| **geometric mean** (46) | | | **0.99** | | | **0.99** |

- **Level with what came before:** 1.00 by either time through C over the 46 programs, and 0.99 through arm64. A program
  whose full collections take under 10 ms has none of them as cycles (below), which is nearly every program here, so
  what the suite measures of this step is the allocation path's change, the header word stored by whichever path
  allocates: nothing. imp-for's 0.87 is its placement again (§16.2; it was 1.06 in the first taking below, of the same
  code). arm64's psdes-random (0.81) and tailfib (0.93) are not this step's: the commit between the two leaves a pair of
  stores apart when the loop after reads half of it (§18.2), and tailfib's twelve bytes have moved again.

- **The first taking, with every full collection the heap asked for a cycle, lost 2 percent through C**
  (`quest-c-step6-every.jsonl`, `quest-arm64-step6-every.jsonl`; 1.00 through arm64 with psdes-random's gain in it), and
  the same programs through both backends. Through C, those at 1.04 or over:

| Benchmark | step 4 (s) | every one a cycle (s) | every one a cycle / step 4, wall | step 4, CPU (s) | every one a cycle, CPU (s) | every one a cycle / step 4, CPU |
|---|--:|--:|--:|--:|--:|--:|
| vliw | 6.86 | 7.05 | 1.03 | 6.53 | 6.77 | 1.04 |
| logic | 12.28 | 12.76 | 1.04 | 12.02 | 12.50 | 1.04 |
| DLXSimulator | 13.10 | 13.76 | 1.05 | 12.79 | 13.44 | 1.05 |
| imp-for | 10.30 | 10.91 | 1.06 | 10.05 | 10.64 | 1.06 |
| hamlet | 9.08 | 9.65 | 1.06 | 8.76 | 9.33 | 1.06 |
| ratio-regions | 5.11 | 5.69 | 1.11 | 4.86 | 5.42 | 1.11 |
| tailmerge | 32.33 | 37.86 | 1.17 | 32.07 | 37.61 | 1.17 |
| **geometric mean** (46) | | | **1.02** | | | **1.02** |

tailmerge shows why. Its live data is 15 MB in the heap's least size, 64 MB, and it has 1,535 full collections in 19 s,
5 ms each and 21 ms at the longest: the same binary through arm64, at the suite's count, with the cycles' pace and the
allocation between slices varied (`QUEST_GC_PACE`, `QUEST_GC_SLICE`):

| Full collections | Wall (s) | Their pauses in all (s) | Longest pause (ms) | Born marked (MB) |
|---|--:|--:|--:|--:|
| stopping the world | 18.8 | 8.4 | 21.1 | – |
| cycles, pace 4, slices 32 KB apart | 21.8 | 10.3 | 1.4 | 4,365 |
| pace 16 | 19.9 | 9.3 | 0.4 | 1,103 |
| pace 16, slices 8 KB apart | 19.9 | 9.3 | 0.2 | 1,091 |
| pace 64, slices 8 KB apart | 19.5 | 9.1 | 1.2 | 275 |

As cycles, those collections cost the slow path's call for each allocation made while one runs and a scan of every
object born then (4.4 GB of the 75 GB allocated at pace 4), and what they buy is a pause of 1.4 ms in place of one of
21. A faster pace shortens the cycles and shrinks the loss without removing it. So a full collection is a cycle only
when the last one took longer than a pause may, 10 ms (`QUEST_GC_PAUSE`; 0 makes every one a cycle, as in this taking),
and tailmerge has its old time: 18.5 s.

### 19.3. The compiler's own build, and a REPL session

The driver built from an empty build directory with `-j 8` under `/usr/bin/time -l`, three times each way, alternating,
with full collections in cycles and with `QUEST_GC_INCREMENTAL=0`, which stops the world for each:

| Full collections | Wall (s) | User + system (s) | Largest resident set (GB) |
|---|--:|--:|--:|
| in cycles (when the last took over 10 ms) | 21.1, 21.1, 21.3 | 108.3, 109.1, 108.7 | 1.54, 1.54, 1.35 |
| stopping the world | 21.0, 21.4, 21.1 | 108.4, 109.8, 108.2 | 1.37, 1.37, 1.39 |

The same build in one process (`-j 1`), and the REPL session of §17.3 (the transcripts of `tests/repl` replayed twenty
times), by `QUEST_GC_STATS`:

| | Build, cycles | Build, stopping the world | REPL, cycles | REPL, stopping the world |
|---|--:|--:|--:|--:|
| Wall (s) | 65.7 | 65.2 | 2.25 | 2.25 |
| Full collections | 9, 6 of them cycles | 9 | 9, all cycles | 9 |
| their pauses in all (ms) | 2,202 | 1,360 | 20.5 | 17.1 |
| the longest (ms) | 11.6 | 660 | 0.65 | 3.75 |
| a cycle's first pause, longest (ms) | 1.3 | | 0.65 | |
| slices | 7,013 | | 77 | |
| a slice, longest (ms) | 2.5 | | 0.44 | |
| a cycle's last pause, longest (ms) | 2.3 | | 0.36 | |
| last pauses that gave up | 0 | | 0 | |
| allocated during cycles (MB) | 247 | | 2 | |
| Minor collections | 271 | 276 | 22 | 22 |
| their pauses in all (ms) | 2,266 | 2,358 | 41 | 41 |
| the longest (ms) | 29.7 | 24.0 | 3.7 | 3.7 |
| Most in blocks (MB) | 2,894 | 2,817 | 247 | 245 |
| Largest resident set (GB) | 3.15 | 3.08 | 0.29 | 0.28 |

- **The longest pause of a full collection goes from 660 ms to 12 ms on the build,** and that one is a collection that
  stopped the world and ran over, after which the rest are cycles: within the cycles the longest first pause is 1.3 ms,
  the longest slice 2.5 ms, and the longest last pause 2.3 ms, none of which gave its work back. The build takes the
  same time either way, in one process and in eight. Marking in slices is 1.6 times the work of marking at once (2.2 s
  against 1.4), since the slices also scan the 247 MB born while they ran and what the barriers logged, and since 7,000
  starts are colder than nine; it is 3 percent of the build's time.

- **The slow path during a cycle costs nothing that shows:** 247 MB of the build's 43.5 GB, 0.6 percent, is allocated
  while a cycle runs, 41 MB a cycle, which is also how far the heap passes its target and the nursery its size before
  the cycle's sweep (the most in blocks rises 3 percent, the resident set 2; with eight workers the largest resident set
  was 0.17 GB more in two runs of three). The fallback the design kept, a flag word on the inline path of every
  allocation, is not needed.

- **A slice is bounded:** it marks 4 bytes for each byte allocated since the last, a megabyte at most, the rest of a
  large allocation's share left to the slices that follow; before the bound a slice after a 4 MB table's allocation took
  16 ms. An object over 128 KB is scanned a piece at a time; before that a slice that met a large table took 13 ms.

- **The REPL session's full collections are 2 ms each and stop the world;** the cycles' column is with
  `QUEST_GC_PAUSE=0`, which makes each a cycle, to show them: no pause over 0.65 ms.

- **The longest pause of any kind is now a minor collection's,** 30 ms on the build (9 ms on average), where the nursery
  has adapted to 160 MB a collection and 6 MB survive each. That, not the full collections, is what is left of the
  collector's latency.

### 19.4. On the tree with §15's changes (2026-11-06)

§16 to §19 were measured on trees without §15's changes (the library's integers, `ssa/passes/selects`, and `ssa/passes/constants`),
which reached the main branch while the collector was being written. The collector's commits were then replayed onto
them, and the ABI numbers and section numbers in these sections are the replayed ones. The suite was not retaken. The
compiler's own build was, as in §19.3 with full collections in cycles, three times with `-j 8` and once with `-j 1`,
on an idle machine (load 1.8), by `./quest` from the replayed step 6 (ABI 73), and it is as it was:

| | Step 6 (§19.3) | Replayed |
|---|--:|--:|
| Wall, `-j 8` (s) | 21.1, 21.1, 21.3 | 21.0, 21.2, 21.1 |
| User + system (s) | 108.3, 109.1, 108.7 | 109.5, 109.6, 109.8 |
| Largest resident set (GB) | 1.54, 1.54, 1.35 | 1.55, 1.55, 1.44 |
| Wall, `-j 1` (s) | 65.7 | 66.2 |
| A full collection's pause, longest (ms) | 11.6 | 10.8 |
| A slice, longest (ms) | 2.5 | 3.6 |
| A minor collection's pause, longest (ms) | 29.7 | 27.7 |

`ssa/passes/constants` makes as many globals constant with the collector as without (123 globals stay writable in the SSA
goldens on both trees), now that it takes the registrations of roots and frame tables and the barriers as running no
Quest code, and `ssa/passes/selects` makes the same 32 selects there.

## 20. Closing part of the gap to MLton (2026-11-06)

Five changes from the MLton performance review (`2e475381`, 2026-11-03, deleted once done), items 1 to 5, and one the
suite called for, each removing work MLton does not do on peek, wc-scanStream, ratio-regions, or zebra, made as the
steps of a plan (`docs/mlton-gap.md`, retired into this section; its step 1 was the plan itself, `83827cce`). They are
the self-hosted compiler's alone: optimizations, not fixes, so the bootstrap does not follow ([testing.md](testing.md)
§2.8). They were made and first measured under Boehm, then replayed onto the collector of §16 to §19; every time below
was taken after the replay, under the collector.

The times are in `benchmarks/mlton/baselines/2026-11-06/`: the four at each commit through C and arm64
(`quest-c-whole-four-COMMIT.jsonl`, `quest-arm64-whole-four-COMMIT.jsonl`), the suite through arm64
(`quest-arm64-whole-COMMIT.jsonl`), §20.4's two left out (`-without-steps-2-3`, `-without-static-closures`), §20.5's
bound lifted (`quest-arm64-whole-growth-100000-eb7a20e2.jsonl`), and MLton's tensor (`mlton-tensor.jsonl`).

### 20.1. The steps

Decided on 2026-11-04: specialization per call site, bounded by the inliner's size, not whole-program
defunctionalization; peek left as it is (no extensible type, options of `Int` boxed in a field); no interim free-list
pop in Boehm. Each step was measured on the four before the next was begun.

2. **Type applications** (`1505c50c`, [ir.md](ir.md) §8.6): a `type_app` whose instance is not a function
   (`maybe.none(:A)`, `lists.nil(:A)`) is inlined as a call of the function without arguments would be.
   `language/inlined_type_applications`.
3. **Members that name their module's variables** (`1505c50c`, ir.md §8.6): a whole program inlines a member's
   function from outside its module when each variable of its module that it names is an immutable exported member
   that is not a function; the copy reads it as the member (`let error.2 = member util/maybe.error`).
   `language/inlined_module_members`.
4. **Scalar replacement across block parameters** (`17613817`, `ssa/scalars`, [ssa.md](ssa.md) §4.3): run after
   promotion rather than in escape analysis, since wc-scanStream's loop carries its stream in a stack slot until
   promotion makes it a block parameter. It splits groups (an option holding a tuple nests the tuple's layout), takes
   a no-payload option's constant in the unit's static data as an object, drops the dead parameters promotion leaves
   (which kept the stream whole), and replaces single objects escape analysis left. Replayed onto the collector, it
   recognizes `quest_alloc` with its layout, and treats a write barrier as escape analysis does, as no use of the
   object, dropping it with the object (`ssa_scalars`' case with barriers; `ssa/barriers` finds none owed after it).
   It runs before `ssa/passes/constants`.
5. **Specialization on a known function argument** (`1906c59c`, ir.md §8.6): `language/specialized_recursion`. Found
   on the way:
   - the unit's growth bound was spent before the simplifier reached `preflowPush`'s calls, so a specialization is
     bounded by the threshold alone;
   - `let var g = fun ...` was bound as a function and read as a variable, in both compilers' lowering (`d04c2f1d`,
     `language/mutable_function_variables`);
   - a static parameter given a constant was left unbound, so mlyacc and vliw did not build (`26e8a9b1`), found by the
     suite, which tools/check does not build;
   - a local function whose closure captures only itself (map's, specialized in boyer's `rewrite`) allocated it each
     time its enclosing function ran; such a group's closures are now static (`13826a80`, ir.md §8.2), read-only data
     that need no entry in the root tables.
6. **Known calls of captured functions** (`fbff0279`, `walk.knownClosures`, ir.md §8.2): the review's §3.4 was
   corrected, since zebra's calls of `same`, `left`, and `adjacent` were known in the simplified IR and indirect only
   because closure conversion made them captures. `language/captured_known_calls`. Found on the way: steps 2 and 3
   made zebra slower, their copies of `maybe.none` and `maybe.unwrap`, counted at their whole size, spending the
   growth bound before `isConsistent`; the bound now counts a copy's size less the call's (2). §11.3's settings were
   measured with the whole size, so the suite below measures this too.
7. **Clears at a branch** (`250c480e`, [arm64.md](arm64.md) §3.8, `regalloc_scan` case 14): for a target that asks for
   clears, a value dying at a branch, on the path that falls through, is cleared only if a call may follow on that path,
   and a cold block's call is not one. Under Boehm, whose frames were scanned whole, a failed bounds check's path
   cleared every pointer live into the passing one, and `preflowPush` had 1,541 clears rather than 33. Under the
   collector, a frame's map says which slots are live, arm64 asks for no clears, and **this step changes no arm64
   code**: it measures as noise below. (The clears were removed on 2026-11-14, `cdee9e7e`, since no target asks for
   them.)
8. **Unreachable members of a whole program** (`97dd6562`, `whole.dropUnreachable`, ir.md §8.6), added on 2026-11-05
   when the suite found imp-for through arm64 1.87 times slower after steps 2 to 7 (under Boehm): steps 2 and 3 made
   more of the library inlinable, and copies into members imp-for never calls spent nearly all the growth bound
   before main's calls of `forLoop`. A whole program now keeps only the members it can reach, and the growth bound
   was raised from half the unit's size to three quarters (or 1000, if more). A module whose record nothing reads
   has none, and so no entry in the root tables (`unit.mod.quest`, the C printer's `qr_roots`).

Then arm64's functions were aligned to 16 bytes rather than 4 (`eb7a20e2`, `asm.functionStart`, and the JIT's
encoder, which pads between functions to match): under Boehm, step 8 made fib and tak 12 and 15 percent slower by
moving their unchanged code to worse addresses, and 16-byte alignment gave them their old times back.

The four after each step, through C and arm64, whole programs, at `--scale 0.25`, one run each (2026-11-06, each
phase begun after a minute with the load average below 5; it was 1.9 to 3.2):

| Commit | peek C | arm64 | wc-scanStream C | arm64 | ratio-regions C | arm64 | zebra C | arm64 |
|---|--:|--:|--:|--:|--:|--:|--:|--:|
| `b9ca7cb2` (before) | 69.11 | 80.73 | 49.40 | 82.39 | 4.10 | 5.21 | 12.79 | 13.59 |
| `1505c50c` (2, 3) | 71.34 | 92.74 | 50.62 | 82.59 | 5.11 | 5.90 | 14.17 | 14.33 |
| `17613817` (4) | 71.25 | 91.68 | 49.78 | 27.95 | 5.02 | 5.88 | 13.97 | 14.15 |
| `1906c59c` (5) | 71.19 | 91.35 | 49.36 | 27.55 | 2.46 | 2.74 | 13.95 | 29.51 |
| `fbff0279` (6) | 66.12 | 78.12 | 49.29 | 27.59 | 2.01 | 2.35 | 12.55 | 13.46 |
| `250c480e` (7) | 65.38 | 77.81 | 49.47 | 27.57 | 2.01 | 2.36 | 12.55 | 13.43 |
| `13826a80` (5, static closures) | 65.59 | 77.95 | 49.31 | 27.49 | 2.04 | 2.34 | 12.64 | 13.38 |
| `97dd6562` (8) | 64.67 | 76.85 | 49.46 | 27.52 | 2.11 | 2.34 | 10.27 | 11.06 |
| `eb7a20e2` (alignment) | 65.58 | 77.15 | 49.73 | 27.77 | 2.15 | 2.36 | 10.42 | 11.22 |

As they now measure:

- **Steps 2 and 3 cost on their own:** every one of the four is slower after them, peek through arm64 by 15 percent,
  ratio-regions by a quarter through C, zebra by a tenth. They pay only with the steps after them (§20.4).
- **Step 4** takes wc-scanStream through arm64 to 0.34 of its time. Through C it does not move: `ssa/scalars` is a
  pass of the SSA, which the C backend does not use.
- **Step 5** halves ratio-regions, but doubles zebra through arm64 (14.15 s to 29.51), which step 6 more than undoes,
  with peek's cost from steps 2 and 3. Steps 5 and 6 go together.
- **Step 7** changes nothing, as above; nor do the static closures on the four (but see §20.4).
- **Step 8** takes zebra to about 0.8 of its time through both backends.
- **The alignment** changes none of the four by more than noise.

### 20.2. The four, before and after

At `b9ca7cb2` and `eb7a20e2`, from the table above:

| Program | C before | C after | arm64 before | arm64 after |
|---|--:|--:|--:|--:|
| peek | 69.11 s | 65.58 (0.95) | 80.73 s | 77.15 (0.96) |
| wc-scanStream | 49.40 s | 49.73 (1.01) | 82.39 s | 27.77 (0.34) |
| ratio-regions | 4.10 s | 2.15 (0.52) | 5.21 s | 2.36 (0.45) |
| zebra | 12.79 s | 10.42 (0.81) | 13.59 s | 11.22 (0.83) |

Their allocations through arm64 (`allocations.py --clean`):

| Program | Before | After |
|---|--:|--:|
| peek | 9,600,002,430 | 9,600,001,837 |
| wc-scanStream | 16,394,076,198 | 8,060,947 |
| ratio-regions | 781,856,080 | 75,821,979 |
| zebra | 1,121,286,121 | 875,030,710 |

These are the counts the steps gave under Boehm: the replay changed what the steps remove not at all. wc-scanStream's
bytes go from 467 GB to 8.4 GB, ratio-regions' from 20.7 GB to 1.9 GB. zebra's `isConsistent` makes 426 million
allocations rather than 672 million: the `maybe.some` boxes of the calls step 6 made direct and the inliner then took.
peek's are its options of `Int`, left as they are.

Under the collector the gains are smaller than under Boehm (wc-scanStream through arm64 0.34 rather than 0.17,
ratio-regions 0.45 rather than 0.27), since each allocation the steps remove costs less under the collector than it
did under Boehm (§16).

### 20.3. The suite

The 46 programs through arm64, whole, at `b9ca7cb2`, `97dd6562` (step 8), and `eb7a20e2`, each begun after a minute
with the load average below 5 (it was 2.0 to 2.9). The geometric mean of the time ratios, after to before, is
**0.913** in wall time and **0.910** in processor time; 845 s of wall time in all becomes 751 s. Step 8 to the
alignment is 0.998 in both. Those that moved by 5 percent or more, all faster:

| Program | Before | After step 8 | After | Ratio |
|---|--:|--:|--:|--:|
| wc-scanStream | 80.63 s | 27.44 s | 27.43 s | 0.34 |
| ratio-regions | 5.15 s | 2.33 s | 2.32 s | 0.45 |
| model-elimination | 19.68 s | 13.32 s | 13.22 s | 0.67 |
| knuth-bendix | 35.20 s | 24.60 s | 24.52 s | 0.70 |
| simple | 9.26 s | 7.49 s | 7.16 s | 0.77 |
| zebra | 14.07 s | 11.01 s | 11.02 s | 0.78 |
| psdes-random | 16.37 s | 13.00 s | 13.03 s | 0.80 |
| mlyacc | 7.13 s | 6.26 s | 6.28 s | 0.88 |
| boyer | 21.54 s | 19.24 s | 19.19 s | 0.89 |
| zern | 5.33 s | 4.80 s | 4.77 s | 0.89 |
| ray | 11.52 s | 10.48 s | 10.45 s | 0.91 |
| mpuz | 8.56 s | 8.11 s | 8.09 s | 0.94 |
| peek | 80.13 s | 76.44 s | 75.99 s | 0.95 |

None is slower by more than 4 percent (mandelbrot, 1.04). imp-for takes 5.32 s (5.34 before). fib and tak take 4.85
and 6.00 s, against 4.86 and 6.11 before and 4.86 and 6.07 after step 8: on this tree step 8 did not move them to
worse addresses, and the alignment neither helps nor hurts them. It is kept so that a function's loops stay where
they are as the code before it changes.

tensor through arm64 takes 16.54 s (16.28 s of processor time) after, 16.68 s before. MLton's, taken again with
`run.py time --mlton-only --scale 0.25 tensor` on the program as §1.4 changed it, takes 7.48 s (7.15 s of processor
time; load 1.4), so tensor's ratio through arm64 is **2.21** in wall time and 2.28 in processor time.

MLton's other times were not taken again. Against §2's (2026-10-28, the least of three runs), with tensor's from
above, the suite through arm64, whole, takes **2.22** times as long as MLton's at the tip (geometric mean of wall time
over the 46; 2.46 without fib, tailfib, and tak), against 2.43 before. Coarse, since one side is a single run and the
other a week older: by program, from fib's 0.34, tak's 0.47, and even-odd's 0.57 to zebra's 4.4, wc-scanStream's 5.2,
pidigits' 15.5, smith-normal-form's 24.6, and peek's 34.1. Unit by unit, from §19's times (before these steps, and
without tensor, which §19 timed as the old program), C's take 2.38 times as long and arm64's 2.62.

### 20.4. Steps measured by leaving them out

Two of the steps measured as costs or not at all in §20.1, so the tip was measured without each, the four and the
suite through arm64 as above (load 1.3 to 2.7):

- **Steps 2 and 3 off,** switched off where they apply (`memberReads` always none, and no `type_app` taken as a
  call), since step 5's `inline.specialize` takes step 3's reads, and the commit does not revert alone. The suite is
  **1.027** of the tip's wall time (1.025 processor): zebra 1.17, boyer 1.14, simple 1.13, lexgen 1.11,
  matrix-multiply and ratio-regions 1.10, peek 1.06, imp-for 1.06, model-elimination and nucleic 1.05; none faster
  than hamlet's 0.98. Of the four: peek 73.14 s through C and 80.97 through arm64, ratio-regions 2.38 and 2.56, zebra
  11.88 and 12.99, wc-scanStream unchanged. So what steps 2 and 3 cost alone, the later steps more than recover with
  them.
- **The static closures reverted** (`13826a80`, which reverts cleanly): the four are unchanged, but the suite is
  **1.026** of the tip's (1.026 processor): knuth-bendix 1.19, boyer 1.10, mlyacc and vliw 1.06, fft 1.05, simple
  1.04.

All the steps are kept.

### 20.5. The growth bound

How often the unit's growth bound refuses a call the threshold allows, at the tip, counted by a trace not kept (one
line for each refusal, so a call refused in each of the six rounds counts six times): 22 of the 46 programs reach it.
hamlet 5,414, nucleic 4,160, model-elimination 3,065, logic 1,657, mlyacc 1,502, simple 1,317, boyer 1,316, vliw
1,060, DLXSimulator 796, lexgen 209, life 200, knuth-bendix 192, smith-normal-form 164, raytrace 162, count-graphs
111, tsp 109, ratio-regions 94, tensor 64, tyan 51, ray 48, zebra 31, barnes-hut 11.

With the bound lifted (`QUEST_INLINE=growth=100000`), the 17 of these that take less than a minute (all but
smith-normal-form, tensor, tyan, ray, and barnes-hut, which reach it least or take longest) take **1.000** of their
time (geometric mean): simple 0.84, life 0.95, hamlet, nucleic, and logic 0.97, but zebra 1.11, mlyacc and
knuth-bendix 1.06, and model-elimination 1.04. Builds take longer: hamlet 39.4 s, boyer 40.6 s (20.1 and 33.0 with
the bound). So the bound is reached often, but lifting it gains nothing overall; a bound for each function, in
proportion to its size, would want simple's gain without zebra's loss, and is not done.

### 20.6. Compile times

The compiler's driver, built through C from an empty build directory, twice each: 65.60 and 65.66 s before, 67.76
and 67.73 s after (3.2 percent longer), from §20.1's steps 2, 3, and 5 inlining more. A whole program's own build takes
less time than before (through arm64, wc-scanStream 0.7 s to 0.3 s, ratio-regions 1.1 to 0.7), its unreachable
members no longer compiled.

## 21. The C and arm64 backends, for programs and for the compiler (2026-11-06)

Whether arm64 should become the default backend (decided as C in [arm64.md](arm64.md) §1, from §5): the compiler as
each backend builds it, and the suite through C at the tip, beside §20.3's suite through arm64. Each phase began after
three minutes with the load average below 5, at `9d3b08d6` (§20's code; no compiler change since `eb7a20e2`).

The data are in `benchmarks/mlton/baselines/2026-11-06/`: the script (`compiler-timings.sh`), `/usr/bin/time -l` of the
stage 2 builds (`compiler-stage2-c-9d3b08d6.txt`, `compiler-stage2-arm64-9d3b08d6.txt`) and of the driver builds
(`compiler-driver-c-built-9d3b08d6.txt`, `compiler-driver-arm64-built-9d3b08d6.txt`), and the suite through C
(`quest-c-whole-9d3b08d6.jsonl`); the suite through arm64 is §20.3's `quest-arm64-whole-eb7a20e2.jsonl`.

### 21.1. Building the compiler

Stage 1 (the release's) compiling the driver with `-j 8 --backend c` or `--backend arm64` into an empty build
directory, twice each, alternating:

| Backend | Wall | User | Maximum resident |
|---|--:|--:|--:|
| C | 26.62, 27.73 s | 116.3, 121.0 s | 1.39, 1.52 GB |
| arm64 | 22.47, 24.10 s | 96.7, 98.2 s | 1.27, 1.25 GB |

arm64 takes 0.86 of C's time, having no clang to run.

### 21.2. The compiler each backend builds

Each stage 2 compiling the driver (output through C) from an empty build directory, three rounds alternating
between the compilers and between `-j 8` and `-j 1`. The third round was slower for both, the machine likely busier,
but the ratio held:

| | C-built | arm64-built | arm64 / C (means) |
|---|--:|--:|--:|
| `-j 8` wall | 23.76, 23.72, 27.74 s | 26.39, 26.64, 30.55 s | 1.11 |
| `-j 1` wall | 73.80, 72.52, 75.60 s | 77.56, 77.44, 79.63 s | 1.06 |
| `-j 1` user | 67.21, 66.56, 68.78 s | 71.39, 71.42, 73.30 s | 1.06 |
| `-j 1` maximum resident | 3.11 GB | 3.13 GB | 1.01 |

On 2026-10-30 (§5.1) the arm64-built compiler took 1.58 to 2.24 times as long; now 1.06 to 1.11. The times include
clang compiling the driver's C, the same for both, so the compilers' own ratio is somewhat higher; it was not
separated. Where the rest goes was not profiled here; §21.5 profiles it.

### 21.3. Programs

The suite, whole program, `--scale 0.25`, arm64 against C, geometric means over the 46 programs: **1.045** wall,
1.169 processor. Without fib, tak, tailfib, and even-odd, which clang turns into loops (3.0 to 9.3 times as long
through arm64; tailfib's processor time 492 times, clang leaving almost nothing): **0.884** wall, 0.891 processor,
arm64 faster on 30 of the 42.

| Program | arm64 / C | Program | arm64 / C | Program | arm64 / C |
|---|--:|---|--:|---|--:|
| imp-for | 0.47 | matrix-multiply | 0.86 | tsp | 1.01 |
| wc-scanStream | 0.49 | lexgen | 0.87 | mandelbrot | 1.02 |
| tensor | 0.50 | tyan | 0.88 | fft | 1.07 |
| checksum | 0.59 | hamlet | 0.89 | ratio-regions | 1.09 |
| tailmerge | 0.59 | boyer | 0.92 | zern | 1.09 |
| string-concat | 0.63 | barnes-hut | 0.97 | md5 | 1.12 |
| psdes-random | 0.64 | output1 | 0.97 | peek | 1.15 |
| logic | 0.71 | life | 0.97 | pidigits | 1.31 |
| knuth-bendix | 0.72 | raytrace | 0.97 | smith-normal-form | 1.47 |
| flat-array | 0.73 | vliw | 0.98 | vector64-concat | 1.52 |
| zebra | 0.75 | nucleic | 0.98 | vector32-concat | 1.54 |
| ray | 0.79 | vector-rev | 0.98 | even-odd | 3.03 |
| mpuz | 0.80 | wc-input1 | 0.99 | fib | 6.54 |
| mlyacc | 0.80 | simple | 0.99 | tak | 7.41 |
| DLXSimulator | 0.82 | count-graphs | 1.00 | tailfib | 9.33 |
| model-elimination | 0.86 |  |  |  |  |

The arm64 run is §20.3's, earlier the same day; the C run is this section's.

### 21.4. The switch (2026-11-12)

The user leaned to arm64 as the default for building the compiler as well as for programs (2026-11-06), and on
2026-11-11 asked for the switch once releases and the stage caches worked through arm64, if the arm64-built compiler
stayed within 25 percent of the C-built one. It did, and arm64 is now the default ([arm64.md](arm64.md) §1):

1. **Releases through arm64** (`a2a69f5a`). `tools/release --backend` (arm64 by default) passes `--stage-backend` to
   the self-hosting check and records the backend in `release.json`. A release of `a2a69f5a` cut into scratch
   releases (`QUEST_RELEASE_DIR`) passed the fixed point through arm64 and the self-hosted suite with its arm64-built
   stage 2 (3773 tests), the `jit` and `jit-files` modes (286) and the terminal tests with that stage 2, and was
   shown, verified, rolled back twice, and installed. Its check's stage 3, the arm64-built compiler compiling the
   driver through arm64, took 21.5 s, stage 2, the C-built one, 18.3 s: 1.17.
2. **The stage caches** (`a2a69f5a`). The default backend's stages are in `.build/quest-stages`, another's in
   `.build/quest-stages-BACKEND`, and the backend is part of the stages' identity (their `seed` file), so that stages
   the old default built are rebuilt, not reused; checked by flipping the default both ways.
3. **The default** (`ac1e7715`): the driver's `--backend` (and `codegen_c` and `compile --emit-c` mean C unless one
   is given), `./quest`'s stage 2, and `tools/check`, whose self-hosting check now runs through arm64, as releases
   are built, beside the fixed point through C with the bootstrap's comparison. The test runner, `backends.py`, and
   `unit_artifacts.py` name `--backend c` where they meant C; `tools/check --all` passed.
4. **Documents** (`ac1e7715`): arm64.md §1, the README, roadmap, build-process, release-compiler, and testing.
5. **The profile:** §21.5.

### 21.5. Where the arm64-built compiler's time goes

Each compiler (`.build/quest-stages-c/stage2/quest` and `.build/quest-stages/stage2/quest`, at `ac1e7715`)
compiled the driver through arm64, so that no clang runs, at `-j 1` from an empty build directory, after three idle
minutes: three timed rounds alternating, then two sampled by `tools/perf/pcprof.c` (every millisecond, with each
process writing its own file). The arm64-built compiler takes **1.13** of the C-built one's user time (66.6, 68.8,
66.7 s against 58.8, 58.7, 59.0; wall 71.8, 78.0, 71.3 against 64.0, 63.3, 64.4; maximum resident 4.22 GB against
4.51), 1.18 of its samples (69,109 against 58,501). The difference is the compiled Quest code's: 37,625 samples
against 26,658, while the C runtime and the collector take about the same (26,410 against 26,694). The arm64 binary
has 1.23 times the C one's instructions (1.68 million against 1.36 million). The script, its copy of the sampler
(writing a file for each process), the timings, and the samples by symbol are in
`benchmarks/mlton/baselines/2026-11-12/` (`compiler-profile*`). Of the 10,600 more samples:

- **No jump tables** (arm64.md §3.11): a switch is a comparison and a branch for each case, in order.
  `nodes.opcodeIndex`, a 52-way case mapping an opcode to its position, takes 1,555 samples against C's 196, where clang
  made it a bounds check and a load from a table of 52 words; `isKind` 494 against 141. About 1,700 samples, 16
  percent of the difference, and more in every large case.
- **Write barriers called out of line:** `quest_barrier_slot` 1,864 samples and `quest_barrier` 192, which the C
  backend's code inlines from the runtime's header (so part of their cost is in C's callers too). Up to 2,000, 19
  percent.
- **Trampolines for calls across units:** another unit's function is called through its export, which moves the
  arguments and branches to an adapter (`qa_adapt_N`), which sets `x0` and branches to the function, each pushing a
  frame around its branch. vector.get is reached in three calls, where C's export is the function itself. The
  2,508 functions that only branch on take 1,134 samples (1.6 percent of all), against 57 in C's 1,940, and their
  callees' frames more. About 1,100, 11 percent.
- **Code quality in general**, the rest, about half: the hot functions are 1.2 to 1.4 times as long as C's and take
  about that much more time (hashmap `findIndex` 157 instructions, 2,284 samples, against 117 and 1,738; `insert`
  677, 1,614 against 542, 1,044; sha256 `hexDigest` 1,215, 987 against 552, 642). In `findIndex`'s probe loop:
  each of -1 and -2 made with a `mov` and three `movk` in every iteration where `movn` makes either in one (1,117
  such sequences in the binary, none in C's), the record's proxy test repeated before each field it loads though
  the record is the loop's, copies at the loop's join, and a spill reloaded each round.

Each of the first three is a contained change to the arm64 backend: jump tables (or a table of values, for a case
whose arms are constants) for dense switches, the barriers' fast paths inline, and exports and adapters that are
the function, or branch without a frame. §22 made them, and two changes for the general half.

## 22. Narrowing the arm64-built compiler's gap to the C-built one (2026-11-12)

Five changes to the self-hosted compiler's SSA and arm64 backend, from §21.5's profile, made as the steps of a plan
(`docs/arm64-compiler-gap.md`, `40e9626e`, retired into this section): constants in the fewest instructions,
switches as tables, the write barriers' fast paths inline, trampolines, and a proxy test once per value. They are
the self-hosted compiler's alone ([testing.md](testing.md) §2.8), and the JIT, which runs the same SSA pipeline and
arm64 backend, has each. Four were kept; the inline barriers were not. End to end, the arm64-built compiler went
from **1.15** times the C-built one's user time compiling the driver to **1.05**, and the suite did not move.

The data are in `benchmarks/mlton/baselines/2026-11-12/`: the suite through arm64, whole, at each step
(`quest-arm64-whole-COMMIT.jsonl`, with the base `681fe377`), each step's own compiler timings
(`compiler-step-COMMIT.txt`), the alternations of compilers below (`compiler-alternating-*.txt`), and the script
that ran them (`compiler-alternating.sh`).

### 22.1. How they were taken

Each step, after `tools/check` passed, with the stage caches removed (a codegen change after a step's last ABI bump
leaves a stale stage 2 that looks fresh) and after three minutes with the load below 5:

- **The compiler,** as §21.5 measured it: the C-built and arm64-built stage 2 at the step's commit compiling the
  driver through arm64 at `-j 1` from an empty build directory, three rounds alternating, best user time. Since the
  machine's speed drifts between sessions by more than a step's gain, a step that was kept was also timed against
  the step before it in one session, the compilers (the step's, its predecessor's, and a C-built one) alternating
  three rounds on the same source.
- **The suite** through arm64, whole program, `--scale 0.25 --clean`, one run, compared by the geometric mean of
  processor times against the step before.

### 22.2. The steps

| Step | Commit | arm64 / C, own session | Alternated with the step before | Text | Suite |
|---|---|--:|---|--:|--:|
| §21.5 | `ac1e7715` | 1.13 | | | |
| Constants | `328c6519` | 1.124 | | | 1.014 |
| Switches | `536293ee` | 1.103 | ratio 1.107 to 1.095 | | 0.986 |
| Barriers inline, not kept | `87acb5e7` | 1.117 | 63.68 to 64.48 s (+1.3%) | +1.8% | 1.000 |
| No frame when none is needed | `179801ab` | 1.068 | 63.22 to 60.39 s (−4.5%) | −0.8% | 1.009 |
| Exports that are their functions | `32019faf` | 1.056 | 61.20 to 59.97 s (−2.0%) | +0.3% | 1.000 |
| A proxy test once per value | `06191a54` | 1.032 | 59.20 to 58.71 s (−0.8%) | −1.2% | 0.995 |

Each suite is against the step before it; the barriers' and the frames' are both against the switches'.
The last three steps were measured before the modules were restructured, as `7e6c5881`, `1ae6d96f`, and
`52eb3e4b`, the names their baselines and §22.3 keep; they were replayed onto the new layout without changing what
they compile, and the table and the items below name the replayed commits.

1. **Constants** (`328c6519`, [arm64.md](arm64.md) §3.5): a constant one `mov` makes (`movz`, `movn`, or `orr` of a
   logical immediate) is that `mov`, another starts from whichever of 0 and ~0 leaves fewer halfwords for `movk`,
   and a comparison with a small negative constant is `cmn`. The driver's stage 2 had 1,117 four-instruction
   constants, −1 and −2 among them, and has none. Found on the way: the JIT's encoder wrote a logical immediate's
   rotation inverted (`fdb35a7d`), wrong for every mask whose run starts above bit 0, which no test had made until
   then; `stdlib/word_masks` runs masks at every rotation. This step was measured before a rebase onto `681fe377`
   (as `461099a5`), and its suite's swings (peek 0.82, tailmerge 1.18) the switches' reversed, so they are the
   code's placement rather than either step.
2. **Switches** (`536293ee`, [ssa.md](ssa.md) §4.1, arm64.md §3.11): a new SSA pass, `ssa/passes/tables`, makes a switch of
   at least four dense cases whose arms pass only constants to one join a range check and a load from a read-only
   table in the unit's data; arm64 compiles a switch of at least eight other dense cases as a jump table (in the
   assembler's code and the JIT's), and one of more than four sparse cases as a binary search. `opcodeIndex`, 52
   integer cases (1,555 samples against C's 196), is a range check and a load. Strings are not converted, each arm
   making its literal by a call.
3. **The write barriers' fast paths inline** (not kept, branch `claude/inline-barriers-not-kept`): built as planned,
   an SSA expansion after the barrier rule's check, it took `quest_barrier_slot` from 924 of the compiler's samples to
   27, but the compiler got slower (with the slot barrier alone inline, +0.9%), the text grew 1.8% (1,751 object and
   860 slot barriers of about ten instructions each), and the samples gained were spread over many functions, which
   looks like the cost of the larger code.
4. **No frame for a function that needs none** (`179801ab`, arm64.md §3.10): a function that saves no callee-saved
   register, has no frame, calls nothing but in tail position, and uses none of `x29`, `x30`, and `sp` keeps them as
   its caller left them, with a frameless function's unwind information. Leaves, loops that call nothing, and the
   trampolines (§21.5's 2,508 functions that only branch on) are such functions. The plan's second part, dropping an
   adapter that converts nothing, found none to drop: `ir/represent` drops such plans already, and vector.get's
   adapter unboxes the interface's abstract `T(A)`, a conversion in C and a branch in the SSA's backends.
5. **Exports that are their functions** (`32019faf`, `ssa/passes/trampolines`): an exported function of one block that
   tail-calls a function of its unit gets a copy of that function, up to four times, when it is at most 64
   instructions and calls only in tail position or to raise; vector.get's export, three branches, is now the
   function. Since a traceback names a frame by its function's exact start, each such export gets the function's
   name in the unit's table of names (the first `tools/check` failed on `jit_hosts` without it).
6. **A proxy test once per value** (`06191a54`, ssa.md §2 and §4.1): reading a field of a record that may be a
   proxy was a branch and a join, which value numbering cannot merge, so `findIndex`'s probe loop tested its record
   before each field. The builder makes a pure `unproxy` instead, value numbering merges it with one in a dominating
   block, and `findIndex` tests its record once, before the loop; escape analysis and scalar replacement take an
   allocation's `unproxy` as the allocation. Not each backend's lowering, as planned, but one SSA pass,
   `ssa/passes/unproxies`, after the others, makes it the old test again for arm64, the JIT, and `ssac`. In the suite,
   wc-scanStream 0.81 and hamlet and tyan 0.95; zebra's 1.17 was noise (11.05 s three times again, 11.26 s before).
   An `unproxy` first made inside a loop is not hoisted out of it.

### 22.3. Before and after

The arm64-built stage 2 at the base (`681fe377`, rebuilt from empty stage caches) and the C-built and arm64-built
ones at `52eb3e4b`, alternating three rounds compiling `52eb3e4b`'s driver through arm64:

| | arm64-built, before | arm64-built, after | C-built |
|---|--:|--:|--:|
| `-j 1`, user | 64.61 s | 58.67 s | 56.03 s |
| `-j 1`, wall | 69.11 s | 63.21 s | 60.56 s |
| `-j 8`, wall | 21.36 s | 19.19 s | 18.68 s |
| `-j 8`, user | 101.50 s | 91.85 s | 87.54 s |
| text | 6,741,052 bytes | 6,584,604 bytes | |

The arm64-built compiler takes **9.2 percent** less user time than before, and **1.047** of the C-built one's
(1.153 before, against the same C-built compiler at `52eb3e4b`; §21.5's 1.13 was in another session, against
`ac1e7715`'s). Its text is 2.3 percent smaller. The suite through arm64, whole, at `52eb3e4b`
takes **1.004** of the base's processor time (1.007 wall): wc-scanStream 0.81 and flat-array 0.94 faster, zebra
1.18 slower in that run and the same as before when timed again, nothing else moving by 4 percent.

What is left of the difference is §21.5's general half: code 1.2 to 1.4 times as long as clang's in the hot
functions. The barriers stay out of line; the profile's other remainders (copies at a loop's join, a spill reloaded
each round in `findIndex`) are the register allocator's.

## 23. Reusing a case binder's box (2026-11-13)

Two changes to what compiled programs allocate, made in both compilers: `stringOp.new` allocates its string's buffer
once rather than twice (`8dbafba1`), and a case's binder of a boxed payload (a record, say, in a variant) that the
case's body stores into a new record, array, or option reuses the box the payload was read from rather than
allocating another (`77204652`, `ir/slots`; `tests/source/language/case_binder_box.quest` shows it in its
`ir_represented` golden). Neither moves the suite: its programs do not make enough such strings or stores for one
allocation each to show.

The data are in `benchmarks/mlton/baselines/2026-11-13/`: the suite at `51930f1b`, the commit before the two, and at
`e646e9ab`, after them (`quest-arm64-COMMIT.jsonl`), each through arm64, the default, in separate modules,
`--scale 0.25 --clean`, one run, the first after the second on a machine idle for three minutes. Another
session's tests ran during the last eight minutes of the second run; the benchmarks they overlapped (peek on) have a
geometric mean of 0.999 against the first run, those before them 1.007.

| | Before (`51930f1b`) | After (`e646e9ab`) | After / before, geometric mean |
|---|--:|--:|--:|
| Wall time, total | 837.8 s | 839.1 s | 1.003 |
| Processor time, total | 820.8 s | 825.4 s | 1.006 |

Every benchmark is within 0.976 to 1.035 of its time before, the noise of one run (the largest moves: mlyacc 1.035,
fft 1.030, tailfib and even-odd 1.023, vliw 0.977).

## 24. The arm64 performance review and its items (2026-11-01 to 2026-11-03)

A review of why programs compiled by the arm64 backend ran slower than the same programs compiled through C by clang,
at `6f7cb100` (options as values, and the traceback cache), on the six benchmarks near the median (life, ray, hamlet,
mlyacc, zebra, nucleic), and the items it recommended, made in batches with their estimated and actual cost. The
lasting results are described where the code is: spill weights, slot sharing, chain layout, and selection in
[arm64.md](arm64.md) §3, invariant loads and value numbering in [ssa.md](ssa.md) §2.1 and §4.1, escape analysis in
ssa.md §4.2, and what was tried and not kept in arm64.md §6.1. The clears of dead slots it added (item 3a) were removed
on 2026-11-14 (`cdee9e7e`) once the collector's stack maps made dead slots harmless (§18).

### 24.1. What the review found

At `6f7cb100`, programs compiled by arm64 ran 1.2 to 1.95 times as long as the same programs compiled by the C backend.
The gap in run time is the product of two factors:

- **The SSA, compiled by clang (`ssac`), against the C backend:** 1.00 to 1.04 for four of the six, but 1.34 for
  hamlet and 1.58 for zebra. That part is in the SSA's builder, not the code generator: the C printer reads and
  builds options' payloads in place, and the SSA's builder does not (zebra allocates 4.76 GB through the SSA, 2.75 GB
  through C).
- **arm64 against clang on the same SSA:** 1.18 to 1.54. That part is the code generator.

The generated code loses its run time to six things, in order of what they cost. None is a single missing pass.
Each comes from a design choice that is reasonable for a first native backend but that LLVM made differently, and
for reasons that apply here.

1. **Spill decisions that ignore how often code runs.** Linear scan spills whatever has the furthest next use. It
   neither knows nor cares that one use is in a loop and the other is not, and a value live across a call on a cold
   path is treated as if it crossed a call on every path. In life's hottest loop, the list cursor goes through a
   stack slot on every iteration, a store-to-load round trip on the loop-carried dependence chain. clang keeps it in
   a register.
2. **Dead values left in spill slots, in a program scanned by a conservative collector.** Every spilled value has its
   own slot for the life of the frame, and keeps it after it dies. In mlyacc, `main`'s frame is 7.7 KB (clang's: 1 KB),
   and at a collection 519 to 717 of its words point into the heap (clang's: about 80). The collector keeps all of them
   alive: mlyacc's live pointer data is 2.6 MB rather than 0.75 MB, and marking takes 570 ms rather than 271 ms. That is
   about half of mlyacc's code-generation gap, and no LLVM-style measurement would have found it, because it costs
   nothing in the function where the slots are.
3. **Block layout in the builder's order.** Every check (a bounds check, a NaN check, an option's tag) puts its
   cold raising block between the check and the code that follows it. The hot path therefore jumps over the cold
   block every time: a taken unconditional branch per check. ray's `psRaytrace` has 193 `b`s to clang's 25.
4. **No redundancy elimination on the SSA.** No value numbering, no load elimination, no hoisting. nucleic's
   `tfoCombine` loads each field of its two matrices four times, and clang loads each once. The fields are
   immutable, a fact Quest knows and LLVM has to prove.
5. **Instruction selection by expansion, one SSA instruction at a time.** No `ldp`/`stp` outside prologues (clang:
   300 to 11,000 per program), no register-offset or shifted addressing (clang: 66 to 388), `adrp`, `add`, `ldr`
   for every global (406 to 1,072 per program; clang folds the `add`), a `Bool` result masked again after every
   call, a `ldr` then a `mov` where one `ldr` would do (136 to 3,588), and real constants built in four `mov`s and
   an `fmov`. In total, 1.2 to 1.75 times clang's instructions for the same SSA.
6. **Unwind information the linker cannot compact.** The prologue stores each callee-saved pair in the opposite
   order to the one Darwin's compact unwind format requires, so every function that saves a callee-saved register
   (372 of zebra's) falls back to DWARF CFI. Each frame a raise walks through then has libunwind parse an FDE:
   zebra spends 121 samples in libunwind to clang's none.


How it was measured, and the two factors:


Each benchmark was built `--whole-program` by stage 2 at `6f7cb100` with each backend: `c`; `ssac` (the SSA printed as
C, compiled by clang `-O2`); and `arm64`. Times are user time, the least of three alternating rounds. The load average
was falling from a peak of about 40 to about 6 while they ran, so differences under about 5 percent are noise.

The tools, and how to use them, are in [profiling.md](profiling.md): `tools/perf/variants.py` builds the three
variants, `timeit.py` times them, `profile.py` samples the program counter (macOS's `sample` attributes time only to
functions, and Instruments needs Xcode) and attributes the samples to symbols and instructions, `asmstats.py`
compares the instruction mix, and `gcstats.py` summarizes the collector's statistics. A process migrates between
performance and efficiency cores, so the profiles are used to see *where* time goes within a function, never to
compare totals between runs. Frames and stack contents at a collection are from lldb, with a breakpoint on
`GC_stopped_mark` (profiling.md §6).


Seconds, and each one's time over C's:

| Benchmark | C | ssac | arm64 | ssac / C | arm64 / ssac | arm64 / C |
|---|--:|--:|--:|--:|--:|--:|
| life | 1.58 | 1.60 | 2.47 | 1.01 | **1.54** | 1.57 |
| ray | 1.97 | 2.04 | 2.40 | 1.04 | 1.18 | 1.22 |
| hamlet | 1.28 | 1.71 | 2.05 | **1.34** | 1.20 | 1.61 |
| mlyacc | 1.61 | 1.66 | 2.36 | 1.03 | **1.42** | 1.47 |
| zebra | 1.47 | 2.32 | 2.86 | **1.58** | 1.23 | 1.95 |
| nucleic | 1.78 | 1.77 | 2.13 | 0.99 | 1.20 | 1.20 |

### 24.2. The items, estimated and actual

| | Change | Where | Lines | Checks | Expected |
|---|---|---|--:|--:|---|
| 1 | Pairs stored in compact unwind's order | `codegen.prologue`, `restore` | 10 | 1 | raise-heavy programs (zebra) |
| 2 | Cold blocks last | `select` (`layout`), or after it | 10 to 100 | 1 to 2 | ray, nucleic: most of 1.2 |
| 3a | Dead pointers' spill slots cleared | `regalloc.rewrite`, from its liveness | 100 | 2 | mlyacc: about half of 1.42 |
| 3b | Spill slots shared, pointers apart from the rest | `codegen.compile`, what `regalloc` exposes | 100 | 1 to 2 | smaller frames |
| 4a | Static block frequencies; spill weights by frequency | `codegen` (from `ssa/cfg`), `regalloc` | 100 | 1 to 2 | part of life's 1.54 |
| 4b | Splitting around cold calls | `regalloc` | 100 to 1,000 | 2 to 4 | the rest of life's; mlyacc |
| 5 | Value numbering and hoisting of pure values and immutable loads | a new `ssa` pass; `ssa/build` | 100 to 1,000 | 2 to 4 | nucleic; every program; ssac too |
| 6 | `ldp`/`stp` and post-index; register-offset addresses; `adrp` + `ldr`; no re-extension | `select`, a post-allocation pass | 100 each | 1 to 2 each | a few percent each |
| 7 | Chain layout and loop rotation | after 2, with 4a's frequencies | 100 | 1 to 2 | a few percent |
| 8 | Options' payloads in the SSA, as in the C printer | escape analysis, done ([ssa.md](ssa.md) §4.2) | — | — | zebra 1.58, hamlet 1.34 (ssac and arm64) |
| 9 | What else keeps mlyacc's heap alive | to be found, with `tools/perf/retention.py` | — | — | mlyacc: 1.31 MB live, against C's 0.73 |


**Lines** is the order of magnitude of the compiler's (and runtime's) lines added and removed, not counting tests and
goldens. **Checks** is how many runs of `tools/check` the change was expected to take to push: one when it is right the
first time, more for each fix a run finds. Each run of every suite took about 30 minutes, which was most of the time a
change took. They were estimated from comparable commits:

- arm64.md's codegen item 1 (`c5aa1ab0`, helpers expanded in the builder): 145 lines; item 2 (`ccd9e7eb`, four selection
  patterns and branch inversion): 378, about 100 a pattern. The traceback cache (`3fc7b821`): 20. Items 1 and 2
  were checked together, in two or three runs of `tools/check` (one spoiled by an edit made while it ran).
- The allocator's interval splitting (`b75ee0fa`, arm64 step 11): 947 lines; linear scan itself (`70b4d698`): 497;
  moving it onto machine functions (`ba4150c3`): 1,762. The coalescing trial, not kept: about 200.
- The C printer's payload fixes (`193a3f11`): 211.
- `ssa/cfg` already has the dominator tree and loop depths, so 4a's frequencies are little more than loop depth and
  a walk for blocks that only reach `unreachable`, plus the use of them in the spill choice. Item 5 needs the
  builder to mark loads of immutable memory, which is in `ssa/build`.


To check the estimates, each item's commit recorded its actual lines (`git show --numstat`, without `tests/`
and `.out` files) and its runs of `tools/check`, beside the estimate (4b was not made; see §24.3).

| | Lines, actual | Checks, actual | Commit |
|---|--:|--:|---|
| 1 | 19 | 1, with 2 and 3a | `a9f50a2c` |
| 2 | 59 | 1, with 1 and 3a | `c117f3f8` |
| 3a | 143 | 1, with 1 and 2 | `b6c56e08` |
| 3b | 147 | 1, with 4a and the fixes | `cdf4cf76` |
| 4a | 352 | 1, with 3b and the fixes | `df46c85c` |
| 4b | | | |
| 5 | 77, 342, 8, and 149 (invariant marks, value numbering, constants within a block, ordinary loads); hoisting 317, not kept | 1, with the batch | `1f438be9`, `e913387c`, `76344a73`, `21f39190` |
| 6 | 25, 73, 148, and 155 (`adrp` + `ldr`, no re-extension, register offsets, `ldp`/`stp`); post-index not made | 1, with 7 and the SSA's two | `94ff0a37`, `94b14de7`, `7dfe2ff1`, `8d37e163` |
| 7 | 80 (chains); rotation tried and not kept | 1, with 6 and the SSA's two | `4626369d` |

### 24.3. The batches

The first batch (items 1, 2, and 3a, 2026-11-01) passed `tools/check` in one run of every suite (40 minutes, since it
changes tests' goldens, which the self-hosted compiler's suites alone do not cover). Its estimates held: each item
within its order of magnitude, and one run against the one to five estimated. Two of its results differed from what
the review predicted. Item 1's gain on zebra (0.89 of its time, measured before `418db1c2`) is mostly gone, since that
commit walks a raise's frames by the frame-pointer chain rather than libunwind; it still removes DWARF unwind
information from every binary. Item 3a cleared `main`'s frame (90 to 126 heap pointers at a collection, against 519
to 717 before and clang's 78 to 81), but mlyacc's median live data fell only from 2.6 MB to 2.0 MB, against clang's
0.77: what else keeps the rest alive (slots not yet written, callee-saved registers, or something not yet seen) is
open. Timings were taken on a machine loaded by other suites; the baseline below takes them again.

The second batch (items 3b and 4a, 2026-11-01) came with three fixes that measuring it found, each a commit of its
own: a value dying as a jump's argument was never cleared, since the test of whether a call may follow looked only
at the instructions after the jump, of which there are none (`5b2acd1f`, 25 lines); a loop header's parameter that
nothing reads, in memory because the header had more parameters than registers, was stored by the back edge every
time round and never cleared, since it dies at no read (`2c972461`, 11 lines); and raising blocks cleared slots
just before raising (`5f74f6c4`, 10 lines). They were found with `tools/perf/retention.py` and the backend's
`QUEST_LIVE_SLOTS=1` annotations (`1ab6c5c7`, 86 lines of compiler and 272 of tools; docs/profiling.md section 6),
after the collector's own statistics proved misleading: it collects at different points in each build and run.
Clearing dead values' callee-saved registers was tried and not kept: it changed mlyacc's live data by under 1%. 4a's
estimate was low (352 lines against 100), a third of it moving definitions above their first use. Results against the
C backend, five rounds, at a load of 2 to 22: life 1.33 (1.55 with 3b alone), mlyacc 1.29 (1.34), nucleic 1.13
(1.14), ray 1.14, zebra 1.87, hamlet 1.00 of 3b's. mlyacc's median live data at forced collections is 1.31 MB, against
1.48 MB with 3b alone and 0.73 MB under C; `main`'s frame holds no dead pointers at the points checked, and what keeps
the rest alive (perhaps callee-saved registers saved by deeper frames) is open. In life's `qf_nthgen`, 4a takes
the stack loads from 74 to 34 and the stores from 116 to 59 (clang: 7 and 7). These timings predate escape
analysis (`88b91256` to `0093eb23`, item 8), which takes zebra to 0.41 of its allocations through the SSA, so zebra's
and hamlet's, at least, are to be taken again (the baseline below, §11, and §13 do).


The rest came in batches 3 to 7, each pushed after one run of `tools/check`, with each of its items measured alone
before that run. Batch 6, splitting around cold calls (4b) or proxy stubs that preserve the caller-saved registers,
was deferred by the classification below, and not taken.

**The classification** (2026-11-01, at `e72fc0cb`) built life and mlyacc with the allocator told that some calls
clobber no register, which is wrong code, only counted: calls in cold blocks (what 4b could gain at most), proxy
helpers' calls (what the stubs could), and every call. Stack loads and stores are weighted by their blocks'
frequencies, and set against `tools/perf/profile.py`'s samples:

- **4b, splitting around cold calls, gains nothing.** With cold blocks' calls clobbering nothing, both programs'
  code is the same, byte for byte: a cold block raises, so nothing is live after its calls. Proxies' slow paths
  return, and so are not cold by 4a's definition; what 4b would do for them is what the stubs would.
- **mlyacc's gap is not spills.** Its hottest compiled functions (`qf_union`, `qf_length_3`, `qf_graphShift`) have
  none, and the collector has 51% of its samples. `main` has most of its spills by the static frequencies, and none
  of its samples. Its levers are item 9 and instruction selection.
- **life's `qf_nthgen` has three times the spills it had before escape analysis,** which turns its tuples into
  separate values: 74 reloads, 76 stores, and 49 clears, against 28, 33, and 21 with the pass skipped (the 34 above
  was before the rebase onto it). Proxy calls that preserved every register would leave 40 reloads; calls that
  clobbered nothing, 16. The pass takes life's allocations from 220 million to 123 million, and mlyacc's from 212
  million to 127 million (at `--scale 0.05`).
- **Those spills cost little time.** The new reloads are at loop depth 2 (64 against 16); the innermost loop's are 6
  either way, since 4a took cause 1's spills out of it. Of `qf_nthgen`'s 785 samples, 4 are on reloads. 176 are on two
  clears in the inner loop, but each follows a branch on a chain of loads, which is most likely the loads' latency
  counted at the next instruction; batch 3 times them to tell.

**The baseline** (batch 3's timings, 2026-11-01, at `2b619714`): `tools/perf/timeit.py`, five rounds at a
thirty-second of the suite's counts, at a load of 6 falling to 2. Escape analysis is in both of the SSA's backends and
not in C's, so `ssac` is now faster than C on four of the six, and the code generator's own factor is arm64 against
`ssac`:

| | arm64 / C | arm64 / `ssac` | `ssac` / C | arm64 / C, second batch |
|---|--:|--:|--:|--:|
| life | 1.15 | 1.45 | 0.80 | 1.33 |
| ray | 0.72 | 1.05 | 0.69 | 1.14 |
| hamlet | 1.28 | 1.29 | 0.99 | — |
| mlyacc | 1.00 | 1.27 | 0.78 | 1.29 |
| zebra | 1.38 | 1.24 | 1.11 | 1.87 |
| nucleic | 1.00 | 1.14 | 0.88 | 1.13 |

- **Item 8 has done its part:** zebra's and hamlet's `ssac` / C, 1.58 and 1.34 in §24.1, are 1.11 and 0.99, so what
  remains of their arm64 / C is the code generator's.
- **Escape analysis is worth its spills on arm64:** life without it (`QUEST_SKIP_PASSES=escape`) takes 1.33 of C's
  time, against 1.16 with it, the same five rounds.
- **The inner loop's clears cost about 2%:** life with `qf_nthgen`'s clears left out takes 1.14 of C's time, within
  the noise at this load. The samples on them were the loads' latency. Batch 6 stays deferred.

Taken again on 2026-11-02 at `9a08223f`, five rounds on an idle machine (load 1.2 to 1.7; §11), the
six's ratios are the same to within 0.01: arm64 / C life 1.15, ray 0.72, hamlet 1.27, mlyacc 0.99, zebra 1.38,
nucleic 0.99, and arm64 / `ssac` 1.44, 1.05, 1.30, 1.27, 1.24, 1.13. The load the baseline was taken at did not
skew it. Across the whole suite, though, the six are no longer where arm64's distance from C is: they take 1.04 of
C's time, and the suite 1.46, most of the difference in md5, checksum, and psdes-random (which `ssac` is as slow on,
so the cause is before the code generator) and in zern, string-concat, mpuz, and the vector concatenations (which
it is not). Batches 4 and 5 are to be measured on those as well as the six.

**Batches 4 and 5** (2026-11-02, pushed at `f5bf8f64` after one `tools/check` run, rebased onto 35f49904) were
timed on the twelve, five rounds at a thirty-second of the suite's counts, at a load of 1.2 to 2.2, each change
against the commit before it. Two changes outside the review's items, which the six added programs pointed to, came
with them, each in `ssa/`, so `ssac` gains too:

- `7e837cfd` (189 lines): a call of an external through its thunk (`qx_`) calls the external itself, as clang makes
  it by inlining the thunk, and an importer calls a library external's C function, as the C printer does; and the
  word module's operations, `static inline` in the runtime's header, are their instructions (ssa.md §4). md5,
  checksum, and psdes-random spent their loops calling them, through thunks: the cause before the code generator
  that §11 found, and string-concat's and mpuz's `getChar` and `ascii.val` went through thunks too.
- `4e69c67e` (40 lines): a call followed by a jump to a block that only returns is a tail call though the jump
  passes the block parameters it does not return. zern's two loops, closures that call each other, nested a call per
  element, 16,384 deep, and the collector scanned the stack.

Time against the C backend's, before batch 4 (`568c3a56`), after batch 5 (`8d37e163`), and after both SSA changes
(`4e69c67e`), and `ssac`'s before and after them:

| | before 4 | after 5 | now | `ssac` before | `ssac` now |
|---|--:|--:|--:|--:|--:|
| life | 1.14 | 0.90 | 0.91 | 0.79 | 0.80 |
| ray | 0.72 | 0.70 | 0.69 | 0.69 | 0.69 |
| hamlet | 1.28 | 1.16 | 0.87 | 0.97 | 0.87 |
| mlyacc | 0.99 | 0.93 | 0.92 | 0.78 | 0.78 |
| zebra | 1.38 | 0.94 | 0.94 | 1.11 | 1.11 |
| nucleic | 0.99 | 0.94 | 0.94 | 0.88 | 0.88 |
| psdes-random | 3.90 | 3.83 | 1.36 | 2.92 | 1.02 |
| checksum | 4.47 | 4.31 | 0.60 | 2.70 | 0.60 |
| md5 | 6.18 | 6.22 | 1.16 | 3.33 | 1.12 |
| zern | 2.92 | 2.91 | 1.16 | 0.98 | 1.00 |
| string-concat | 1.76 | 1.50 | 0.64 | 1.00 | 0.64 |
| mpuz | 1.85 | 1.40 | 1.07 | 0.94 | 0.71 |
| geometric mean | 1.83 | 1.64 | 0.91 | 1.21 | 0.83 |

- **Chain layout is batch 4's and 5's gain:** life 1.14 to 0.91, zebra 1.38 to 0.94, mpuz 1.85 to 1.40, hamlet
  1.28 to 1.16, string-concat 1.76 to 1.50, alone. Unconditional branches fell 27 to 30% in every program.
- **The rest of item 6 is neutral in time,** each within 1 to 2% alone, though together they take 7 to 10% of the
  instructions: `adrp` + `ldr` (life 682 fewer, mlyacc 1,257), no re-extension (3 to 55 masks a program), register
  offsets (an element in 2 instructions rather than 5; life 78 such operands, clang 66), and pairs (life 221 outside
  the frame, clang 393). They are worth keeping as smaller code that frees registers, not as speed.
- **Not kept:** loop rotation (adds 53 to 119 static branches, saves no taken branch here, and took zebra from 0.94 to
  1.00); post-index forms (1 to 18 candidates a binary); and functions without a frame record when they call nothing
  but in tail position (more than half of life's, but no program moved: even-odd stayed at 7.8, the push and pop
  overlapping its branches).
- **What is left,** past batch 7's value numbering: even-odd (7.8, against `ssac`'s 1.0), which clang turns into a
  loop; psdes-random's 1.36 (its time is the collector's and first stores to new pairs, which `ssac` has as well);
  mpuz's 1.07 against `ssac`'s 0.71, a fifth of whose `assign` samples are 3a's clears of dead slots; and md5's
  shifts by a count not constant (12 calls a binary), which could be inline branches.

**Batch 7's baseline** (its plan's step 1, 2026-11-02, at `568b3252`, after
35f49904's library operations in the SSA, which made md5's shifts by a count not constant inline branches): the
thirteen, five rounds at a thirty-second of the suite's counts, at a load of 2.6 to 4.4. Time against the C
backend's:

| | life | ray | hamlet | mlyacc | zebra | nucleic | psdes-random | checksum | md5 | zern | string-concat | mpuz | even-odd |
|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| arm64 | 0.89 | 0.68 | 0.94 | 0.90 | 0.94 | 0.93 | 1.35 | 0.60 | 1.17 | 1.15 | 0.64 | 1.07 | 7.88 |
| `ssac` | 0.79 | 0.68 | 0.92 | 0.78 | 1.11 | 0.88 | 1.02 | 0.60 | 1.12 | 0.99 | 0.64 | 0.71 | 1.00 |

- **The ratios are the batches' "now" to within 0.03** but hamlet's (0.87 then, 0.92 and 0.94 now, both backends
  alike, so the C build's time, at this load). 35f49904 moved none of the thirteen at a thirty-second of their
  counts: 7e837cfd had already taken their loops' word operations out of their thunks.
- **`tfoCombine` makes 89 loads through arm64** (548 instructions, 14 stack accesses past the prologue's and the
  epilogue's), against 38 through both clang builds (C 347 instructions, `ssac` 302): the SSA's 70 loads and the
  allocator's reloads. Over each program's Quest functions, arm64 makes 2,210 loads (checksum, mostly the library's)
  to 27,674 (hamlet), and 101 to 163 `cset`s, the counts step 3 must not raise.
- **The compiler builds its driver** (`-j 8`, a fresh build directory, at a load of 4 to 8) in 30 s through C and 26
  s through arm64, which the new passes add to.

**Batch 7** (2026-11-03): item 5 as a plan of five steps, each committed and measured alone, the thirteen five rounds
at a thirty-second of the suite's counts against the step before. The design is in [ssa.md](ssa.md) §2.1 (invariant
loads) and §4.1 (the pass):

1. The baseline above.
2. **Invariant loads** (`1f438be9`): the builder marks the loads of what nothing writes once it is made (a closure's
   code and environment, an array's and a string's length, a proxy's original, an option's tag, offset tables). A
   field's static type is not enough, since `Tuple var a: A end <: Tuple a: A end`; `language/var_field_views`
   checks that a `var` field read through an immutable view is not taken as invariant.
3. **`ssa/passes/valueNumbers`** (`e913387c`, `76344a73`): dominator-tree value numbering of pure values and invariant
   loads, copies, and trivial block parameters, then the instructions left without uses removed. Comparisons, `and`s,
   `mul`s, and `ptrAdd`s are numbered only within their block, since arm64 fuses them into their use there (the `cset`
   counts did not move). Constants numbered across the function were live longer and spilled (stack accesses: hamlet
   8,129 to 10,022, mlyacc 4,522 to 5,713, at no gain), so they are numbered within a block, and keyed by value in their
   uses. It exposed a latent bug: a tail call left unreachable blocks returning a value it no longer defined, so
   `tailCalls` now drops them (`cfg.dropUnreached`).
4. **Ordinary loads** (`21f39190`), within a memory generation that a store, a call that may write (not
   `quest_alloc`), and a try's handler start anew; and a store's value, read back. `tfoCombine` makes 38 loads, as
   clang does, where it made 89. psdes-random first took 1.89 of C's time rather than 1.37: removing a redundant load
   of a pair's second word left the first loaded by a lone `ldr` after the `stp` that stored it, where the pairs pass
   had made an `ldp` (1,251 and 694 samples on the two such `ldr`s, against about 180 on the `ldp`; instructions
   retired the same, cycles 34% more). A word whose neighbor its block loads is now kept for the pair, and psdes-random
   takes 1.39.
5. **Hoisting** (317 lines, not kept): loop-invariant pure values and invariant loads moved to preheaders, made where
   needed. It found almost nothing to move once value numbering had run, since a loop's invariant loads sit behind
   null and bounds checks inside the loop (`dominatesExits` fails), and its constants are rematerialized; the
   thirteen's code was the same but in zebra and hamlet, and no time moved.

Time against the C backend's, at a load of 2.2 to 3.8, without value numbering (`QUEST_SKIP_PASSES`) and with it:

| | life | ray | hamlet | mlyacc | zebra | nucleic | psdes-random | checksum | md5 | zern | string-concat | mpuz | even-odd |
|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| arm64 before | 0.90 | 0.69 | 0.88 | 0.92 | 0.95 | 0.93 | 1.35 | 0.60 | 1.16 | 1.14 | 0.64 | 1.07 | 7.81 |
| arm64 after | 0.90 | 0.68 | 0.89 | 0.92 | 0.93 | 0.93 | 1.35 | 0.60 | 1.17 | 1.14 | 0.64 | 1.00 | 7.80 |
| `ssac` before | 0.80 | 0.69 | 0.89 | 0.78 | 1.12 | 0.88 | 1.03 | 0.60 | 1.12 | 0.98 | 0.64 | 0.70 | 1.00 |
| `ssac` after | 0.79 | 0.69 | 0.87 | 0.78 | 1.09 | 0.88 | 1.03 | 0.60 | 1.12 | 0.99 | 0.64 | 0.71 | 1.00 |

- **The gain is small and narrow:** mpuz 1.07 to 1.00 and zebra 0.95 to 0.93 through arm64, zebra 1.12 to 1.09 and
  hamlet 0.89 to 0.87 through `ssac`; the rest within 0.01. Loads fall 1 to 4% a program (mlyacc 16,101 to 15,872)
  and instructions up to 1.3%. nucleic's `tfoCombine` loads as clang's does, but nucleic did not move: cause 4's
  redundancy was not where its time is.
- **What is left:** a join starts a new memory generation, so a load after an `if` without an `else` is not reused
  (the plan's question; no benchmark here showed one hot); hoisting's guard, which a load of a pointer already
  dereferenced before the loop could pass; and the even-odd, psdes-random, and md5 gaps above, which value numbering
  does not reach.

---

## 25. The compiler on WebAssembly (2026-11-14)

The self-hosted driver, compiled by the native compiler with `--backend wasm` (198 modules), compiles itself with
`--backend wasm` in node 26.13 and in wasmtime 50.0.1, and writes the same 198 modules, byte for byte, as the native
compiler does ([wasm.md](wasm.md) §8.2). Each run builds into a fresh directory with `-j 1` (the target runs no
processes, so the build is sequential), on a machine at load about 2.8, twice for the native and node runs. The
scripts are in the session's scratchpad, not the tree. The driver that wasmtime runs is built with `--variant
questlang/jit/target=none` (wasm.md §5.3), since the wasm JIT needs a JavaScript host; node's is the plain build.

| Run | Wall | User | Maximum resident |
|---|---|---|---|
| Native (arm64-built driver), `--backend wasm` | 34.2, 34.5 s | 32.3, 32.5 s | 3.50, 3.42 GB |
| node, default stack (984 KB) | 56.2, 56.3 s | 66.9, 66.9 s | 3.54, 3.94 GB |
| node, the environment cached (below) | 55.6 s | 67.0 s | 3.47 GB |
| wasmtime, `-C collector=copying` | 789.8 s | 753.4 s | 4.50 GB |
| Native, `--backend arm64` (for scale) | 79.4 s | 74.2 s | 4.70 GB |

**node takes 1.63 of the native compiler's wall time** for the same work; its user time includes V8's compiling
threads. wasmtime's copying collector is 14 times slower than node, and was not investigated: the suite's modes use
it for the run goldens, which are small.

**What the time goes to** (node's `--cpu-prof`, 0.5 ms samples, 57.3 s), by function, self time:

- **Boxing `Int`s** (wasm.md §2.2, §9.5): the base's `unboxInt` 6.5 percent and `boxInt` 3.5, about 10 in all, for the
  `Int`s that slots hold: vectors' and hash maps' elements, tuples' components, and the generic code's values.
- **The adapters** (wasm.md §3.2) the represent pass makes, `qa_adapt.*` in `collections/vector` and `util/maybe`: about 8
  percent, nearly all of them adapters this target does not need, around `vector.append`, `get`, and
  `maybe.unwrap`.
- **Calls across units:** `collections/vector`'s `append` (9.9) and `get` (6.6), and `hashmap`'s `findIndex` (4.8),
  `insert` (3.5), and `get` (1.2), are the hottest functions; natively the specializer and the inliner make most of
  them part of their callers, but here each unit is its own module, called through its export.
- **The collector**, 8.8 percent; calls into JavaScript (`wasm-to-js`, WASI's), 4.0.
- **`getEnv`**, 2.0 percent, read the whole environment through WASI at every call; the core now reads it once.

**The stack:** the least `--stack-size` with which the driver compiles a unit to wasm in node, found by bisection,
is 126 KB for a recursive Fibonacci program and 296 KB for `questlang/syntax/tokenizer.mod.quest`, the same with
`--liftoff-only` as without; both within a worker's 512 KB (wasm.md §6.2).

### 25.1. What the profile asked for (2026-11-15)

The work that followed took up what §25's profile named, measured each change, and ran the MLton suite in node for
the first time. Each timing below was taken after three minutes with the load average below 5,
the drivers alternating; the scripts are in the session's scratchpad, not the tree.

**Self-compilation in node**, `--backend wasm -j 1` into a fresh build directory, each change against the driver
before it (median of three alternating runs, wall time):

| Change | Before | After | Profile |
|---|--:|--:|---|
| Adapters this target does not need left out (part 1, `6639236b`) | 64.7 s | 60.8 s | adapters 11.0% → 1.3% |
| Each unit's own `boxInt` and `unboxInt` (part 2, `6ae4d2fe`) | 58.4 s | 45.1 s | boxing 10.2% → inlined |

- **The adapters:** on this target a pointer and a `QVal` are one `eqref`, so a closure whose parts are only boxed
  or unboxed between the two (`stringOp.equal` and `hash.string` given to a hash map, most often) already has the
  generic caller's signature. The represent pass leaves those adapters out when the unit's backend says so
  (`shapes.referencesAlike`). An adapter that converts an `Int` stays: without it the closure's uniform entry would
  box as much.
- **The boxes:** an `Int` boxed or unboxed called the runtime module's `boxInt` or `unboxInt`, another instance's
  export, which V8 does not inline. Each unit now has its own copies, which it does. Counted before the change
  (Liftoff only, so that each frame keeps its caller), the boxes came from hash maps' `insert`, `get`, and
  `findIndex`, `vector.append`, vectors' constructors, and `hexDigest`; a third had no caller recorded, the frames
  of tail calls. None was removed: making each one cheap took the whole tenth.
- **Not taken:** typed arrays, specialization on scalar type arguments, and flat tuples. After both changes the
  profile is led by the collector (12.7%) and the calls across units into `vector` and `hashMap` (`append` 8.7,
  `get` 7.4, `findIndex` 5.7, `insert` 4.4), which none of the three addresses.

**Self-compilation at the end** (`b2ccb26f`, two runs each, alternating), beside the arm64-built compiler doing
the same work:

| Run | Wall | User | Maximum resident |
|---|--:|--:|--:|
| Native (arm64-built stage 2), `--backend wasm` | 38.9, 40.0 s | 36.3, 37.2 s | 3.59, 3.60 GB |
| node | 47.8, 47.3 s | 58.3, 60.5 s | 3.47, 3.48 GB |

node takes **1.21** of the native compiler's wall time, against 1.63 in §25; the native time is above §25's 34.2 s
since the compiler has grown by the rest of the language's code. **The run suite** (`--phase run_c_compiled -j 1`,
the 300 programs): wasmtime 44.2 s wall, node 60.5 s, each starting a fresh engine per program.

**The MLton suite in node** (`benchmarks/mlton/run.py --backend wasm`, new then: built to WebAssembly and run
by `runtime/wasm/run.mjs` with 7800 KB of stack, `--scale 0.25`, one run each):

- **Checked** against MLton's output: 45 of 46 agree. raytrace's image differs in 396 of its 120,000 pixels, edge
  pixels whose rays a last bit of `sin` or `acos` decides: built natively with its mathematical functions taken
  from `util/realmath`, it writes the WebAssembly build's image byte for byte, so the difference is msun's against
  Apple's libm (wasm.md §4.3), not this target's.
- **Found:** two faults of the wasm backend, fixed in part 3 (`48d6267d`): `isnot` on tuples or options that may be
  proxies computed `is` (logic's occurs check failed at its first unification; `language/isnot_shared_tuples`),
  and a call at the end of an `if`'s arm, a switch's case, or a join's body was never a tail call (mandelbrot's and
  zern's loops overflowed). DLXSimulator and simple recurse deeper than node's default 984 KB of stack, natively
  under a raised limit too; run.py gives node 7800 KB.
- **Writing files** was the worst of it: ray took 50 and output1 37 times as long as natively, nearly all of it in
  WASI's `fd_write`, called for every character. Part 4 (`b2ccb26f`) buffers a file's writer in the core, 64 KB at
  a time, flushed when it is closed or flushed and when the program ends; ray went from 518 to 18 s and output1
  from 1893 to 33 s. A standard stream's writer is written at once, since a host reads what an input wrote when it
  ends.

**The suite in node at the end** (`b2ccb26f`), beside MLton (timed in the same run as the first, at the same
counts) and arm64 whole (§20.3's `quest-arm64-whole-eb7a20e2.jsonl`), seconds:

| Program | n | MLton | wasm, node | ratio | arm64 whole | wasm / arm64 |
|---|--:|--:|--:|--:|--:|--:|
| DLXSimulator | 2 | 4.72 | 25.47 | 5.4 | 11.22 | 2.3 |
| barnes-hut | 8192 | 4.43 | 22.11 | 5.0 | 9.31 | 2.4 |
| boyer | 3072 | 5.40 | 141.08 | 26.1 | 19.19 | 7.4 |
| checksum | 3072 | 9.89 | 99.88 | 10.1 | 28.98 | 3.4 |
| count-graphs | 3 | 4.50 | 38.75 | 8.6 | 10.21 | 3.8 |
| even-odd | 6 | 4.02 | 2.51 | 0.6 | 2.13 | 1.2 |
| fft | 4 | 4.05 | 65.40 | 16.1 | 5.33 | 12.3 |
| fib | 8 | 14.49 | 4.88 | 0.3 | 4.85 | 1.0 |
| flat-array | 12288 | 8.10 | 127.27 | 15.7 | 42.05 | 3.0 |
| hamlet | 96 | 10.30 | 16.54 | 1.6 | 8.45 | 2.0 |
| imp-for | 1024 | 4.19 | 146.07 | 34.9 | 5.32 | 27.4 |
| knuth-bendix | 768 | 8.91 | 260.09 | 29.2 | 24.52 | 10.6 |
| lexgen | 384 | 3.57 | 16.04 | 4.5 | 6.44 | 2.5 |
| life | 8 | 7.81 | 30.78 | 3.9 | 8.49 | 3.6 |
| logic | 64 | 6.78 | 17.43 | 2.6 | 9.50 | 1.8 |
| mandelbrot | 2 | 3.21 | 12.07 | 3.8 | 5.12 | 2.4 |
| matrix-multiply | 48 | 5.13 | 83.88 | 16.4 | 6.97 | 12.0 |
| md5 | 3 | 7.66 | 20.46 | 2.7 | 19.08 | 1.1 |
| mlyacc | 768 | 5.85 | 14.27 | 2.4 | 6.28 | 2.3 |
| model-elimination | 1 | 7.52 | 82.64 | 11.0 | 13.22 | 6.2 |
| mpuz | 32 | 4.49 | 22.30 | 5.0 | 8.09 | 2.8 |
| nucleic | 1024 | 4.71 | 13.12 | 2.8 | 5.96 | 2.2 |
| output1 | 3 | 6.78 | 31.73 | 4.7 | 51.91 | 0.6 |
| peek | 48 | 2.57 | 308.71 | 120.1 | 75.99 | 4.1 |
| pidigits | 1024 | 1.14 | 26.44 | 23.1 | 12.61 | 2.1 |
| psdes-random | 6 | 11.62 | 104.14 | 9.0 | 13.03 | 8.0 |
| ratio-regions | 384 | 1.28 | 14.84 | 11.6 | 2.32 | 6.4 |
| ray | 384 | 6.35 | 17.95 | 2.8 | 10.45 | 1.7 |
| raytrace | 24 | 6.53 | 16.69 | 2.6 | 7.73 | 2.2 |
| simple | 256 | 10.53 | 20.42 | 1.9 | 7.16 | 2.9 |
| smith-normal-form | 48 | 4.21 | 681.16 | 161.6 | 99.02 | 6.9 |
| string-concat | 64 | 2.07 | 13.21 | 6.4 | 4.28 | 3.1 |
| tailfib | 128 | 3.01 | 12.32 | 4.1 | 2.22 | 5.5 |
| tailmerge | 6144 | 5.46 | 158.67 | 29.0 | 18.80 | 8.4 |
| tak | 8 | 13.27 | 5.35 | 0.4 | 6.00 | 0.9 |
| tensor | 2 | 7.51 | 79.61 | 10.6 | 16.54 | 4.8 |
| tsp | 4 | 4.16 | 25.47 | 6.1 | 10.76 | 2.4 |
| tyan | 96 | 5.64 | 17.88 | 3.2 | 6.63 | 2.7 |
| vector-rev | 24 | 4.23 | 67.74 | 16.0 | 8.65 | 7.8 |
| vector32-concat | 12 | 2.69 | 52.43 | 19.5 | 6.76 | 7.8 |
| vector64-concat | 8 | 2.14 | 34.71 | 16.2 | 4.61 | 7.5 |
| vliw | 256 | 5.31 | 11.61 | 2.2 | 6.34 | 1.8 |
| wc-input1 | 4096 | 9.26 | 70.81 | 7.6 | 75.49 | 0.9 |
| wc-scanStream | 8192 | 5.73 | 540.32 | 94.3 | 27.43 | 19.7 |
| zebra | 16 | 2.94 | 37.36 | 12.7 | 11.02 | 3.4 |
| zern | 4096 | 3.44 | 31.89 | 9.3 | 4.77 | 6.7 |

Over the 46 programs, the geometric means: **7.20 times MLton's time** (8.91 at the first timing, before part 4)
and **3.53 times arm64's** (4.37). fib, tak, md5, wc-input1, and output1 are level with native or faster;
what is left above ten times native is imp-for (27), wc-scanStream (20), matrix-multiply and fft (12), and
knuth-bendix (11), each of its own code: wc-scanStream's time is its loop, inlined into `main`. They wait for a
profile of their own. The data are in `benchmarks/mlton/baselines/2026-11-15/`: `quest-wasm-node-48d6267d.jsonl`
(the first timing, with MLton's) and `quest-wasm-node-b2ccb26f.jsonl`.

## 26. Strings: the builder, capacity, static literals, chains (2026-11-16 to 2026-11-17)

The strings plan's steps 1–6 (retired 2026-11-17; [libraries.md](libraries.md) §1.2,
[extensions.md](extensions.md#string-literals), [ssa.md](ssa.md) §4.1), measured by its step 0's method: each step's
stage-2 compiler building its own tree's driver through arm64 from an empty build directory, at `-j 1` and `-j 8`, the
compilers alternating for three rounds (best of three shown, seconds); one `-j 1` build's collector statistics; and four
microbenchmarks, best user time of five runs. The machine was quiet (load 2–3).

Two groups, since main moved between them: base (main before step 1) and step 3 build the same driver, of 84,831 lines of
`questlang/`; steps 4 to 6, rebased onto main after the WASM backend landed, build one of 96,169 to 96,476 lines, so
their builds are slower and allocate more for that reason alone, and compare only with each other.

| | `-j 8` real | `-j 8` user | `-j 1` user | allocated | heap max |
|---|---:|---:|---:|---:|---:|
| base | 20.07 | 91.94 | 58.65 | 62.2 GB | 3.73 GB |
| step 3 (builder, capacity, read-only bit) | 18.83 | 88.48 | 56.61 | 59.0 GB | 3.62 GB |
| step 4 (static literals) | 26.35 | 100.12 | 68.31 | 65.7 GB | 4.84 GB |
| step 5 (chains) | 26.84 | 98.82 | 68.41 | 63.6 GB | 5.01 GB |
| step 6 (source rewrite) | 26.83 | 98.97 | 68.55 | 63.8 GB | 4.95 GB |

An earlier run (2026-11-16, best `-j 1` user: base 58.62, step 1 58.07, step 2 57.54, step 3 56.80) put steps 1 and
2 between base and step 3, each a little faster. Steps 1–3 together save 6% of the `-j 8` time and 5% of the allocation. Step 5 allocates 3% less than
step 4 and saves 1% of `-j 8` user time, with no change in wall time; step 6 changes nothing measurable, as expected
of a rewrite of a dozen loops, few of them hot. Step 4's own gain on the compiler is hidden by the change of tree.

| microbenchmark (user s) | base | step 3 | step 4 | step 5 | step 6 |
|---|---:|---:|---:|---:|---:|
| `sbsmall` (many short builders) | 0.64 | 0.43 | 0.38 | 0.39 | 0.38 |
| `sblong` (one long builder) | 0.31 | 0.31 | 0.31 | 0.31 | 0.31 |
| `concat` (chains of `<>`) | 0.50 | 0.51 | 0.40 | 0.31 | 0.31 |
| `literals` (a literal per call) | 0.21 | 0.21 | 0.03 | 0.03 | 0.03 |

The builder as functions (step 1) makes a short builder a third cheaper; static literals (step 4) make a literal
free, and a chain's literal parts no longer allocated; chains (step 5) take another fifth off `concat`.

### 26.1. Tuning the builder (step 7)

A counting build of the runtime, over one `-j 1` driver build by step 6's compiler: 2,633,332 builders made,
2,615,022 `toString`s, no other `clear`. At `toString`, 88% held under 256 bytes (most between 8 and 128), and 96%
had made no chunk; 97,779 long strings were shared by `strShared` (786 MB, against 49 MB copied by `str`), none
copied as a long append. So nearly every builder is used once, short, and in one piece, and each allocated a
512-byte buffer that its `toString` then copied.

Three runtimes, each linked into step 6's compiler and timed as above (all three build the same artifacts):
A, the current one; B, the buffer made on the first append at 32 bytes and doubled up to 512; BC, B with
`toString` handing an unchunked buffer to the string instead of copying it.

| | `-j 8` real | `-j 8` user | `-j 1` user | allocated | heap max | `sbsmall` |
|---|---:|---:|---:|---:|---:|---:|
| A (512 at once, copy) | 26.92–27.08 | 99.46 | 68.17 | 63.8 GB | 4.87 GB | 0.39 |
| B (grow) | 26.89–26.95 | 99.43 | 68.24 | 62.9 GB | 4.95 GB | 0.37 |
| BC (grow, hand over) | 26.15–26.58 | 98.18 | 68.29 | 62.8 GB | 4.92 GB | 0.36 |

BC is kept: each of its `-j 8` builds beat A's best, by 1–3%, and it allocates 1.6% less; at `-j 1` the three are
within noise. Growing alone (B) saves allocation but no time. Not tried, since the counts give them nothing to
win: the chunk array's policy and what `clear` keeps (no builder is cleared and reused), and the long-append
threshold (no long `str`). WASM's builder (`runtime/wasm/core`) is its own and unchanged.

## 27. Every backend at `81dd8afc` (2026-11-17)

The suite through C, ssac, arm64, and WebAssembly in node, at one commit, after the WebAssembly backend
([wasm.md](wasm.md)), the strings work (§26), and the omission of inferable type arguments had landed on main.

### 27.1. How they were taken

`run.py time --clean --scale 0.25 --timeout 1800`, one run each, with `--backend c`, `--backend ssac`, `--backend
arm64`, and `--backend wasm` (run by node), in that order, after the load average had been below 3 for 20 minutes;
it was 1.6 to 3.1 as each started. The compiler was `./quest` at `81dd8afc`, its stage 2 built by arm64. Programs were
compiled unit by unit, not as whole programs. MLton's times are those taken beside §25.1's first timing
(`baselines/2026-11-15/quest-wasm-node-48d6267d.jsonl`). The times are in `benchmarks/mlton/baselines/2026-11-17/`:
`quest-c-81dd8afc.jsonl`, `quest-ssac-81dd8afc.jsonl`, `quest-arm64-81dd8afc.jsonl`, and
`quest-wasm-node-81dd8afc.jsonl`.

### 27.2. Programs

| System | Geometric mean of time / MLton's | Without fib, tailfib, and tak | Without §27.3's six | Run time, all 46 |
|---|--:|--:|--:|--:|
| C | **1.95** | 2.47 | 2.42 | 14.0 min |
| ssac | **1.48** | 1.84 | 2.29 | 15.1 min |
| arm64 | **2.03** | 2.24 | 2.31 | 13.1 min |
| WebAssembly, node | **6.75** | 7.87 | 7.40 | 58.5 min |

arm64 takes 0.94 of the time it took at `e646e9ab` (§23, 2.16 against MLton's), and 1.04 of C's, as in §21.3; the
WebAssembly backend in node takes 0.94 of its time at §25.1's end (7.20), peek alone slower (391 s against 309 s).

### 27.3. What the means hide

Each backend's mean over all 46 is lower than its programs justify, C's and ssac's most:

- **fib, tailfib, and tak** take 0.05 to 0.09 of MLton's time through C and ssac, against 0.34 to 0.73 through arm64:
  clang, compiling the C, takes out work that neither MLton nor the arm64 backend does, as in §13.2.
- **imp-for and string-concat** run correctly through ssac in 0.07 and 0.36 of MLton's time, against arm64's 1.31 and
  1.17 and C's 2.62 and 3.81, apparently for the same reason.
- **knuth-bendix fails through ssac.** At its count, 768, it ends at once with `stack.overflow`, after about 1,190
  nested calls of `kbCompletion.kbrec.nextCriticals`, which the arm64 backend runs in constant stack; at count 1 its
  output is wrong (`run.py check --backend ssac knuth-bendix`). `run.py time` checks a program's output only at count
  1, so the failure was recorded as a time of 0.34 s. Both are fixed in §33.

Without those six, the three native backends are within 6% of one another.

### 27.4. Each program

Time against MLton's (below 1 is faster); `*` marks §27.3's ssac times.

| Benchmark | n | MLton (s) | C | ssac | arm64 | wasm, node |
|---|--:|--:|--:|--:|--:|--:|
| barnes-hut | 8192 | 4.43 | 2.03 | 1.98 | 2.09 | 4.54 |
| boyer | 3072 | 5.40 | 4.10 | 8.00 | 3.72 | 24.3 |
| checksum | 3072 | 9.89 | 5.13 | 0.84 | 1.36 | 10.1 |
| count-graphs | 3 | 4.50 | 2.47 | 7.33 | 2.14 | 8.55 |
| DLXSimulator | 2 | 4.72 | 2.79 | 2.18 | 2.42 | 5.48 |
| even-odd | 6 | 4.02 | 0.30 | 0.30 | 0.54 | 0.63 |
| fft | 4 | 4.05 | 1.19 | 1.20 | 1.37 | 15.6 |
| fib | 8 | 14.49 | 0.05 | 0.06* | 0.34 | 0.26 |
| flat-array | 12288 | 8.10 | 6.94 | 28.7 | 4.90 | 15.8 |
| hamlet | 96 | 10.30 | 0.81 | 0.85 | 0.66 | 1.42 |
| imp-for | 1024 | 4.19 | 2.62 | 0.07* | 1.31 | 34.9 |
| knuth-bendix | 768 | 8.91 | 3.42 | 0.04* | 2.32 | 26.6 |
| lexgen | 384 | 3.57 | 1.93 | 2.03 | 1.72 | 4.18 |
| life | 8 | 7.81 | 1.10 | 0.96 | 1.10 | 3.81 |
| logic | 64 | 6.78 | 1.84 | 1.40 | 1.44 | 2.57 |
| mandelbrot | 2 | 3.21 | 1.54 | 1.51 | 1.56 | 3.66 |
| matrix-multiply | 48 | 5.13 | 1.16 | 1.14 | 1.45 | 8.44 |
| md5 | 3 | 7.66 | 2.16 | 1.70 | 1.94 | 2.70 |
| mlyacc | 768 | 5.85 | 1.23 | 1.00 | 1.10 | 2.33 |
| model-elimination | 1 | 7.52 | 2.70 | 5.02 | 2.33 | 10.1 |
| mpuz | 32 | 4.49 | 2.38 | 1.03 | 1.56 | 4.98 |
| nucleic | 1024 | 4.71 | 1.26 | 1.17 | 1.29 | 2.79 |
| output1 | 3 | 6.78 | 7.67 | 7.67 | 7.70 | 4.79 |
| peek | 48 | 2.57 | 37.1 | 39.5 | 52.0 | 152 |
| pidigits | 1024 | 1.14 | 8.10 | 8.55 | 10.2 | 23.1 |
| psdes-random | 6 | 11.62 | 1.67 | 1.11 | 1.13 | 8.94 |
| ratio-regions | 384 | 1.28 | 3.54 | 3.41 | 3.92 | 11.6 |
| ray | 384 | 6.35 | 1.80 | 1.76 | 1.79 | 1.78 |
| raytrace | 24 | 6.53 | 1.15 | 1.19 | 1.21 | 2.43 |
| simple | 256 | 10.53 | 0.75 | 0.64 | 0.80 | 1.82 |
| smith-normal-form | 48 | 4.21 | 14.2 | 12.1 | 23.6 | 151 |
| string-concat | 64 | 2.07 | 3.81 | 0.36* | 1.17 | 6.25 |
| tailfib | 128 | 3.01 | 0.08 | 0.09* | 0.73 | 4.01 |
| tailmerge | 6144 | 5.46 | 7.32 | 2.93 | 2.91 | 28.1 |
| tak | 8 | 13.27 | 0.06 | 0.06* | 0.46 | 0.40 |
| tensor | 2 | 7.51 | 2.05 | 1.79 | 2.22 | 6.05 |
| tsp | 4 | 4.16 | 2.52 | 2.36 | 2.70 | 5.95 |
| tyan | 96 | 5.64 | 1.34 | 1.18 | 1.22 | 3.05 |
| vector-rev | 24 | 4.23 | 1.69 | 1.33 | 2.02 | 16.0 |
| vector32-concat | 12 | 2.69 | 1.48 | 1.30 | 2.50 | 18.9 |
| vector64-concat | 8 | 2.14 | 1.28 | 1.13 | 2.15 | 15.8 |
| vliw | 256 | 5.31 | 1.28 | 2.82 | 1.13 | 2.05 |
| wc-input1 | 4096 | 9.26 | 8.15 | 8.14 | 8.16 | 7.38 |
| wc-scanStream | 8192 | 5.73 | 9.70 | 3.25 | 3.60 | 89.8 |
| zebra | 16 | 2.94 | 4.54 | 7.16 | 5.48 | 12.1 |
| zern | 4096 | 3.44 | 1.21 | 1.17 | 1.37 | 8.98 |

## 28. Tuning vector and hashMap on the compiler (2026-11-17)

`collections/vector` and `collections/hashMap` ([libraries.md](libraries.md) §2.1, §2.2) tuned on a build of the
compiler's driver (96,658 lines of `questlang/` and 8,727 of `lib/`). None of the MLton conversions uses either module,
so the suite's programs are unchanged; only the compiler (and other programs using them) can be faster.

### 28.1. What a driver build does with them

Counted by a temporary counter in the runtime that the two modules called (not committed), over one `-j 1` build of
the driver from an empty build directory:

- **hashMap:** 23.1 million maps, of which only 2.48 million (11%) ever held a key, 970,000 more than 8, and
  124,000 more than 64. Four functions make most of the empty ones: `model.stripAliases` (7.7 million, two a call),
  `symbols.newScope` (5.3 million, five a scope), `canonical.build` (3.7 million), and `layout.resolvedShape`
  (1.0 million). Lookups: 148 million, 47% hits, 72% at the first probe. Deletes: 178,000.
- **vector:** 227 million vectors, 93 million of them a map's four dense vectors. Of the 68 million others that
  held an element, 49% held one at most, 72% two, 91% six, and 0.5% more than 64.

An empty map was a 96-byte tuple, an 8-slot indices array, and four vectors (a tuple and an empty array each),
360 bytes; an empty vector is 48 bytes (its tuple and an empty array, which `array of :T end` allocates each time,
and which stays so, since sharing one would make two empty arrays `is` the same); a vector's first append allocated
6 slots.

### 28.2. The changes

- **hashMap:** a map's arrays are a table of their own, made on its first insert, so an empty map is its own tuple
  alone; the table holds plain arrays rather than four vectors, each dense array as long as the 2/3 of the indices
  it fills before the table grows; the deleted flags are allocated on the first delete; growing copies the arrays
  directly rather than appending entry by entry; `newWithCapacity(n)` holds n entries without growing (it grew
  before n). A first table of 4 slots rather than 8 allocated 0.4% more, so 8 stays.
- **vector:** the first append allocates 4 slots rather than 6, and growth doubles rather than adding half; `copy`,
  `concat`, and `fromArray` allocate exactly their elements rather than at least 6. Over the measured lengths,
  doubling from 4 allocates 8.0 GB of arrays against 10.0 GB growing by half from 6 (from 2, 7.9 GB, in 22% more
  arrays; from 8 by half, 10.7 GB): growing by half passes through more arrays, each with its 16-byte header.

### 28.3. Measurements

Each compiler built by the release compiler (`79495c86`) from main at `900aa5c3` with the change or changes in its
`lib/`, building its own tree's driver through arm64 from an empty build directory: allocation from one `-j 1`
build's collector statistics; times best of three, the compilers alternating, once the load average had been under
5 for three minutes (it was 3.9 at the start, 5.8 at the end).

| | allocated | heap max | `-j 1` real | `-j 1` user | `-j 8` real | `-j 8` user |
|---|---:|---:|---:|---:|---:|---:|
| main | 64.5 GB | 4.94 GB | 78.87 | 72.85 | 27.62 | 105.14 |
| vector alone | 62.4 GB | 4.45 GB | | | | |
| hashMap alone | 53.1 GB | 3.93 GB | | | | |
| both | 50.8 GB (−21%) | 4.61 GB | 67.01 (−15%) | 61.56 (−15%) | 24.16 (−13%) | 90.87 (−14%) |

## 29. The compiler on `util/json` (2026-11-18)

The compiler's own JSON module (`questlang/common/json`) replaced by `util/json` ([libraries.md](libraries.md) §1.13,
[json.md](json.md)), measured as §28.3 measured, on a driver build, which parses every `.qi` and `.qm` file
it reads. Each compiler was built by the release compiler (`cbf6167a`) from its own tree, both trees otherwise at
`b324e54d`: before, with `questlang/common/json`; after, with `util/json` as first written, and with its objects
starting from shared empty arrays and index, at capacity 2 (`7044bed7`). Allocation and live objects are from one
`-j 1` build's collector statistics.

| | allocated | heap max | live max | objects live |
|---|---:|---:|---:|---:|
| before | 50.98 GB | 3.58 GB | 1.86 GB | 36.35M |
| `util/json`, first | 51.13 GB | 3.93 GB (+10%) | 1.94 GB | 39.48M |
| `util/json`, shared empties | 51.13 GB | 3.68 GB (+3%) | 1.93 GB | 36.71M |

Times best of three, the two compilers alternating, after the load average had been under 5 for three minutes. It
was 1.8 at the start but 29.7 at the end, so the real times, spread from 73 to 153 s at `-j 1` and from 27 to 53 s
at `-j 8`, say nothing; the user times are steadier:

| | `-j 1` real | `-j 1` user | `-j 8` real | `-j 8` user |
|---|---:|---:|---:|---:|
| before | 73.40 | 66.67 | 26.64 | 92.25 |
| after | 90.00 | 68.80 (+3%) | 28.12 | 94.31 (+2%) |

The change is for one implementation of JSON, not for speed: the plan expected objects without a tuple, a vector, and
a hash map each to save allocation, but JSON is too small a part of a build's 51 GB for the saving to show, and the
first version's fresh empty arrays and table per object cost more live memory than they saved. The user times'
2 to 3% is near this machine's noise and was not pursued.

## 30. Scalar replacement through a loop's parameters (2026-11-20)

The tasklist's entry "Escape analysis gives up on an allocation merged with a constant" asked for escape analysis
(§9) to take an option merged with the shared `none`, as `hashMap.get`'s result is. Scalar replacement
([ssa.md](ssa.md) §4.3) already takes that merge where it is a join of two paths: a probe whose `hashMap.get` is
inlined and tested where it is made keeps no box. What it did not take is the merge carried round a loop, as a search
carries `none` until it finds a match: the loop header's parameter and the body's join are bound to each other, and
each waited for the other to be found a pointer first. `ssa/scalars` now assumes every parameter is one until an
edge binds it to something else, and computes each block's taken edges once a round, which its own allocation needed.

Measured by allocation counts, which need no idle machine, before (`358d34f4`) and after, each tree's compiler
built by its own `./quest`:

- **The compiler,** built whole (`--whole-program`), building the driver separately at `-j 1` under
  `QUEST_GC_CHECK=allocations`: 982,986,788 allocations before, 980,325,065 after (0.27% fewer). Of the 2.66M, the
  change itself removes the boxes `qf_isProxyTest` made (1.21M) and a few smaller ones; the rest is the pass's own
  allocation, its taken edges computed once a round rather than at each use (`qf_targets_2` and `qf_pointers_2`,
  6.76M to 5.40M). A first version that recomputed the edges at each use counted 975,608,713, 9.08M of the
  difference `qf_home`'s: that build happened to inline `sort.bisectRight` into `regalloc.home`, whose comparison
  closure was then only read. The whole-program inliner's choices move with the program's size, so counts of a whole
  build differ by such amounts between compilers that differ elsewhere.
- **The MLton suite** (`allocations.py`, every program, separate builds, `--scale 0.25`): mlyacc 538,823,377 to
  538,641,361 (0.03% fewer); the other 45 unchanged. peek and zebra built whole: unchanged, 17,280,001,355 and
  757,183,343.

The change is kept, being 50 lines in one function of one pass with a unit test (`ssa_scalars`), but it is not the
lever the entry hoped for. The `maybe.some` boxes that remain are not merges a pass inside one function can remove;
how many are returned and how many passed to calls was not counted.

## 31. Character I/O without a lock per character (2026-11-20)

`reader.more`, `reader.getChar`, and `writer.putChar` now call `getc_unlocked` and `putc_unlocked` rather than
`fgetc` and `fputc` (§3.4, `runtime/quest_stdlib.c`), which is safe while Quest code runs on one thread, as the
runtime's comment there says. The calls that move several characters (`fread`, `fwrite`) lock once per call and are
unchanged; wasm's readers and writers have no lock and are unchanged.

Times on arm64 (the default), the programs built separately, `run.py time --clean --scale 0.25`, one run each, before
(`17989999`) and after, once the load average had been under 5 for three minutes (2.2 at the start), with MLton's
times at the same counts from §25's table:

| Program | n | before | after | before / after | MLton | after / MLton |
|---|--:|--:|--:|--:|--:|--:|
| wc-input1 | 4096 | 166.38 | 12.92 | 12.9 | 9.26 | 1.40 |
| output1 | 3 | 64.35 | 7.80 | 8.25 | 6.78 | 1.15 |

The driver build (`-j 8`, from an empty build directory, each tree's compiler building its own tree, best of three,
the two alternating) did not change: 28.44 s real and 86.3 to 87.4 s user before, 27.96 s and 87.5 to 89.5 s after,
the load rising to 19 by the end. The compiler reads its sources with `getString`, which was never per character,
and writes its output with `putString`.

`io/lines` (libraries.md §3.3), which reads a line a character at a time through `reader.getChar`, gets the same
gain.

## 32. One object per closure (2026-11-20)

A closure that captures anything was two objects, a `QClosure { fn, env }` and its environment; it is now one, its
code pointer first and its descriptors and captures after it, the code taking the closure itself as its first
argument (`9b9fefc5`, ABI 88; [c-representation.md](c-representation.md) §6.1–6.3). An indirect call loads one word
instead of two, and a direct call passes the callee instead of loading its `env`. A second change lets escape analysis
keep a closure on the stack when it is only passed to its own code (`cd257009`, [ssa.md](ssa.md) §4.2). This is the
"One allocation per closure" of §3.2.

Allocations were counted by layout (a temporary counter in the `allocations` mode: each allocation whose layout is
`QClosure`, `QAdaptClosure`, `env_` or `closure_`), which needs no idle machine. Times are on arm64, `run.py time
--clean --scale 0.25`, one run each, once the load average had been under 5 for three minutes (3.4 to 1.8 during the
runs), each tree's compiler built by its own `./quest`: before (`833bd878`), the representation (`9b9fefc5`), and the
escape rule (`cd257009`), the last two timed again together in a second session.

**Allocations.**

| Program | before | one object | ratio | closures and environments before | after |
|---|--:|--:|--:|--:|--:|
| ratio-regions | 8,626,739 | 5,268,878 | 0.611 | 3,357,861 + 3,358,162 | 3,358,162 |
| knuth-bendix | 201,320,331 | 128,551,789 | 0.639 | 72,768,542 + 72,876,034 | 72,876,034 |
| peek | 3,600,000,310 | 2,800,000,230 | 0.778 | 800,000,080 + 800,000,080 | 800,000,080 |
| logic | 291,679,883 | 230,531,029 | 0.790 | 61,148,854 + 66,696,227 | 66,696,227 |
| ray | 100,949,735 | 80,763,415 | 0.800 | 20,186,320 + 20,186,320 | 20,186,320 |
| model-elimination | 1,532,839,215 | 1,238,469,800 | 0.808 | 301,102,375 + 303,266,717 | 303,266,717 |
| boyer | 216,717,364 | 186,488,832 | 0.861 | 30,228,532 + 30,228,532 | 30,228,532 |
| hamlet | 109,477,900 | 94,565,213 | 0.864 | 14,912,689 + 15,145,787 | 15,145,787 |
| All 46, at `--scale 0.05` | 8,410,425,462 | 7,049,065,444 | 0.838 | 1,382,239,428 + 1,425,584,567 | |

The counts are at `--scale 0.05`. A closure's environment and its closure become
one object, so the count falls by the heap closures that had a heap environment: where environments outnumbered
closures (count-graphs, tsp, zebra, logic), escape analysis had kept the closure on the stack, its environment
escaping by being passed to the code, and those stay one heap object each. Bytes fall by the environment's header and
the `env` word.

**The compiler,** stage 2 building the driver (`compile`, from an empty build directory), the compiler of before
and the new one compiling the same source: 1,096,954,740 allocations and 50.75 GB before, 1,056,399,005 and
49.86 GB after (3.7 and 1.75 percent fewer). Of the 40.6M, 28.6M are closures; the rest are the compiler's own
allocations for the SSA it builds, one load fewer at each indirect call. 48.9M closures remain that merging leaves
alone: adapt plans' (`QAdaptClosure`, 4.6 percent of the build's allocations), which have no environment of their
own. The build's time did not move: 65 s before, 64 s after, one run each.

**Times.** The geometric mean of the 46 ratios, after over before, is 0.980. The programs that moved by more than 2
percent:

| Program | n | before | after | after / before |
|---|--:|--:|--:|--:|
| ratio-regions | 384 | 4.21 | 3.62 | 0.860 |
| zern | 4096 | 4.85 | 4.21 | 0.868 |
| peek | 48 | 133.06 | 116.58 | 0.876 |
| logic | 64 | 9.76 | 8.75 | 0.897 |
| hamlet | 96 | 7.02 | 6.47 | 0.922 |
| vliw | 256 | 5.79 | 5.45 | 0.941 |
| model-elimination | 1 | 15.92 | 15.29 | 0.960 |
| boyer | 3072 | 19.00 | 18.31 | 0.964 |
| life | 8 | 8.96 | 8.64 | 0.964 |
| mlyacc | 768 | 6.13 | 5.97 | 0.974 |
| lexgen | 384 | 5.97 | 5.84 | 0.978 |
| string-concat | 64 | 2.45 | 2.39 | 0.976 |
| tsp | 4 | 11.10 | 11.44 | 1.031 |

**The escape rule** (a closure passed to its own code is not an escape, [ssa.md](ssa.md) §4.2) removes 0.054
percent of the suite's allocations (7,049,065,444 to 7,045,244,634): tsp's 12,664,859 to 10,567,708 (16.6 percent),
simple's 0.49, count-graphs' 0.36, pidigits' 3.2 (of 626,881). Its geometric mean against the representation alone,
timed together, is 1.0004; tsp went from 11.45 to 10.95 s (0.956), every other program within 2.5 percent, mlyacc's
2.5 with its allocations unchanged. The plan had counted on 0.7 percent: the closures whose environments escaped only
by being passed to the code, but most of them are passed in a tail call, as count-graphs' `outer` tail-calls the
closure it makes, and a tail call's arguments outlive the caller's frame. A first version that applied the rule in a
function with a tail call cost that function its tail calls (`tailCalls` makes none where a slot's address is passed
to a call): life's `nthgen` recursed instead, 8 percent slower, so the rule now leaves such functions, and those that
call themselves, alone. It is kept, being about 100 lines with a unit test (`ssa_escape`), but tsp is the only program
it helps.

## 33. ssac's `volatile` locals (2026-11-20)

knuth-bendix failed through ssac with `stack.overflow` (§27.3): `kbCompletion.kbrec.nextCriticals` calls `process`
inside a `try`, which calls `nextCriticals` again, so each round keeps a frame, about 1,190 of them, in every
backend. arm64's frame for it is small; ssac's was 6.8 KB, and 1,190 of those are the 8 MB stack. ssac declared every
value of a function that enters a `try` `volatile` (1,941 of them in `nextCriticals`, after inlining), and clang
gives each `volatile` local a stack slot of its own, kept in no register and shared with no other.

C needs a local `volatile` only if it is read after `_setjmp` returns a second time and may have changed since the
first. The values live where a handler begins are the only ones a raise can lead to reading, so ssac now declares
those alone `volatile`, found by a liveness pass over the blocks the handlers reach (`handlerLive` in
`questlang/codegen/c/ssac`); memory is still reached through `volatile` pointers, since a stack slot the body writes
may be read in the handler. `nextCriticals`' frame is 816 bytes, and `ssac_print`'s try (tests/source/questlang)
keeps `volatile` the two values its handler uses and no other.

`run.py time` checked a run's output only at count 1, since expected/ records no other count's, so the overflow was
timed as 0.34 s. A run at any other count must now exit as the run at count 1 does; one that does not is recorded as
failed, with the first line of its standard error.

ssac, before (the release at `6d16a73c`) and after, `run.py time --backend ssac --clean --scale 0.25`, one run each,
once the load average had been under 5 for three minutes (3.8 at the start, 5.3 at the end), with MLton's times
from §27.4:

| Benchmark | n | before (s) | after (s) | before / after | after / MLton | C / MLton (§27.4) |
|---|--:|--:|--:|--:|--:|--:|
| flat-array | 12288 | 251.90 | 60.48 | 4.17 | 7.47 | 6.94 |
| count-graphs | 3 | 34.36 | 9.79 | 3.51 | 2.18 | 2.47 |
| vliw | 256 | 15.68 | 5.84 | 2.68 | 1.10 | 1.28 |
| model-elimination | 1 | 39.82 | 16.13 | 2.47 | 2.14 | 2.70 |
| boyer | 3072 | 43.52 | 22.69 | 1.92 | 4.20 | 4.10 |
| hamlet | 96 | 8.89 | 5.08 | 1.75 | 0.49 | 0.81 |
| mlyacc | 768 | 6.68 | 5.90 | 1.13 | 1.01 | 1.23 |
| zebra | 16 | 20.40 | 18.73 | 1.09 | 6.37 | 4.54 |
| knuth-bendix | 768 | failed | 30.72 | | 3.45 | 3.42 |
| tak | 8 | 0.81 | 0.80 | 1.01 | 0.06 | 0.06 |
| fib | 8 | 0.77 | 0.78 | 0.99 | 0.05 | 0.05 |
| peek | 48 | 105.27 | 105.90 | 0.99 | 41.2 | 37.1 |

So the programs §13 and §27.4 found slow through ssac alone (flat-array, count-graphs, boyer, vliw,
model-elimination) were slow for this reason, and now run in about C's time; those without a `try` in their hot
code (tak, fib, peek) are unchanged. The rest of the suite was not timed again.

## 34. Adapter closures made once, or not at all (2026-11-21)

A function converted to a function type whose C signature differs, most often a concrete function passed to a library's
generic one, was a new two-word closure holding the original at each conversion (`QAdaptClosure`, an adapt plan's,
[ir.md](ir.md) §8.4.1). The thunk pass now makes three kinds of them static, once, or not at all: an imported module's
function converted (`hash.int` to `hashMap.new`, `sort.intCompare` to `sort.sort`) has a static adapter calling the
member directly (`2514c0a8`); a closure made only to be converted, a lambda passed to `vector.map` or
`hashMap.forEach`, is made at the converted type, a copy of its function, one allocation where there were two
(`ab6449a5`); and a conversion of an immutable global the program computes is made once, where the global is bound
(`530911fa`).

**Allocations**, counted by layout (a temporary counter in the `allocations` mode), before the plan (`316e9ae1`) and
after:

- **The compiler's build** (stage 2 compiling the driver, from an empty `.build/quest-stages`): 48.6 million adapter
  closures to none. 89 percent were imported functions passed to generic ones (`hashMap.new(intEqual hash.int)` in
  `types/model`, `sort.bisectRight(... sort.intCompare)` in `machine/regalloc`), the rest lambdas passed to
  `hashMap.forEach`. The build's allocations went from 1,055.8 to 1,012.2 million with the first step, 4.1 percent
  fewer; the later steps add about 150 lines to the pass, which the build compiles, and it ends at 1,014.3 million.
- **The MLton suite**, all 46 at `--scale 0.05`: 21.8 million adapter closures to 147,198, and 7,045.2 to 7,023.1
  million allocations (0.31 percent fewer): simple 6.86 percent fewer (its `lists.map` lambdas), model-elimination
  0.54 (its global `matchConv`, converted at each call), tyan 0.51, vliw 0.45, mlyacc 0.41, nucleic 0.26.

The plan's last stage, hoisting conversions that repeat in a loop, was not taken: after the three changes too few
adapter closures remain for hoisting or a cache to matter. A cache from (closure, type) to adapter would cost a lookup
at each conversion, more than the allocation it saves, and keep every closure it saw alive.

**Times**, on arm64, `run.py time --scale 0.25`, under `tools/exclusive` (load under 5): the seven programs whose
allocations moved by more than 0.1 percent, and the compiler's build. The whole suite waits for the next baseline.

| Program | n | before | after | after / before |
|---|--:|--:|--:|--:|
| simple | 256 | 8.44 | 8.02 | 0.950 |
| tyan | 96 | 6.96 | 6.89 | 0.990 |
| count-graphs | 3 | 9.61 | 9.59 | 0.998 |
| model-elimination | 1 | 15.93 | 15.84 | 0.994 |
| mlyacc | 768 | 6.19 | 6.25 | 1.010 |
| vliw | 256 | 5.54 | 5.57 | 1.005 |
| nucleic | 1024 | 6.15 | 6.11 | 0.993 |

simple, tyan, and count-graphs are means of five runs each, the two compilers alternating (simple 8.39 to 8.54 s before,
7.97 to 8.06 after); the others one run each, within the ±3 percent a single run varies by. A single run first showed
simple 3 percent slower, which the five did not bear out. The compiler's build took 68 and 67 s before, 69 and 67 s
after.

**Why simple gains 5 percent and the collector does not explain it:** under `QUEST_GC_STATS=1` simple allocated 28,650
MB before and 27,058 MB after, and its 465 and 439 collections paused for 51 and 53 ms in all, under 1 percent of the
run. Dead young objects cost the collector almost nothing; what the 66 million adapter closures cost was their
allocation, the call through each, and its conversions, about 6 ns apiece. The stats also report no minor collections
(`gc minors: 0`) for simple's 465, which is worth a look of its own.

## 35. Every backend at `7dfe1ddb` (2026-11-21)

The suite through C, ssac, arm64 (unit by unit and whole program), and WebAssembly in node, at one commit, after the
work since §27 had landed on main: character I/O without a lock per character (§31), one object per closure (§32),
ssac's `volatile` locals (§33), and adapter closures made once (§34), among others.

### 35.1. How they were taken

`run.py time --scale 0.25`, one run each, with `--backend c` (with `--clean` and `--mlton`, so MLton's times are from
the same hour), `--backend ssac`, `--backend arm64`, `--backend arm64 --whole-program`, and `--backend wasm
--wasm-engine node`, in that order. Each run took the lock and waited for the load to stay under 5 for 180 s
(`tools/exclusive`). The compiler was `./quest` at `7dfe1ddb`, its stage 2 built by arm64. The times are in
`benchmarks/mlton/baselines/2026-11-21/`: `mlton.jsonl` and `quest-{c,ssac,arm64,arm64-whole,wasm-node}-7dfe1ddb.jsonl`.

mlyacc failed to compile as a whole program, on every backend: when the simplifier's last round (its sixth) contified
a group's last function, the group's empty funs statement reached closure conversion, which read its first function.
`26e6351f` drops such statements; mlyacc's whole-program time is from a compiler with that fix, alone of the 46.

### 35.2. Programs

| System | Geometric mean of time / MLton's | Without fib, tailfib, and tak | Without §27.3's six | Run time, all 46 | Against §27 |
|---|--:|--:|--:|--:|--:|
| C | **1.73** | 2.17 | 2.11 | 11.8 min | 0.88 |
| ssac | **1.25** | 1.54 | 1.70 | 9.1 min | 0.76 |
| arm64 | **1.79** | 1.96 | 2.00 | 10.6 min | 0.88 |
| arm64, whole program | **1.85** | 2.03 | 2.04 | 10.6 min | |
| WebAssembly, node | **6.79** | 7.92 | 7.43 | 58.4 min | 1.00 |

"Against §27" is the geometric mean of each program's time over its time in §27.4, knuth-bendix left out (§27.3's
ssac time of it was a failure). arm64 takes 1.04 of C's time (0.95 without §27.3's six), as in §27; whole program,
1.07 (0.97), and 1.03 of arm64's unit by unit.

- **The three native backends gained 12 to 24%** since §27, most of it in a few programs: output1 and wc-input1 take
  0.12 and 0.15 of their §27 times through each (§31), ray 0.56 to 0.58, and ratio-regions 0.72 to 0.73. ssac's
  larger gain is §33's: flat-array 0.25 of its §27 time, count-graphs 0.28, vliw 0.37, model-elimination 0.39, boyer
  0.47, and hamlet 0.53.
- **The WebAssembly backend is unchanged**, no program moving by more than 15%.
- **Whole program is slower than unit by unit for a few programs:** checksum takes 2.18 times arm64's unit-by-unit
  time, string-concat 1.77, md5 1.29, count-graphs 1.19, and mpuz 1.15; it is faster for ratio-regions (0.66), peek
  (0.75), and zebra (0.77). §37 finds and fixes the causes.

### 35.3. Each program

Time against MLton's (below 1 is faster).

| Benchmark | n | MLton (s) | C | ssac | arm64 | arm64, whole | wasm, node |
|---|--:|--:|--:|--:|--:|--:|--:|
| barnes-hut | 8192 | 4.64 | 1.90 | 1.81 | 1.95 | 1.96 | 4.37 |
| boyer | 3072 | 5.45 | 3.87 | 3.71 | 3.38 | 3.47 | 23.9 |
| checksum | 3072 | 9.86 | 5.13 | 0.85 | 1.35 | 2.95 | 10.1 |
| count-graphs | 3 | 4.48 | 2.49 | 2.08 | 2.09 | 2.47 | 8.60 |
| DLXSimulator | 2 | 4.77 | 2.80 | 2.13 | 2.38 | 2.38 | 5.29 |
| even-odd | 6 | 4.09 | 0.30 | 0.29 | 0.53 | 0.53 | 0.62 |
| fft | 4 | 4.15 | 1.17 | 1.18 | 1.32 | 1.34 | 15.3 |
| fib | 8 | 14.46 | 0.05 | 0.06 | 0.34 | 0.34 | 0.26 |
| flat-array | 12288 | 8.07 | 6.95 | 7.33 | 4.88 | 4.87 | 15.7 |
| hamlet | 96 | 10.15 | 0.79 | 0.45 | 0.65 | 0.73 | 1.45 |
| imp-for | 1024 | 4.17 | 2.63 | 0.06 | 1.28 | 1.30 | 35.0 |
| knuth-bendix | 768 | 8.86 | 3.18 | 3.35 | 2.17 | 2.11 | 27.1 |
| lexgen | 384 | 3.62 | 1.76 | 1.69 | 1.67 | 1.67 | 4.13 |
| life | 8 | 7.82 | 1.08 | 0.96 | 1.11 | 1.08 | 3.81 |
| logic | 64 | 6.75 | 1.66 | 1.25 | 1.30 | 1.27 | 2.59 |
| mandelbrot | 2 | 3.21 | 1.53 | 1.52 | 1.55 | 1.59 | 3.68 |
| matrix-multiply | 48 | 5.21 | 1.12 | 1.12 | 1.42 | 1.43 | 8.16 |
| md5 | 3 | 7.55 | 2.21 | 1.72 | 1.96 | 2.53 | 2.74 |
| mlyacc | 768 | 5.93 | 1.17 | 0.97 | 1.07 | 1.06 | 2.31 |
| model-elimination | 1 | 7.50 | 2.36 | 1.99 | 2.05 | 2.08 | 10.2 |
| mpuz | 32 | 4.48 | 2.37 | 1.02 | 1.58 | 1.81 | 4.97 |
| nucleic | 1024 | 4.72 | 1.25 | 1.16 | 1.27 | 1.27 | 2.77 |
| output1 | 3 | 6.80 | 0.95 | 0.94 | 0.94 | 0.95 | 4.77 |
| peek | 48 | 2.50 | 36.8 | 39.4 | 46.2 | 34.8 | 159 |
| pidigits | 1024 | 1.13 | 8.17 | 8.58 | 10.3 | 11.4 | 23.5 |
| psdes-random | 6 | 11.62 | 1.68 | 1.10 | 1.12 | 1.13 | 8.93 |
| ratio-regions | 384 | 1.22 | 2.65 | 2.61 | 2.99 | 1.98 | 12.3 |
| ray | 384 | 6.56 | 0.97 | 0.93 | 1.00 | 1.09 | 1.72 |
| raytrace | 24 | 6.47 | 1.12 | 1.07 | 1.19 | 1.19 | 2.47 |
| simple | 256 | 10.58 | 0.67 | 0.60 | 0.75 | 0.71 | 1.80 |
| smith-normal-form | 48 | 4.19 | 14.0 | 12.2 | 23.7 | 23.7 | 150 |
| string-concat | 64 | 2.04 | 3.83 | 0.36 | 1.19 | 2.09 | 6.48 |
| tailfib | 128 | 3.01 | 0.08 | 0.08 | 0.73 | 0.74 | 4.00 |
| tailmerge | 6144 | 5.43 | 7.35 | 2.92 | 2.92 | 2.93 | 28.3 |
| tak | 8 | 13.09 | 0.06 | 0.06 | 0.46 | 0.46 | 0.40 |
| tensor | 2 | 7.47 | 2.06 | 1.81 | 2.21 | 2.22 | 6.06 |
| tsp | 4 | 4.04 | 2.49 | 2.34 | 2.75 | 2.77 | 6.05 |
| tyan | 96 | 5.43 | 1.39 | 1.13 | 1.24 | 1.19 | 3.08 |
| vector-rev | 24 | 3.79 | 1.90 | 1.52 | 2.29 | 2.30 | 17.4 |
| vector32-concat | 12 | 2.63 | 1.52 | 1.33 | 2.58 | 2.60 | 19.6 |
| vector64-concat | 8 | 2.14 | 1.31 | 1.13 | 2.17 | 2.18 | 16.1 |
| vliw | 256 | 5.38 | 1.19 | 1.04 | 1.02 | 1.10 | 2.01 |
| wc-input1 | 4096 | 9.29 | 1.21 | 1.22 | 1.22 | 1.21 | 7.27 |
| wc-scanStream | 8192 | 5.61 | 9.90 | 3.30 | 3.55 | 4.00 | 91.2 |
| zebra | 16 | 2.78 | 4.76 | 5.03 | 4.96 | 3.81 | 12.8 |
| zern | 4096 | 3.35 | 1.02 | 0.91 | 1.26 | 1.26 | 9.25 |

## 36. What inlining util/maybe, util/iter, and collections/vector would gain (2026-11-22)

The tasklist's entry "A few library modules inlined into their importers, as in a whole program" asks first how much
of a whole program's gain those three modules account for. Measured at `f163904b` with an experiment's flag,
`--apart MODULE` (not kept), under which a whole program compiles MODULE apart, as it does the prelinked modules,
rather than merging it: its abstract types stay opaque and its calls stay calls. `string` is named too, since
`util/iter` imports it and a module merged and built apart would be linked twice. Instructions retired
(`/usr/bin/time -l`, which load barely changes).

**`benchmarks/iter/`,** instructions per element, 20,000,000 elements. The program imports nothing else but
`util/strutil` (once, for its argument) and the prelinked modules, so its whole build is what the list would give it:

| Workload | Separate | Whole program | Whole, the three apart |
|---|---:|---:|---:|
| `loop` | 17.2 | 17.1 | 17.1 |
| `map` | 83.2 | 11.1 | 83.2 |
| `filter` | 153.2 | 45.1 | 153.3 |
| `sumInt` | 141.9 | 45.2 | 141.8 |

Every instruction a whole program saves here is the three modules'.

**The compiler.** Three builds of the driver by stage 2 (arm64, `-j 8`): separate (stage 2 itself), whole
(`--whole-program`), and whole with the three and `string` apart. Each then built the driver separately at `-j 1`
into an empty build directory; all three wrote the same assembly for every one of the 212 units:

| Compiler | Instructions retired | Against separate |
|---|---:|---:|
| Separate | 506.58 G | 1.000 |
| Whole | 483.60 G | 0.955 |
| Whole, the three apart | 496.43 G | 0.980 |

A whole program saves 22.98 G; with the three apart it saves 10.15 G, so the three account for 12.83 G, 56% of the
gain, or 2.5% of the separate compiler's instructions. That is measured inside a whole program, where the rest of the
program is inlined too; inlining only the three into separately compiled units may gain somewhat less, since their
callers' own calls stay calls. The seconds were not measured on a quiet machine and are not given.

## 37. Whole program as fast as unit by unit (2026-11-22)

§35 found arm64's whole-program times 1.03 of its unit-by-unit ones, some programs much slower. Two causes, each
fixed:

- **The string, ascii, and shift expansions were missed.** The SSA expands a call of `string.length`,
  `string.get`, `string.set`, `ascii.char`, and a shift by a variable count inline, but recognized them only as members
  of an imported module. In a whole program the modules are the unit's own, and a call of a member goes through its
  closure and then its code's external, which the expansions never saw. They are now keyed on the external symbol, on
  both paths (`externalOperation` in `questlang/ssa/build/calls`).
- **A function that entered a `try` kept every stack slot** (ssa.md §4.1), though its handler needs only those that
  the blocks it reaches use. Inlining brings loops and allocations into such functions: count-graphs' `f_6`, with a
  `try` around its folder, kept the variables of an inlined `fold` loop in memory, and, as a whole program, the
  payload of an inlined `lists.cons` too, which it stored and loaded back around the allocation. Only the slots that
  a handler's blocks use are kept now; this helps unit by unit as well.

With both, whole program takes 0.977 of unit by unit's time, by geometric mean over all 46.

### 37.1. Inlining bounds tried and not kept

Inlining stops when a unit has grown by three quarters of its size or by 1000, whichever is more (ir.md §8.6). Units
compiled alone each get at least 1000, which a small one, a program's main or a support module, spends on its few hot
calls; a whole program gets 1000 for all of them. Before the second fix, other bounds looked better as a whole
program; after it, none is:

- **A bound per function**, three quarters of each body's size or 200, instead of the unit's: unit by unit 1.029 of
  the time (string-concat 1.45, md5 1.22, matrix-multiply 1.17), since a small unit's one hot function no longer had
  the unit's 1000 to spend; as a whole program, 0.996. Both bounds at once: 0.983 as a whole program, but zebra 1.13.
- **The unit's minimum, 1000 for each of its modules and main program**: 0.985 as a whole program with the first fix
  alone (simple 0.86, logic 0.93). But all of it could be spent in one function: the `arm64_select` test's main grew
  from 6,300 lines of SSA to 99,000, and the test took 56 s to build and run, from 8 s.
- **A bound for each module and the main program**, three quarters of that part's size or 1000, each spending only
  its own, as it would compiled alone: with both fixes, 1.010 of the time of the unit's one bound as a whole program,
  simple 1.085 and vliw 1.04 at their best of three runs, ratio-regions 0.98 the only one faster.

### 37.2. How they were taken

`run.py time --clean --scale 0.25 --backend arm64`, one run each, unit by unit and with `--whole-program`, each run
taking the lock and waiting for the load to stay under 5 for 180 s. The first fix and the bounds were timed at
`e5f9af04` with the first fix, the bounds chosen by a temporary `QUEST_INLINE` setting; the second against
`dd59b84c`, without the first; both together, and the last bound against them, at `87f06c9c` (and again for the
programs it slowed by more than 5%, alternating with `87f06c9c`, twice). The same unit-by-unit code timed 1.024 of
its earlier times in the last session.

### 37.3. Programs

Seconds; "unit" is unit by unit, "whole" whole program.

| Benchmark | §35 unit | §35 whole | first fix, whole | before the second, unit | after, unit | before the second, whole | after, whole | both, unit | both, whole |
|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| checksum | 13.33 | 29.04 | 13.81 | 13.54 | 13.36 | 29.12 | 29.06 | 13.59 | 13.57 |
| string-concat | 2.42 | 4.28 | 2.45 | 2.54 | 2.50 | 4.32 | 4.33 | 2.64 | 2.51 |
| md5 | 14.82 | 19.10 | 15.33 | 14.91 | 14.89 | 19.17 | 19.15 | 15.08 | 15.04 |
| mpuz | 7.06 | 8.11 | 7.30 | 6.97 | 7.06 | 8.11 | 8.15 | 7.07 | 7.22 |
| count-graphs | 9.35 | 11.09 | 11.39 | 9.58 | 8.95 | 11.33 | 9.05 | 9.30 | 9.14 |
| vliw | 5.51 | 5.94 | 5.97 | 5.55 | 5.18 | 6.06 | 5.03 | 5.39 | 5.08 |
| simple | 7.94 | 7.48 | 7.52 | 8.00 | 7.92 | 7.52 | 7.40 | 8.12 | 7.62 |
| logic | 8.76 | 8.55 | 8.88 | 8.95 | 8.80 | 8.59 | 8.54 | 9.00 | 8.81 |

Over all 46, by geometric mean: the first fix's whole-program times are 1.007 of unit by unit's. The second takes
0.988 of the time unit by unit (count-graphs 0.93, vliw 0.93, barnes-hut 0.94, vector64-concat 0.93) and 0.987 as a
whole program (count-graphs 0.80, vliw 0.83). With both, whole program takes 0.977 of unit by unit's time, no program
more than 1.06 (DLXSimulator; boyer 1.04), and is faster for ratio-regions (0.67), peek (0.75), and zebra (0.76), for
the inlining across modules that units cannot do.

## 38. The median programs against MLton, by counts (2026-11-23)

The middle of the suite runs at about 1.5 times MLton's time through arm64 and 1.2 through ssac (§35.3, medians;
the geometric means are pulled up by a few programs far out). Eight programs near the median were taken apart by
counts, which a loaded machine barely changes, rather than by time: tyan, nucleic, logic, fft, matrix-multiply,
mandelbrot, mpuz, and lexgen.

### 38.1. How they were taken

At `7ab07bdc`, each program built as a whole program by `tools/perf/variants.py --backends ssac,arm64` and by MLton
20241230 (`run.py`'s build, its C code generator through clang), run at §35's count (the suite's over 4):

- **Instructions retired and cycles,** from `/usr/bin/time -l`, which counts the process's own.
- **Allocation and the collector's time,** from `QUEST_GC_STATS=1` and MLton's `@MLton gc-summary --`.
- **Where the instructions are:** `tools/perf/profile.py` for the hot functions and their hottest instructions (MLton's
  code is a few `Chunk_N` functions, its loops found by their addresses), then each hot loop's instructions per
  iteration read from the listings of all three, and checked against the totals.

### 38.2. The counts

| Benchmark | MLton (G instructions) | ssac / MLton | arm64 / MLton | arm64 / ssac | Allocated, Quest / MLton | Hot code |
|---|--:|--:|--:|--:|--:|---|
| tyan | 54.6 | 1.12 | 1.42 | 1.27 | 0.85 | `M.compare` on `int list`s, `P.plus` |
| nucleic | 33.6 | 1.92 | 2.39 | 1.25 | 1.35 | `tfoCombine`, `tfoApply` |
| logic | 71.0 | 1.39 | 1.84 | 1.32 | 1.55 | `oc`, `unify1`, `deref` |
| fft | 17.9 | 1.19 | 2.10 | 1.76 | 0.95 | the radix-4 butterfly |
| matrix-multiply | 48.4 | 1.99 | 3.73 | 1.87 | 0.95 | `dot`'s inner loop |
| mandelbrot | 27.3 | 1.30 | 1.66 | 1.28 | none | the iteration of one point |
| mpuz | 60.3 | 0.94 | 1.67 | 1.77 | none | `assign`'s loops |
| lexgen | 43.5 | 1.79 | 1.95 | 1.09 | 1.34 | `Dict` lookups on string keys |

Quest's collector paused for less time than MLton's spent collecting in every one (logic 1.4 s against 2.1 s, tyan
0.08 against 1.1), so collection is not the gap; allocating is. Quest's code runs at a higher rate (instructions
per cycle) than MLton's, so its time ratios are smaller than its instruction ratios.

Instructions per iteration of the hottest loops:

| Loop | MLton | ssac | arm64 |
|---|--:|--:|--:|
| mandelbrot, one step of a point | 13 | | 35 |
| matrix-multiply, `dot` | 8 | 16 | 30 |
| fft, one butterfly | 77 | 110 | 228 |
| nucleic, `tfoCombine` (a call) | 84 | 268 | 287 |
| tyan, `M.compare`, an element | 10 | 25 | 36 |
| logic, a `deref` step | 12 | 16 | 29 |
| mpuz, its skip loop | 7 | 10 | 18 |
| lexgen, a `Dict` key compared | 38 | 72 | 80 |

### 38.3. Where the instructions go

None of it is a single missing pass. In order of how much of the eight it explains:

1. **A NaN check after every real operation** (a language rule: `Real` arithmetic raises `real.error` on a NaN
   result, arm64.md §3). `fcmp d,d` and `b.vs` after each `++`, `--`, `**`, `//`: 126 of `tfoCombine`'s 203
   instructions over MLton's, 48 of fft's butterfly, 16 of mandelbrot's 22, 4 of matrix-multiply's 22. A NaN
   propagates through all four operations, so a check where a value is observed (a comparison, a store, an argument,
   a return, a conversion) would raise for the same programs, later and at another site: `tfoCombine`'s 63 checks
   would be 12.
2. **The allocation fast path,** about 22 instructions through ssac and 30 through arm64 against MLton's 3 to 8
   (`quest_gc_bump` and `quest_gc_note_start`, runtime/quest_gc.h; `ssa/passes/allocations`). It reads the cursor,
   the limit, and the collector's flags as globals (arm64: an `adrp` and `add` for each, every time), tests the limit
   and the flags with `cset`, `cset`, `orr`, `cbnz`, and sets the object's bit in the start bitmap by a
   read-modify-write of a byte (11 to 13 instructions). MLton keeps its frontier in a register and its limit a load
   away. About 550 M of logic's 860 M (ssac) per iteration, 43 of `tfoCombine`'s instructions (MLton returns the
   tuple flattened, allocating nothing), and about 23 per term of tyan's `plus`.
3. **Checks that dominating ones make redundant are kept,** with the loads after them. Every array access checks
   for a null array and its bounds (`elementAddress`, `ssa/build/aggregates`); a check ends a block, and value
   numbering removes repeated comparisons only within a block and repeated loads only up to a branch. fft's
   butterfly makes 24 null checks and 24 bounds checks for its 8 elements, and loads 16 where it reads 8: 64 of its
   228 instructions on arm64 (clang removes them in ssac). With no loop-invariant motion and no strength reduction,
   matrix-multiply reloads its array's length, checks it for null twice, and multiplies out `r * cols + i` on every
   step (9 of its 30); mpuz reloads a string's length, data, and null checks on every character.
4. **Tests for proxies** (data representation). `lists.T(Int)`, logic's `Term`, and the like may hold a proxy
   (`mayBeProxied`, `repr/layout`; runtime-design.md §2.3), so each tag, payload, or field read is preceded by
   `tbnz wN, #0` and a cold call: 8 of the 25 instructions per element of tyan's compare through ssac, 5 to 8 per
   step of logic's walks, 5 in mpuz's skip loop, about a tenth of lexgen's gap. None of these programs makes a proxy
   of those types; the sites that could are in shared library code. A whole program could prove that none is made.
5. **Small operations made as runtime calls.** lexgen's keys are strings: `stringOp.precedes` is
   `quest_string_precedes` (a frame, a null check, and a `memcmp` call, where the strings differ at their first
   byte 90% of the time), reached through a `Dict`'s `leq` closure, about 45% of lexgen's gap; and `conv.int` is
   `snprintf` (`quest_conv_int`, runtime/quest_stdlib.c), about 500 instructions a call against a digit loop's 25, a
   further 23%. logic's `quest_string_equal` is a call MLton makes `cmp` and `b.eq`. `real.int` is a call
   (`quest_real_from_int`), as MLton's `WordS32_rndToReal64` is: no gap there.
6. **Representation's size.** logic allocates 1.55 times MLton's bytes for the same objects: an option carries its
   tag in a word of its own, where MLton's is in the header, and every case is as large as the largest (a `Term`
   `ref` is 32 bytes against 16). A cons cell is three words and `nil` an object in the heap, where MLton's cell is
   two and its nil an immediate: 4 instructions per element of tyan's walks. mpuz's `(v, ref false)` is two objects
   where MLton flattens it into one.
7. **The arm64 code generator,** 1.09 to 1.87 of ssac's instructions: a load into a scratch register and then a
   move; a real element loaded as an integer word and moved with `fmov` (and stored likewise), and the `+8` of an
   array's data not folded into the address (48 of fft's butterfly); constants made again in the loop (mandelbrot's
   4.0, mpuz's 10); a closure argument nothing reads passed on a back edge; a loop not rotated; the common path of a
   proxy test laid out of line; and a value live only across a cold call stored and reloaded on the hot path.

In Quest's favour, MLton checks `Int` arithmetic for overflow (7 of fft's 77, 4 of mpuz's 13) and Quest does not,
which is why ssac retires fewer instructions than MLton on mpuz; and MLton's copying collector takes a sixth to a
quarter of its samples in tyan and logic.

### 38.4. What the cheapest changes would remove

Estimated from the counts, not measured:

| Change | Where | Removes |
|---|---|---|
| `conv.int` by a digit loop | runtime | about 1.1 G of lexgen's 10.6 G (arm64), measured by interposing `snprintf` |
| `stringOp.precedes` and `equal` inline, calling the runtime past the first word | `externalOperation`, `ssa/build/calls` | about 40 of each of lexgen's 59 M compares |
| A check removed when an identical one dominates it, and the loads after | value numbering, across blocks | 64 of fft's 228; part of matrix-multiply's and mpuz's |
| NaN checks only where a value is observed | the SSA builder | 102 of `tfoCombine`'s 287, 32 of fft's 228 |
| No proxy tests for a type no proxy of which is made | whole program, `ir/represent` | every proxy test in tyan, logic, mpuz, lexgen |
| The allocation state in one place, the flags folded into the limit, the start bit cheaper | runtime and `ssa/passes/allocations` | about 25 instructions an object |
| A real element loaded and stored as a real, the data offset folded | arm64 instruction selection | 48 of fft's 228, 4 of matrix-multiply's 30 |

The NaN rule and the start bitmap are design choices (the bitmap is how the collector checks an ambiguous word and
resolves an interior pointer, collector.md §3.1); the others change no behavior.

## 39. One-block large objects from the free list (2026-11-23)

An object of 8 to 32 KB is large (collector.md §3.1) and takes a run of one block, which `quest_gc_take_run` found by
scanning the block table from its start for the first free block, every time: linear in the heap's blocks for each
such allocation. The code generator's per-function tables are such objects and grow with the function, so a build
whose functions grow (one inlining library modules into its units, §43) spent 65% of its
samples in that scan, compiling `questlang/wasm/codegen.mod.quest` alone in 947 G instructions where its functions
inlined nothing took 77 G. A one-block run is now the free list's next block, as a small block's is; longer runs
still take the first fit.

The driver at `184fac25`, built by stage 2 twice, linked with the old runtime and with the new, each building the
fixed tree of §36 (`dbd1768a`) separately in one process (`-j 1`), three runs each, alternating; both wrote the same
assembly for every unit. Instructions retired (`/usr/bin/time -l`); the seconds, on a busy machine, are left out:

| Runtime | Instructions retired | Peak memory |
|---|---:|---:|
| Old | 513.2 to 514.0 G | 4.89 to 4.97 GB |
| One-block runs from the free list | 473.8 to 477.9 G | 4.21 to 4.98 GB |

7.4 percent fewer instructions. The build with the library modules inlined into its units fell from 2,732 G to
1,442 G (by an experimental stage 1).

## 40. The median programs' first fixes, by counts (2026-11-23)

The first part of the plan for §38's findings (what it did not make is in optimization-experiments.md), and one item of
its second, each measured by instructions retired (`tools/perf/counts.py`, profiling.md §3.1) against the baseline at
`73bb9e45`, whole programs at a thirty-second of the suite's counts. The counts are in
`benchmarks/mlton/baselines/2026-11-23/`: `counts-73bb9e45` before, `counts-5e9365cc` after, both named by commits
before the steps were rebased onto `6921cbe2` (the commits below are the rebased ones). Timed in §41.

| Step | What | Commit |
|---|---|---|
| 1 | `conv.int` in Quest, not `snprintf` (ABI 90) | `01710327` |
| 2 | `string.precedes` compares its first 16 bytes in a loop | `330c83e6` |
| 3 | a branch that a dominating branch on the same comparison decides is a jump (`ssa/passes/conditions`) | `ba22db96` |
| 4 | a NaN check that a later one covers goes, its site kept by a replay (`ssa/passes/nanChecks`) | `1ad39002` |
| 6a | allocation's inline test is the limit alone, its start bit one global | `4651830c` |
| 7 | a Real array element is loaded and stored as a real | `31aa2e79` |
| 13, 16 in part | arm64: a proxy's slow path is cold, and a join takes its hot predecessor's register | `883a870d` |

Instructions retired, against MLton's at the baseline and now, and now against the baseline:

| Benchmark | ssac / MLton, before | after | ssac, after / before | arm64 / MLton, before | after | arm64, after / before |
|---|--:|--:|--:|--:|--:|--:|
| tyan | 1.12 | 1.04 | 0.925 | 1.42 | 1.22 | 0.863 |
| nucleic | 1.92 | 1.47 | 0.763 | 2.39 | 1.87 | 0.784 |
| logic | 1.34 | 1.19 | 0.887 | 1.84 | 1.56 | 0.849 |
| fft | 1.18 | 1.09 | 0.913 | 2.08 | 1.41 | 0.673 |
| matrix-multiply | 1.99 | 1.74 | 0.876 | 3.72 | 3.23 | 0.867 |
| mandelbrot | 1.30 | 1.29 | 0.994 | 1.66 | 1.57 | 0.947 |
| mpuz | 0.94 | 0.94 | 1.000 | 1.67 | 1.54 | 0.924 |
| lexgen | 1.79 | 1.38 | 0.773 | 1.94 | 1.49 | 0.771 |
| checksum | 4.78 | 4.78 | 1.000 | 8.56 | 7.96 | 0.930 |
| zern | 1.20 | 1.15 | 0.963 | 1.68 | 1.46 | 0.876 |
| wc-input1 | 3.77 | 3.78 | 1.000 | 4.14 | 4.15 | 1.000 |

What each step did, in the programs it was aimed at (from each step's commit, against the step before):

- **Step 1:** lexgen 0.84 through ssac and 0.86 through arm64. A first Quest version, dividing twice a digit, retired
  613 instructions a call against `snprintf`'s 994 and an allocation's 224.
- **Step 2:** lexgen a further 0.94 and 0.96. Its keys all begin with a space, so they differ at the second byte.
- **Step 3:** through arm64, fft 0.81, matrix-multiply 0.97, mpuz 0.97; ssac unchanged, since clang removed the checks.
- **Step 4:** nucleic 0.82 and 0.86, matrix-multiply 0.88 and 0.93, zern 0.96 and 0.94, fft through arm64 0.93 more.
- **Step 6a:** logic 0.89 and 0.90, tyan 0.92, nucleic 0.93 more.
- **Step 7:** through arm64, fft 0.90, matrix-multiply 0.93, zern 0.94.
- **Steps 13 and 16, in part:** through arm64, tyan 0.93, logic 0.95, mpuz 0.95, lexgen 0.96.

Tried and not kept:

- **`string.precedes` expanded inline in the SSA,** deciding by the first byte and calling the runtime past it: lexgen
  took 1.09 of its instructions, since its keys' first bytes are always equal.
- **`string.equal` expanded inline** as a test for the same string: logic 0.994 through ssac and 0.997 through arm64,
  under the plan's 1%.
- **The entry's parameters that nothing reads** (a loop's static closure) left out of block 0 on arm64, so that a
  self tail call moves nothing into them: tyan and logic 0.995.

Measured for a decision (optimization-experiments.md §2.1 and §3.1): with no proxy tests at all (a build in which
nothing may be a proxy, unsound but exact for these programs, which make none), tyan retired 0.74 of the baseline's
instructions through ssac and 0.73 through arm64, logic 0.83 and 0.80, mpuz 0.83 and 0.76. Proxy tests are the largest
item left for code that walks lists and trees; optimization-experiments.md has two designs for removing them.

checksum and wc-input1 retire 4 to 8 times MLton's instructions but take 1.2 to 1.35 times its time (§35.3): their
extra instructions are cheap ones, and none of these steps was aimed at them.

## 41. The median programs' first fixes, timed (2026-11-23)

§40's steps, timed twice: at `f7f14565`, as pushed, and at `69f83386`, with two fixes for regressions the first timing
found. Each regression's commit was found by timing the two programs at each of §40's commits, five runs each.

| Commit | What |
|---|---|
| `82cc5e55` | nanChecks' replay stops before the last check's block, so it keeps no value live that only that block reads |
| `69f83386` | the runtime's cache of function starts, for a raise's frames, has two ways a set, indexed by offset |

- **matrix-multiply took 1.31 times as long after step 4** (`1ad39002`), though it retired 0.93 of the instructions:
  7.2 s before, 9.45 s after, through arm64. The replay read the dot loop's running sum, so the sum stayed live past
  the next one, and arm64 computed the next in another register and moved it back: an `fmov` on the chain of `fadd`s
  that bounds the loop. With the replay stopping before the last check (when every earlier check passes, the last is
  the one that failed), it takes 6.3 s.
- **zebra took twice as long in some runs:** 25.4 s rather than 12.8, in two runs of ten at `f7f14565` and in one of
  five at `883a870d` (79 billion cycles rather than 40). Its search raises often, and a raise that a handler might
  catch walks the stack's frames, looking up each return address's function in a cache. The cache had one way a set
  and was indexed by the address itself, so which return addresses shared a slot moved with the address space's random
  slide; when two that every raise walks shared one, each raise called `dladdr` for both. §40's code changes made such
  a collision likelier in zebra without causing it. Indexed by the offset from the runtime's code, with two ways, zebra
  takes 12.6 to 12.8 s in each of fifteen runs.

### 41.1. How they were taken

`run.py time --scale 0.25`, one run each: with `--clean` and `--mlton` (arm64), then `--backend ssac`, then
`--whole-program`, in a separate worktree at each commit, each run waiting for the load to stay under 5 for 180 s.
MLton's times in the two differ by 0.1% (geometric mean). The times are in
`benchmarks/mlton/baselines/2026-11-23/`: `mlton-{f7f14565,69f83386}.jsonl` and
`quest-{arm64,ssac,arm64-whole}-{f7f14565,69f83386}.jsonl`.

### 41.2. Programs

Geometric mean of time over MLton's, over all 46 and over §40's eleven programs:

| System | §35 (`7dfe1ddb`) | `f7f14565` | `69f83386` | Eleven, §35 | `f7f14565` | `69f83386` |
|---|--:|--:|--:|--:|--:|--:|
| ssac | 1.25 | **1.21** | **1.21** | 1.16 | 1.11 | 1.10 |
| arm64 | 1.79 | **1.71** | **1.68** | 1.37 | 1.31 | 1.25 |
| arm64, whole program | 1.85 | **1.68** | **1.64** | 1.49 | 1.33 | 1.26 |

Against §35, program by program, `69f83386` takes 0.97 of the time through ssac, 0.94 through arm64, and 0.89 whole
program (some of it from the work on main between them: §37's, for whole program). Against `f7f14565`, 1.01, 0.98, and
0.97: matrix-multiply 0.66 and 0.64 through arm64 and whole program, tensor 0.92 and 0.89 (its inner loop sums products,
as matrix-multiply's does), and zebra 0.51 through arm64 and 0.87 through ssac. The other programs that moved by 7% or
more are ones neither fix touches, likely noise: even-odd 1.10 through arm64 (2.1 s), wc-input1 1.09 whole program, and
imp-for 1.28 through ssac (0.26 s).

### 41.3. Each program

§40's eleven and zebra, time over MLton's:

| Benchmark | ssac, §35 | `f7f14565` | `69f83386` | arm64, §35 | `f7f14565` | `69f83386` | whole, §35 | `f7f14565` | `69f83386` |
|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| tyan | 1.13 | 1.08 | 1.09 | 1.24 | 1.14 | 1.14 | 1.19 | 1.12 | 1.18 |
| nucleic | 1.16 | 0.96 | 0.98 | 1.27 | 1.05 | 1.06 | 1.27 | 1.07 | 1.03 |
| logic | 1.25 | 1.24 | 1.23 | 1.30 | 1.23 | 1.23 | 1.27 | 1.24 | 1.21 |
| fft | 1.18 | 1.12 | 1.12 | 1.32 | 1.17 | 1.16 | 1.34 | 1.17 | 1.16 |
| matrix-multiply | 1.12 | 1.13 | 1.07 | 1.42 | 1.85 | 1.15 | 1.43 | 1.93 | 1.16 |
| mandelbrot | 1.52 | 1.53 | 1.52 | 1.55 | 1.60 | 1.63 | 1.59 | 1.65 | 1.61 |
| mpuz | 1.02 | 1.02 | 1.03 | 1.58 | 1.56 | 1.55 | 1.81 | 1.62 | 1.54 |
| lexgen | 1.69 | 1.40 | 1.38 | 1.67 | 1.37 | 1.37 | 1.67 | 1.45 | 1.38 |
| checksum | 0.85 | 0.83 | 0.84 | 1.35 | 1.25 | 1.25 | 2.95 | 1.29 | 1.26 |
| zern | 0.91 | 0.86 | 0.85 | 1.26 | 1.13 | 1.12 | 1.26 | 1.14 | 1.11 |
| wc-input1 | 1.22 | 1.23 | 1.22 | 1.22 | 1.22 | 1.22 | 1.21 | 1.25 | 1.36 |
| zebra | 5.03 | 5.94 | 5.18 | 4.96 | 9.03 | 4.67 | 3.81 | 3.62 | 3.58 |

- **The counts' gains held as times** for nucleic, fft, lexgen, zern, and tyan (0.82 to 0.92 of §35's through arm64);
  logic's and mpuz's were smaller in time than in counts (0.95 and 0.98).
- **mandelbrot is 5% slower than at §35 through arm64,** though it retires 0.95 of the baseline's instructions (§40).
  It was not taken apart.


## 42. Conversions written as Quest writes them, and loops in recursive form (2026-11-23)

Two changes to the conversions (`benchmarks/mlton/README.md`, "How the programs are converted"), and a measure of
what the compiler leaves when loops are written as recursion. Whole programs at a thirty-second of the suite's
counts, instructions retired (`tools/perf/counts.py`) at `06247d4f`, each program against itself before the change.

### 42.1. A ref of the owner's own as a `var` field

SML's only mutable field is a `ref`, so a record or constructor that has one points to a separate cell. Where the cell
belongs to its owner alone, the conversions now have a `var` field instead: mpuz's letter values, logic's variables
(the `ref` case's payload is the variable, compared by identity), boyer's heads' properties, ratio-regions' queue
cells, and model-elimination's `saturated` flag.

| Benchmark | ssac, new / old | arm64, new / old | Bytes, new / old |
|---|--:|--:|--:|
| mpuz | 0.896 | 0.940 | none allocated |
| logic | 0.968 | 0.966 | 0.965 |
| boyer | 0.987 | 0.981 | 1.000 |
| ratio-regions | 0.986 | 0.984 | 0.984 |
| model-elimination | 1.002 | 1.001 | 1.000 |

model-elimination's flag is read once a search, so nothing changed. The comparisons with MLton in §38 to §41 are of the
old conversions; mpuz's and logic's ratios are now a few percent lower.

### 42.2. Cosmetic changes

md5's, psdes-random's, and DLXSimulator's constants are hexadecimal where the originals' are (extensions.md,
"Hexadecimal Integers", since 2026-11-01); psdes-random's tables and zern's array are array literals, life's `spaces`
a fold, raytrace's hash table a reversal, and hamlet's table state one tuple. All are within 0.2% of the old
instructions except zern, 0.981 through ssac and 0.966 through arm64: its array was filled by a function that took a
closure.

### 42.3. Loops in recursive form

The conversions keep the originals' recursive loops and higher-order `for`s: compiling them well is the compiler's
work. To measure what it leaves, six programs whose time is in such loops were rewritten by hand (kept out of the
suite) with Quest's `for` and `while` over `var`s, or with the recursion kept but its state passed as parameters:

| Benchmark | Variant | ssac / original | arm64 / original |
|---|---|--:|--:|
| imp-for | `forLoop` a `while` over a `var` | 0.999 | 1.000 |
| imp-for | and the seven nested calls `for` loops | 1.015 | 0.923 |
| psdes-random | `natFold` a `for` over two `var`s | 0.985 | 0.973 |
| mandelbrot | recursion kept, the sum a parameter, not a module cell | 0.908 | 0.900 |
| mandelbrot | `for` and `while` loops, the sum a local `var` | 0.877 | 1.254 |
| simple | `forRange` a `while` | 0.996 | 0.989 |
| fft | its four loops `while` and `for` | 1.005 | 0.998 |
| tensor | its four folds `for` loops, one index stepping | 0.968 | 0.973 |

Contification and the inliner (ir.md §8.6) already make these loops what the hand-written ones are: none allocates,
and most variants are within 3%. What is left:

- **A module cell updated in a loop:** mandelbrot adds each point's count to `sumIterations.n`, a load and a store
  each pass of the middle loop. Passing the sum as a parameter saves 10% on both backends. A cell that the loop's code
  neither calls out from nor reads through another name can be kept in a register across the loop, stored once after
  it.
- **Indices that step together:** tensor's folds pass two or three indices that each step by one; a single one, the
  others an offset from it, saves 3%.
- **arm64 and a `while` on a flag:** mandelbrot's inner loop as a `while` on a `var` flag retires 1.25 times the
  recursive version's instructions through arm64, though 0.88 through ssac. Not taken apart; likely moves on the back
  edge (optimization-experiments.md §7). Not a cost of the recursive form, which the suite uses, but of Quest's own
  loops.
- **imp-for through arm64** retires 324 times ssac's instructions in all three forms, about 5 an innermost pass: clang
  computes the nest's result without the loops, as it does fib's (§2.3). Not a cost of the form either.

## 43. Library modules inlined into their importers (2026-11-23)

A separately compiled unit copies the small functions of `util/maybe`, `util/iter`, and `collections/vector` from
their sources, for its inliner and specializer (ir.md §8.6). Counts are instructions retired (`/usr/bin/time -l`), in
one process (`-j 1`, arm64), which load does not change; the seconds are from a machine other sessions were using.

**The build's cost and the compiler's gain.** Stage 2 building the driver with no inlined modules
(`--no-inline-library`) and by default, then each of those two compilers building the same tree with no inlined
modules, three runs:

| | No inlined modules | Default |
|---|---:|---:|
| Building the driver | 433.9 G | 577.3 G (1.33×) |
| Seconds | 66 | 82 |
| Peak memory | 4.1 GB | 5.6 GB |
| `__TEXT` | 10.8 MB | 12.0 MB |
| The compiler built, building the tree | 452.4, 452.6, 481.6 G | 434.2, 436.6, 436.9 G |

3.5% fewer by the medians. A compiler's count varies by 4%, sometimes 8%, with its addresses, and an earlier pair of
three runs each gave 514 G and 477 G, 7% fewer. The two compilers write the same assembly, objects, and manifests for
the tree's 216 units.

**Each module's share** (2026-11-24, `--no-inline-library` with `--inline-module` for each module named):

| Inlined | Building the driver | Peak memory | `__TEXT` | The compiler built, three runs |
|---|---:|---:|---:|---:|
| none | 433 G | 4.2 GB | 10.8 MB | 452, 453, 455 G |
| `util/iter` | 441 G (1.02×) | 4.6 GB | 10.8 MB | 453, 455, 483 G |
| `collections/vector` | 495 G (1.14×) | 4.7 GB | 11.5 MB | 445, 446, 447 G |
| `util/maybe` | 536 G (1.24×) | 9.6 GB | 11.4 MB | 444, 445, 447 G |
| `util/iter`, `collections/vector` | 530 G (1.22×) | 5.1 GB | 11.5 MB | 444, 445, 446 G |
| all three | 577 G (1.33×) | 5.5 GB | 12.0 MB | 436, 437, 468 G |

`util/iter` costs little and the compiler hardly uses it; its gain is the pipelines' below. `util/maybe` and
`collections/vector` each give the compiler about 2%. `util/maybe` has no benchmark of its own and is kept because
programs otherwise write their own equivalents of it to avoid the calls. Its 9.6 GB alone, more than all three
together, is one run and not explained.

**Rules that were tried in place of the bounds** (2026-11-24, not kept; each with no bound and a declined call sent
back to the compiled module): no change otherwise, 811 G, 14.0 GB, the compiler built 424 to 426 G; the growth
budget's base without the copies, with no floor, or charged by measured growth, 782 to 794 G and 424 to 427 G; an
allowance for copies of 5% to 20% of the unit's own code, 746 to 809 G, 439 to 445 G, and `benchmarks/iter`'s `map`
at 61; no polymorphic bonus for a copy, 665 G, 11.7 GB, 431 to 434 G, `benchmarks/iter` as the default's; copies
left unsimplified, 806 G, or 609 G without the bonus, with `map` at 15 and `filter` at 118. None costs less than the
bounds, and none gains more than 3% over them.

**The bound on what is copied** (`QUEST_INLINE`'s `copy`, one bound for every module; before the rebase onto
`f7f14565`, so its counts are a little higher). The build's cost grows with the bound, and most of the gain is in
the smallest functions:

| `copy` | Building the driver | Peak memory | `__TEXT` | The compiler built, median of 3 |
|---|---:|---:|---:|---:|
| no inlined modules | 456 G | 4.4 GB | 11.4 MB | 514 G |
| 0 (sources loaded, nothing copied) | 510 G (1.12×) | 5.0 GB | 11.4 MB | |
| 5 | 545 G (1.19×) | 4.9 GB | 12.3 MB | 510 G |
| 15 | 592 G (1.30×) | 6.2 GB | 12.9 MB | 477 G |
| 30 | 652 G (1.43×) | 9.3 GB | 13.5 MB | 473 G |
| 60 | 833 G (1.83×) | 13.2 GB | 15.4 MB | 466 G |
| none | 840 G (1.84×) | 14.2 GB | 15.4 MB | 463 G |

So a function of data alone is bounded at 15, which leaves `vector.append` (46) a call.

**`benchmarks/iter`,** instructions per element, each build made clean. `util/iter`'s stages are larger than 30, and
with them copied a separately compiled pipeline is a whole program's. So a function that takes or returns a
function, or a value that holds one, has the inliner's own bound for a call with type arguments, 60 (`copyFun`),
which takes every function of `util/iter`; the default build costs the same as one with `util/iter` unbounded
(577.1 G against 577.3 G):

| Workload | No inlined modules | `copy` 15 | 30 | 60 | Default | Whole program |
|---|---:|---:|---:|---:|---:|---:|
| `map` | 83.1 | 29.1 | 15.1 | 9.1 | 9.1 | 9.1 |
| `filter` | 151.6 | 125.6 | 117.6 | 44.1 | 44.1 | 44.1 |
| `sumInt` | 140.1 | 125.1 | 117.1 | 44.1 | 44.1 | 44.1 |

**A first design, not kept,** made the unit's shapes see through the modules' abstract types where their layouts
agree, as a whole program's do. It gained the same and cost 3.4 times a build without copies (1,437 G with the
sources loaded and nothing copied, 1,808 G with no bound, against 491 G): 65% of that build's samples were in the
substitution through each type before its shape was taken. Now every shape stays opaque, and a copy's code meets the
unit's values through represent's conversions, which change no value where the layouts agree.


## 44. Loops in recursive form made loops in the SSA (2026-11-24)

Five changes, each measured by instructions retired (`tools/perf/counts.py`, profiling.md §3.1) against the commit
before it, whole programs at a thirty-second of the suite's counts, unit by unit through arm64 and ssac, on a loaded
machine (counts do not depend on load, though the counts of programs that allocate much, tailmerge's, vary by up to 4%
from run to run). Four are in `ssa/passes/loops` ([ssa.md](ssa.md) §4.1); what was considered and not made is in
[optimization-experiments.md](optimization-experiments.md) §5.5 to §5.7.

| Change | Commit |
|---|---|
| `real.int` an SSA conversion, `intToReal`, not a call | `5ec7c544` |
| A self tail call a loop; a module cell a register across it | `7eb661a9` |
| Invariants hoisted, loops rotated past invariant checks | `4b7b93ac` |
| Bounds checks that comparisons decide removed | `2f883f97` |
| Every testable loop rotated on arm64; Real constants before loops | `1ee88274` |

### 44.1. Each change

Each against the one before, as ssac and arm64 (one figure: arm64 alone); no program got worse by 1% at any step
(tailmerge's 1.05 at the bounds checks was noise: its binaries' code is the same, and two counts of each agree).

- **`real.int`** (in `calls.inlineExternal`, which every path to a runtime external reaches): mandelbrot 0.878 and
  0.925, zern 0.899 and 0.950, ray 0.957 and 0.988, fft 0.987 and 0.991.
- **Self tail calls and module cells:** mandelbrot 0.895 and 0.891 (its `sumIterations.n`, §42.3), DLXSimulator 0.987
  through ssac, ratio-regions 0.993 and 0.984.
- **Hoisting and rotation**, through arm64: matrix-multiply 0.840, fft 0.873, pidigits and vector-rev 0.879, vector32-
  and vector64-concat 0.886, smith-normal-form 0.899, tensor 0.938, mandelbrot 0.939, ray 0.943, zern 0.967,
  psdes-random 0.973; through ssac, whose clang hoisted most of it already, tensor 0.952, ratio-regions 0.969,
  flat-array 0.988. Rotation is full: the guard's checks enter the header's successor and the header becomes the
  bottom test, since a guard that entered the header again tested twice per entry (mpuz's loops over three to five
  characters took 1.026 of their arm64 instructions). Hoisting had been tried on 2026-11-03 and found almost nothing,
  since a loop's invariant loads sit behind its null and bounds checks; rotating first is what let them move.
- **Bounds checks.** A build with none at all (unsound) bounded the gain first: through arm64 0.75 to 0.88 of the
  instructions of a dozen programs, through ssac as little as 0.18 (clang vectorizes the vector programs' loops once
  the checks are gone). Made, through arm64: vector32- and vector64-concat 0.83, matrix-multiply 0.905,
  smith-normal-form 0.925, pidigits 0.949, checksum 0.950, tensor, psdes-random, and mpuz 0.96, zern 0.964,
  ratio-regions 0.968; through ssac, smith-normal-form 0.941, the vector programs 0.95.
- **Rotation on arm64 alone, and Real constants:** imp-for 0.769, fib, tak, and mandelbrot 0.87, vector32- and
  vector64-concat 0.90, string-concat 0.914, vector-rev 0.931, output1 0.957, smith-normal-form and wc-scanStream 0.96,
  fft 0.974, tensor 0.984 (0.992 of it from arm64's block layout no longer starting a chain at a block that one
  unplaced block alone goes to, a loop's bottom test). Through ssac nothing moved by 1%.

Found on the way: ssac printed a branch whose arm passes arguments as invalid C, which no pass had made before; a
terminator's arrays may be shared between blocks (two returns of one value), which the JIT's verifier caught; and the
pass, rebuilding its graph and loop bodies for every block, doubled the whole-program compile of `ssa_escape` (6.9 s
of processor time against 3.0) until each block got a cheap header test first (`3daeb07b`: 3.5 s). Left: the `fmov`s
on the back edge of mandelbrot's inner loop, which register assignment makes from a permuted pair.

### 44.2. Times

`run.py time --clean --scale 0.25`, one run each, before (`31dc2eac`, main just before the five changes) and after
(`3daeb07b`), each in a worktree of its own, each run waiting for the load to stay under 5 for 180 s. MLton's times are
§41's (`mlton-69f83386.jsonl`): nothing in the originals, their counts, or MLton has changed since. The times are in
`benchmarks/mlton/baselines/2026-11-24/`. Geometric means of time over MLton's, and of after over before:

| System | Before | After | After over before |
|---|--:|--:|--:|
| C | 1.68 | 1.70 | 1.009 |
| ssac | 1.20 | **1.18** | 0.985 |
| arm64 | 1.65 | **1.59** | 0.962 |
| arm64, whole program | 1.63 | **1.58** | 0.967 |

C does not run the SSA's passes, so its 1.009 is the runs' noise. Through arm64, faster by 5% or more: vector32- and
vector64-concat 0.71 and 0.72, mandelbrot 0.76, imp-for 0.79, vector-rev 0.83, mpuz 0.86, string-concat 0.87, zern
0.90, tak 0.91, ratio-regions 0.93, tensor, matrix-multiply, and fft 0.94, checksum and ray 0.95; through ssac,
mandelbrot 0.79, smith-normal-form 0.89, lexgen 0.90, ray 0.94. Slower: peek 1.22 and fib 1.18 through arm64 (1.18
and 1.20 whole program), with 0.99 and 0.87 of their instructions. output1's 1.06 and barnes-hut's 1.11 whole program
were not in their cycles (1.00 and 1.02), and are the runs' noise.

### 44.3. Fixed after timing

Each found by cycles against instructions (`/usr/bin/time -l`), which load barely changes, then by hand-edited assembly.

- **peek** (0.99 of the instructions, 1.20 of the cycles): the pass moved a symbol's `toVal` before `find`'s loop,
  which took a callee-saved register and moved the cell that `find` reloads after its call into one the callee does
  not restore; the reload then stalled (optimization-experiments.md §7). Such conversions are now rematerialized, as
  the constants they convert are.
- **fib** (0.87, 1.17): most of its calls enter its rotated loop, and arm64's layout let the guard fall through to the
  exit, so entering took a branch and a jump. The layout now prefers a block that enters a deeper loop
  ([arm64.md](arm64.md) §3.5).
- **tak**, which that made 1.13 of the cycles: most of its calls leave at once, and the exit then branched and jumped
  to a shared return. A jump to a block that only returns is now that return.

Against `3daeb07b`, all 46 at a thirty-second of the counts (`counts-3daeb07b.jsonl`, `counts-fixes.jsonl`): through
arm64, 0.998 of the instructions and 0.989 of the cycles, fib 0.781 of the cycles and peek 0.831; through ssac 1.000
and 0.997. No program retires 1% more but vliw (1.010, its cycles 1.003).

## 45. The ssac-built compiler against the arm64-built one (2026-11-25)

The compiler as ssac builds it and as arm64 builds it, last compared in §5.1 (2026-10-30), when the ssac-built one
took 1.23 to 1.44 times the C-built one's time and the arm64-built one 1.58 to 2.24. Since then only the arm64-built
and C-built compilers were compared (§21.2, §22).

At `0dafc16a`, each stage 2 (`./quest` with `QUEST_BACKEND` unset, then `ssac`, each copied out of its stage
directory) compiled the driver through arm64 from an empty build directory, the two alternating for three rounds,
first at `-j 1` and then at `-j 8`, under `tools/exclusive` after three minutes with the load below 5, by §22's
script (`benchmarks/mlton/baselines/2026-11-12/compiler-alternating.sh`). The output is
`benchmarks/mlton/baselines/2026-11-25/compiler-ssac-arm64-0dafc16a.txt`; the script sorts it, so the times below are
sorted, not paired by round.

| | arm64-built | ssac-built | arm64 / ssac |
|---|--:|--:|--:|
| `-j 1` wall | 78.34, 80.01, 82.47 s | 74.72, 75.34, 77.01 s | 1.05 (best), 1.06 (mean) |
| `-j 1` user | 71.69, 72.07, 74.22 s | 67.67, 68.38, 69.75 s | **1.06** (best and mean) |
| `-j 8` wall | 25.51, 25.82, 26.62 s | 23.95, 24.45, 25.14 s | 1.07 (best), 1.06 (mean) |
| `-j 8` user | 97.94, 99.86, 100.22 s | 92.39, 93.79, 95.65 s | 1.06 |

The ssac-built compiler takes 0.94 of the arm64-built one's time, about the gap §22 left between the arm64-built and
C-built ones (1.05). On the MLton suite the gap is wider: arm64's code takes about 1.4 times ssac's (§41.2, geometric
means over MLton's of 1.68 and 1.21). The compiler, which spends its time allocating, in hash maps, and in pattern
matching, likely gains less from clang's optimizations than the suite's loops do (not profiled). The load stayed below 5 through the `-j 1`
rounds and reached 17 by the end of the `-j 8` ones, mostly their own; every round put ssac ahead, and each
compiler's three rounds are within 5% of each other.


## 46. Null tests of new objects decided (2026-11-25)

The builder checks an array or a string for null at every access, and the conditions pass removed a check only where
an identical one dominated it. A build with no null checks at all (unsound) bounded what more could go: through arm64,
vector-rev 0.853 of its instructions, pidigits 0.940, tensor 0.952, zern 0.960, wc-scanStream 0.966, ratio-regions
0.968; 0.997 over the suite (`counts-no-null-checks.jsonl`). In vector-rev the check that stays is of the array that
`tabulate` is filling as it makes it: the loop's first check is of the source's index, which varies, so rotation
cannot move the null check out.

So the conditions pass decides a null test of a symbol's address or of a new object, from `quest_alloc`,
`quest_array_new`, or a runtime function that returns a string ([ssa.md](ssa.md) §4.1). Alone, that cost
matrix-multiply 5% through arm64 (as the build with no checks did): the loops pass moved an invariant load, such as an
array's length, only where a passed check showed its object not null, and the check was gone. A new object's load now
counts as safe there too.

Against `33e35430` (`counts-fixes.jsonl` of 2026-11-24, `counts-nonnull.jsonl`), whole programs at a thirty-second of
the counts, instructions retired:

| Program | arm64 | ssac |
|---|--:|--:|
| vector32-concat, vector64-concat | 0.884 | 0.25 |
| vector-rev | 0.852 | 0.742 |
| pidigits | 0.917 | 0.762 |
| smith-normal-form | 0.914 | 0.925 |
| psdes-random | 0.935 | 0.985 |
| checksum | 0.974 | 0.958 |
| The suite (geometric mean) | 0.984 | 0.927 |

No program retires 1% more. Through ssac, clang vectorizes the vector programs' loops once no check is left in them,
which is most of their 0.25. Cycles, taken on a loaded machine, follow: vector-rev 0.76 through arm64, the vector
programs 0.56 to 0.57 through ssac.

## 47. Where the arm64-built compiler's time goes against the ssac-built one's (2026-11-25)

§21.5's profile again, with the ssac-built compiler in the C-built one's place, at `dd931491` (§44's loops pass in,
§46's null tests not). Each stage 2 compiled the driver through arm64 at `-j 1` from an empty build directory, under
`tools/exclusive` after three minutes with the load below 5: three timed rounds alternating, then two sampled by
§21.5's copy of the sampler (every millisecond, a file for each process). The script, the timings, and the samples
by symbol are in `benchmarks/mlton/baselines/2026-11-25/` (`compiler-profile*`).

| | ssac-built | arm64-built | arm64 / ssac |
|---|--:|--:|--:|
| Wall | 79.82, 87.45, 84.16 s | 85.50, 89.08, 89.25 s | 1.05 (means) |
| User | 72.42, 76.77, 76.03 s | 78.11, 80.90, 80.95 s | **1.07** (means) |
| Maximum resident | 5.53, 5.57, 5.57 GB | 6.93, 7.08, 6.92 GB | **1.25** |
| Samples, two runs | 90,024 | 98,571 | 1.095 |
| Instructions in the binary | 1.83 million | 2.20 million | 1.20 |

The rounds were slower than §45's, for both compilers alike; the ratio is §45's. By where they fall (a function's
export and its body summed, since ssac names the body `qv_...` and arm64 the export a stub of it):

| | ssac-built | arm64-built | arm64 / ssac | Of the difference |
|---|--:|--:|--:|--:|
| Compiled Quest code | 46,100 | 52,942 | 1.148 | 80% |
| The runtime and the collector | 37,317 | 38,957 | 1.044 | 19% |
| System libraries | 6,607 | 6,672 | 1.010 | 1% |

- **`opcodeIndex` is not a table** (+1,138 samples, 13% of the difference: 1,682 against 544). §22's tables pass
  takes a switch whose arms jump with constants to one join, but the simplifier rewrites a join whose continuation
  only returns into a return in each arm (`straightened` in `ir/simplify`), so a function whose body is the switch
  reaches the SSA with 54 arms that each return. arm64 makes it a jump table and 54 blocks of a `mov` and an epilogue
  (288 instructions); clang made the returns a table of values (16 instructions). §22 measured it as a table, likely
  through an inlined `isOp`, where the switch is a value bound by a `let` and keeps its join; `isOp` calls it now.
  `tests/golden/ssa/language/option_switches.out` has its tables only in such `let`s.
- **The collector does more** (+1,640): the arm64-built compiler's heap is 1.25 times the ssac-built one's at its
  largest, and `quest_gc_alloc_slow` (+569), `quest_gc_mark_object` (+406), `quest_gc_mark_word` (+213), and
  `quest_gc_scan_object` (+156) follow. *Corrected in §48.1:* the heap's size is not the backend's. It is the
  collector's schedule, which differs between runs of one binary, and it moves the instruction counts by up to 3%.
- **The rest is spread thin.** No other name differs by more than 570 samples (functions of one name summed):
  `append` +461, `hash.string` +450 (84 instructions against 59), `equal` +430, `int` +328, `insert` +271 (696
  against 426), `unionWith` +244, `get` +226, `contains` +180. These are the hot functions §21.5 found 1.2 to 1.4 times
  as long, and what is left of them is the register allocator's (§22.3). A few are faster through arm64, where
  inlining differs: `intersection` −526.

## 48. The exception state made global (2026-11-25)

The runtime's handler chain and current exception were `_Thread_local`, though Quest has no threads (§3.5 tried plain
globals when the cost was 7% of knuth-bendix's samples, and kept the thread-locals). On macOS each use of a
thread-local calls its descriptor's accessor, `_tlv_get_addr`. That's one call per `try` entered, one per catch, and two
per raise, in the compiled code and in the runtime alike.

### 48.1. The larger heap of §47

§47's 1.25× heap is the collector's schedule, not the backend (§49.2, step 8).

- One ssac-built stage 2 peaked at 5.54 GB in one run and 6.98 GB in the next. Track B's baseline at f47a1c00 had
  §47's order reversed.
- Both compilers allocate the same 75.2 GB, in 11 full and about 450 minor collections, and keep the same live bytes
  where their schedules match.
- The schedule turns on wall-clock time. A full collection marks in slices only if the last one took at least 10 ms,
  and the first ones take 7–15 ms. A cycle lets the heap pass its target, so the collection points drift apart from
  there on.
- The schedule moves instruction counts too: 526.3 G in the 5.54 GB run, 543.8 G in the 6.98 GB one.

### 48.2. Where the time went

Before the change, by `tools/perf/profile.py` at 1/32 of the suite's counts:

| | `_tlv_get_addr`, arm64 | ssac | `quest_reraise`, arm64 |
|---|--:|--:|--:|
| knuth-bendix | 25.8% | 23.4% | 3.9% |
| boyer | 15.8% | 17.9% | 2.1% |
| model-elimination | 12.8% | | 1.8% |

A sampler that also records the link register puts about half of arm64's calls in `quest_reraise` and half in compiled
`try`s (`tryFindRec`, `rewriteWithLemmas`, `g`). The hot `try`s have calls in their bodies and catch raises from other
functions, so the plan's step 4 (no handler for a body that cannot raise, a raise in the same function as a jump)
would not have reached them.

### 48.3. The change

- The exception state is plain globals: the handler chain, the current exception, the fatal handler, the
  function-start cache, and os/code's caught exception.
- The SSA builder takes their addresses with `symbol`, so arm64 reaches them through the GOT. A `try` enters its
  handler in four instructions, with no call.
- The SSA's `threadLocal`, arm64's `tlvAddress` and its relocations, ssac's `extern __thread`, the JIT loader's
  thread-local relocations, and `os/code.threadLocalGetter` are deleted. Nothing else used them.
- ABI 92.
- `runtime/quest_runtime.h` says how the state would become thread-local again if Quest gains threads. The preferred way
  is a dedicated register holding the thread's state; a lookup per function is the fallback. Per use was the cost.

### 48.4. Results

Instructions, at 1/32 of the suite's counts, against f47a1c00:

| | ssac | arm64 |
|---|--:|--:|
| knuth-bendix | 0.882 | 0.878 |
| boyer | 0.915 | 0.919 |
| model-elimination | 0.931 | 0.941 |
| count-graphs | 0.932 | 0.944 |
| hamlet | 0.993 | 0.947 |
| flat-array | 0.949 | 0.855 |

- The geometric mean over all 46 programs and both backends is 0.990.
- The worst are tailfib at 1.008 and imp-for and ratio-regions at 1.006, none of which raises in its loop.

User time, best of three rounds, the binaries interleaved, at a load of about 5:

| | arm64 | ssac |
|---|--:|--:|
| knuth-bendix | 2.32 → 1.99 s (0.86) | 3.70 → 2.88 s (0.78) |
| boyer | 2.18 → 1.94 s (0.89) | 2.52 → 2.11 s (0.84) |
| model-elimination | 14.14 → 12.89 s (0.91) | 14.53 → 13.03 s (0.90) |

## 49. The performance tasks left open (2026-11-26)

Ten task-list entries, the eight performance tasks earlier sections named as left and the two §47's profile of the
compiler added, each analyzed first and made only if the analysis showed it worth it. Two sessions made them at once:
track A the SSA and arm64's code (steps 1, 2, 3, 5, 6, 7, 9), track B the IR, the heap, and the runtime (steps 4, 8,
10). The two were merged at `a14f3cdd` and timed against `f47a1c00`, the commit both started from. What was not made is
in [optimization-experiments.md](optimization-experiments.md); the task-list entries are gone.

### 49.1. Measuring

- **Counts, every step:** instructions retired and cycles, all 46 programs built unit by unit through ssac and arm64
  (`tools/perf/variants.py --separate --backends ssac,arm64`) and counted at a thirty-second of the suite's counts
  (`tools/perf/counts.py --tags ssac,arm64 --against`), against the step's parent commit. Counts need no quiet machine,
  but they move with the collector's schedule (§48.1), which turns on wall-clock time: a loaded machine collects at
  other points.
- **The compiler's counts:** stage 2 compiling hamlet, mlyacc, model-elimination, and raytrace (`-j 1`, `--backend
  arm64`, an empty build directory) with `QUEST_GC_NEVER=1`, under `/usr/bin/time -l`. Without the collector the
  counts repeat to 0.014%; with it, a binary's instructions vary by 3% between runs (§48.1).
- **The bar:** a change that saves under 1% of the instructions of every program it aims at, or of the compiler's, is
  not made.
- **Cycles with instructions:** a program whose cycles rise by 5% or more while its instructions fall is taken apart,
  since a register's choice alone can cost a fifth of a loop's time (optimization-experiments.md §7).
- **Times once, at the end:** `run.py time --clean --scale 0.25` through C, ssac, arm64, and arm64 whole program,
  before and after, under the lock.

### 49.2. The steps

| Step | Task | Result | Measured |
|---|---|---|---|
| 1 | Tables for switches whose arms return | made (`d3fd5cbc`) | `opcodeIndex` a range check and a load; the compiler 0.998 |
| 2 | An unproxy made inside a loop, hoisted | not made, under the bar | 41 invariant `unproxy`s in the suite's loops (optimization-experiments.md §5.10) |
| 3 | Loads reused across a join | made (`e6955914`) | wc-scanStream 0.966 through arm64; the compiler 0.993 |
| 4 | Fewer exception handlers entered | replaced: the exception state made global (§48) | knuth-bendix 0.86 of its time through arm64, boyer 0.89, model-elimination 0.91 |
| 5 | The small recursions on arm64 | made (`2f90e0e2`): a self tail call `tailJumps` leaves is a loop | even-odd 0.72 of its instructions through arm64 |
| 6 | arm64 against ssac on the bignum programs | made in part: a carry is `adds` and `cset hs`, the selects' chains merged, an element's shared address folded | smith-normal-form 0.913, pidigits 0.973 through arm64; the compiler 1.005 |
| 7 | Spills in very large inlined functions | analyzed: `preflowPush` has about ssac's spills, 2.86 times its moves | handed to step 9 |
| 8 | The arm64-built compiler's larger heap | analyzed: the collector's schedule, not the backend (§48.1) | nothing for step 9 |
| 9 | arm64's register allocator | made (`89145ee8`): a jump's arguments coalesced with its target's parameters | instructions 0.976, cycles 0.960 through arm64; the compiler 1.001 (arm64.md §3.8) |
| 10 | The collector's growth target | not made: memory down 10–23%, cycles up 3–11% | optimization-experiments.md §5.9 |

What is left of steps 6, 7, and 9 is spill placement (hashMap's `findIndex`, `tfoCombine`) and a bounds check clang
proves away, in optimization-experiments.md §6; even-odd's last instruction is clang's fold of two decrements (§7).

### 49.3. Counts

The merged tree against `f47a1c00`, at a thirty-second of the counts:

- **arm64:** 0.973 of the instructions by geometric mean; 19 programs more than 2% better, 2 more than 2% worse (fft
  1.045, output1 1.023). The most: even-odd 0.74, flat-array 0.86, knuth-bendix 0.88, smith-normal-form 0.89.
- **ssac:** 1.014 in the full run. The seven worst, counted again side by side at `f47a1c00`, origin/main before the
  merge, track B's tip, and the merged tree, were each within 0.994–1.005 of `f47a1c00`, so the full run's figure is
  the collector's schedule under load (§48.1), not code.
- **The compiler:** 160.19 G instructions against 160.58 G (0.998).

### 49.4. Times

`run.py time --clean --scale 0.25`, one run each, at a load under 5, the after times with Dropbox paused (a first run,
while Dropbox uploaded the build directories and another session built a stage, put even C 4% behind and was
discarded):

| | Over `f47a1c00` | Programs 2% better | 2% worse | Over MLton, before → after |
|---|--:|--:|--:|--:|
| arm64 | 0.966 | 26 | 2 | 1.555 → 1.502 |
| arm64 whole program | 0.988 | 12 | 9 | 1.518 → 1.501 |
| ssac | 0.994 | 6 | 7 | 1.142 → 1.136 |
| C | 1.010 | 3 | 22 | 1.655 → 1.672 |

MLton's times are 2026-11-23's (`69f83386`); the times are in `benchmarks/mlton/baselines/2026-11-25` (before) and
`2026-11-26` (after).

- **peek through arm64:** 1.18 of its time (91 s against 77 s; 1.14 whole program) with 0.99 of its instructions.
  It is optimization-experiments.md §7's reload stall again: step 9 moved `find`'s cell from `x20` to `x21`, and
  swapping the two by hand gives the cycles back. Coalescing was kept with it.
- **C:** only track B's change (the exception state's globals) reaches C's code. Most of the 22 are 2–4% worse,
  which one run does not tell from the machine; smith-normal-form, 1.16, was not taken apart.

## 50. Shared data laid out alike, and the code since 2026-11-26 (2026-11-28)

The array-views change (`6520271e`: data shared at two types passes as it is where its words agree,
c-representation.md §5.1) removes record views and tuple proxies where the two types are laid out alike. Few such
conversions are on the MLton programs' paths.

### 50.1. Times

`run.py time --clean --scale 0.25`, arm64, one run each, back to back, before (the release `8835d62b`, main without
the change but for its plan) and after (`6520271e`); the times are in `benchmarks/mlton/baselines/2026-11-28/`.
After over before is 0.983 by geometric mean, 11 programs 2% better, 6 worse, zern 0.60. Against §49's arm64 times
(`2026-11-26/quest-arm64-a14f3cdd.jsonl`), before is 1.050 (26 programs 2% worse, none better; zern 1.65,
string-concat 1.44) and after 1.033. The counts below show that, but for string-concat, these are the machine's.

### 50.2. Counts since §49

Every program at a thirty-second of the counts (`tools/perf/counts.py`), built by `run.py check` with each compiler:
`6d803784` (main's commit of §49's `a14f3cdd`, built from the `3ca8619a` release), the releases `3ca8619a`,
`5c2feec0`, `c1e63e6d`, `609e84ea`, and `8835d62b`, and `6520271e`. Releases before `609e84ea` built the
benchmarks' sources as of `c1e63e6d`, which repeat their interfaces' manifest definitions. The counts are in
`counts-6d803784-6520271e.jsonl`.

| Against `6d803784` | Instructions | Cycles |
|---|--:|--:|
| `3ca8619a` | 1.0002 | 0.9988 |
| `6520271e` | 1.0003 | 1.0086 |

No program's instructions move by 1% between any two of the seven, and the array-views change leaves every program's
within 0.5%. The 174 commits since §49 (the self-hosted review's refactoring, the operator kinds, the miscompilation
fixes, the manifest definitions) are neutral on these programs. Without string-concat, cycles are 1.000.

- **string-concat:** 1.48 of the cycles (0.75 G to 1.11 G) with the same instructions, from `c1e63e6d` on (not at
  `5c2feec0`). Its code is unchanged: the runtime grew by 0xb8 bytes (`quest_fun_signature_equivalent`, from the
  miscompilation fixes), which moved the program's code by 0xc0, and `sumCodes`'s ten-instruction loop, inlined into
  `main`, now straddles the 4 KB page boundary at `0x100023000`. Confirmed by moving it: `6520271e`'s build linked
  with 0 to 128 bytes of `nop`s before `main` (an extra object given to `quest compile`), 5.20 G instructions in
  each, two counts each:

  | Padding | The loop's 40 bytes | Cycles |
  |--:|---|--:|
  | 0 | `0x22fe4`–`0x2300b` | 1.13 G, 1.12 G |
  | 16 | `0x22ff4`–`0x2301b` | 1.13 G, 1.11 G |
  | 32 | `0x23004`–`0x2302b` | 0.76 G, 0.75 G |
  | 48 | `0x23014`–`0x2303b` | 0.77 G, 0.75 G |
  | 64 | `0x23024`–`0x2304b` | 0.75 G, 0.76 G |
  | 128 | `0x23064`–`0x2308b` | 0.76 G, 0.76 G |

  Only a loop that crosses the page is slow; one crossing a 128-byte or 64-byte boundary (128, 64) is not. The loop
  also tests the string for null and loads its length and data on every iteration, which hoisting would remove,
  and a small hot loop could be kept from straddling a page by aligning it.
- **zern:** the same instructions and cycles in every build; its 1.65 and 0.60 in §50.1 are the runs' noise.

## 51. Loads hoisted past a rotated loop's null test (2026-11-29)

A loop over a string's or array's elements tests the pointer for null in its header. Rotation copies that test into
the guard before the loop, but the loads of the length and data stayed in the loop, since nothing outside it showed
the pointer was not null. Now the guard's test, passed, marks the pointer not null, and rotation moves the loop's
safe invariant loads into the block after the guard (`hoisting.mod.quest`, `passed` and `moveSafeLoads`).

Every program at a thirty-second of the counts, against `6520271e` (§50.2), built by `run.py check`; the counts are in
`benchmarks/mlton/baselines/2026-11-29/counts-6520271e-hoist.jsonl`. Instructions are 0.9945 by geometric mean and
cycles 0.9867. Three programs move by more than 1%:

| Program | Instructions | Cycles |
|---|--:|--:|
| string-concat | 0.814 | 0.559 |
| mpuz | 0.975 | 0.988 |
| vliw | 0.990 | 0.999 |

string-concat's loop is now 8 instructions (32 bytes) with no load but its element's, 1.10 G cycles to 0.62 G: below
§50.2's 0.76 G for the loop away from the page boundary. That boundary still costs as much. Linked with `nop`s
before `main` as in §50.2, 4.23 G instructions in each:

| Padding | The loop's 32 bytes | Cycles |
|--:|---|--:|
| 0 to 128, by 16 | `0x23028`–`0x23047` to `0x230a8`–`0x230c7` | 0.62 G to 0.63 G |
| 4024 | `0x23fd8`–`0x23ff7` | 0.62 G |
| 4032 | `0x23fe8`–`0x24007` | 1.11 G |
| 4048 | `0x23ff8`–`0x24017` | 1.11 G |

The current layout is clear of the boundary, but any small hot loop that crosses a page runs at about 1.8 times
the cycles. Aligning such loops to their size (32 bytes here) would keep them from crossing it.

## 52. Functions in shared data: `Real` and `Ok` as words where a closure is called (2026-11-30)

Two steps of the functions-in-shared-data work, each counted by `tools/perf/counts.py` on every program, as built
by `run.py check`, against the step before.

### 52.1. A `Real` as its bits in a word (`c664391f`, ABI 97)

A call through a closure passes a `Real` as its bits in a general register and reads a `Real` result back from one;
a function or thunk that takes or returns a `Real` keeps its native signature, for direct calls, and has an entry,
`<code>_entry`, which its closures point to (c-representation.md §6.2). Against `158a4267`; the counts are in
`benchmarks/mlton/baselines/2026-11-30/counts-158a4267-reals.jsonl`. Instructions are 1.0009 by geometric mean
and cycles 1.0046. The programs that move by more than 1% (two or three runs each for the first three):

| Program | Instructions | Cycles |
|---|--:|--:|
| zern | 1.025 | 1.035–1.039 |
| simple | 1.0075 | 1.045–1.047 |
| raytrace | 1.008 | 1.00–1.02 |
| tailfib | 1.000 | 1.094 |
| vliw | 1.0005 | 1.020 |
| ratio-regions | 1.000 | 1.018 |

zern's cost is the entry's call and return on each of its 16.8 M calls of `unop`'s `f`. simple's is too large for
its 1 M `Real` calls through closures, and its profile shows different functions hot: placement, or what is
inlined. tailfib's, with no change in instructions, is placement. The step stays; the entries are to be replaced
by a closure entry that falls into the code, in arm64 and the JIT (tasklist.md).

### 52.2. An `Ok` result as `Q_OK_VAL`'s word (`9c4d47dc`, ABI 98)

Code a closure points to returns `Q_OK_VAL`'s word for an `Ok` (ssa.md §2.2, `result ok`). Against `b1a03273`
(§52.1's code); the counts are in `benchmarks/mlton/baselines/2026-11-30/counts-b1a03273-ok.jsonl`. Instructions
are 1.0008 by geometric mean and cycles 1.0024. The programs that move by more than 1% (the first four twice):

| Program | Instructions | Cycles |
|---|--:|--:|
| string-concat | 0.9994 | 1.77–1.80 |
| peek | 1.023 | 0.83 |
| tailfib | 1.000 | 0.81–0.84 |
| mpuz | 1.008 | 0.977–0.979 |
| barnes-hut | 1.000 | 1.013 |
| wc-input1 | 1.000 | 1.012 |

string-concat's loop runs at 1.11 G cycles, §51's figure for the loop across a page boundary: the code moved, and
its instructions did not. tailfib's and peek's cycles are placement too. peek's instructions are the change's: an
`Ok` function ending with a store's barrier made `quest_barrier` a tail call, and now calls it and returns
`Q_OK_VAL` (`quest_barrier` is 17% of peek's samples). A barrier that returned `Q_OK_VAL`'s word would make it a
tail call again.

## 53. `dynamic.extern` and `dynamic.intern` in C, before their move to Quest (2026-12-01)

The baseline for the move of compiled code's serializer into Quest ([dynamic.md](dynamic.md) §3.6), by
`benchmarks/dynamic/run.py` at `93bb0955`, the
C serializer after that plan's step 0. Instructions are the difference between a run that stops before a phase and one
that stops after it, for each object (N). **The seconds were taken at a load between 30 and 120 and are rough;** they
are to be taken again on a quiet machine. The C backend's numbers are within 2% of arm64's in instructions, the
serializer being the same C under both, and are left out.

| Workload | N | extern s | intern s | extern instr/N | intern instr/N | bytes |
|---|--:|--:|--:|--:|--:|--:|
| tree | 1,000,000 | 0.21 | 0.33 | 2,997 | 4,215 | 26,151,976 |
| records | 1,000,000 | 53 | 0.66 | 111,932 | 9,386 | 63,450,079 |
| plain | 1,000,000 | 40 | 0.50 | 9,327 | 6,326 | 42,445,662 |
| shared | 100,000 | 1.0 | 26 | 109,654 | 514,429 | 8,896,693 |
| small | 100,000 | 0.32 | 0.25 | 27,574 | 22,247 | 10,878,889 |
| types | 200 | 0.064 | 0.056 | 4,960,055 | 3,885,840 | 2,977,800 |

Three of them are not what a serializer in C would be expected to cost:

- **plain's extern** is 40 s for a million records at 9,327 instructions each, so the time is memory and not work. The
  table of objects by address (`QPtrTable`) has 1,024 buckets and never more, and each lookup walks a chain of about a
  thousand entries. The record costs 4,655 instructions at N = 10,000. tree is spared because options have no identity
  and never enter the table.
- **records' extern** is 111,932 instructions a record, about 100,000 of them the one `Real`: `quest_shortest_digits`
  formats at each precision from 1 to 17 and reads each back, with up to two neighbours beside it. Step 0 put the
  serializer on this routine, in place of a loop of its own with one read-back a precision, which wrote a digit too many
  beside a power of two; the old loop was not measured.
- **shared's intern** is 26 s for 100,000 shared objects: `quest_id_find` searches a list of every `@id` read so far, so
  reading is quadratic. It is 17,776 instructions an object at N = 1,000 and 514,429 here.

The plan's targets stay as they were set (user, 2026-12-01): tree, records, and plain no slower than this, and shared,
small, and types at least twice as fast. The question they answer is whether the serializer in Quest is at least as good
as the C, whatever the C's faults.

## 54. `dynamic.extern` in Quest beside the C (2026-12-02)

The move of compiled code's serializer into Quest ([dynamic.md](dynamic.md) §3.6), step 4 of 9: `dynamic/valueWriter`,
the writer in Quest, in `dynamic.extern`'s
place (`benchmarks/dynamic/run.py --writer quest`), against the C of §53 measured again the same hour. Both write the
same bytes, and `intern`, the C's in both, reads them back. The seconds were taken with the one-minute load between 3
and 5, the first run of the two before it had been so for three minutes.

| Workload | N | C s | Quest s | C instr/N | Quest instr/N | Quest by the C backend, s | instr/N |
|---|--:|--:|--:|--:|--:|--:|--:|
| tree | 1,000,000 | 0.199 | 0.192 | 2,995 | 2,822 | 0.174 | 2,406 |
| records | 1,000,000 | 34.4 | 6.69 | 111,576 | 94,998 | 4.82 | 80,728 |
| plain | 1,000,000 | 31.1 | 0.281 | 9,200 | 2,877 | 0.293 | 2,888 |
| shared | 100,000 | 0.983 | 0.661 | 109,597 | 93,973 | 0.476 | 80,017 |
| small | 100,000 | 0.307 | 0.137 | 27,299 | 22,709 | 0.147 | 23,126 |
| types | 200 | 0.073 | 0.049 | 4,789,294 | 3,713,963 | 0.054 | 3,926,369 |

- **The large values are no slower,** which was their target: tree by 4%, plain 110 times faster and records 5 times,
  the C's table of objects being what §53 found it to be and the writer's growing as it fills.
- **A `Real` is nearly all of records and shared:** about 92,000 of records' 94,998 instructions are
  `realConv.toString` on the one `Real` (plain is the same record without it), as about 100,000 of the C's are
  `quest_shortest_digits`. The conversion is the same algorithm in both, exact digits by bignum arithmetic at each
  precision, and the arm64 backend's code for it is 18% more instructions than the C backend's.
- **shared is 1.5 times faster where the target was 2,** because of that `Real`. With the field an `Int`, by hand, the
  C takes 11,854 instructions an object and the writer 6,284, and 0.193 s against 0.048 s (taken at load).
- **small is 2.2 times faster, and types 1.5.** Both are a type table made for each document, which step 6's caches
  are for; they are judged there.

## 55. `dynamic.intern` in Quest beside the C (2026-12-02)

The move of compiled code's serializer into Quest ([dynamic.md](dynamic.md) §3.6), step 5 of 9: `dynamic/valueReader`,
the reader in Quest, in `dynamic.intern`'s
place (`benchmarks/dynamic/run.py --reader quest`), against the C measured the same hour. `extern` is the C's in
both. The one-minute load was under 5 for the C's run and between 5 and 9 for the reader's, so its seconds are
rough; the instructions are not.

| Workload | N | C s | Quest s | C instr/N | Quest instr/N | Quest by the C backend, s | instr/N |
|---|--:|--:|--:|--:|--:|--:|--:|
| tree | 1,000,000 | 0.318 | 0.281 | 4,264 | 4,428 | 0.367 | 5,395 |
| records | 1,000,000 | 0.633 | 0.845 | 9,253 | 11,245 | 0.995 | 11,883 |
| plain | 1,000,000 | 0.445 | 0.580 | 6,337 | 7,174 | 0.746 | 7,731 |
| shared | 100,000 | 24.5 | 0.107 | 513,886 | 14,673 | 0.110 | 15,604 |
| small | 100,000 | 0.220 | 0.340 | 22,410 | 35,059 | 0.431 | 40,989 |
| types | 200 | 0.056 | 0.130 | 3,874,453 | 8,081,372 | 0.141 | 8,107,580 |

- **tree is level, and records and plain take 1.3 times the C's time,** where the target was no slower. The
  difference is the collector. The C holds it off for the whole of a read, and the benchmark ends when the read
  does, so the C's numbers have no collection in them; the reader has no hold (the plan's §2.7), and a read of a
  million records runs two full cycles and a minor one. With the collector off for both (`QUEST_GC_NEVER=1`), in
  instructions an object:

  | Workload | C | Quest |
  |---|--:|--:|
  | tree | 4,202 | 3,397 |
  | records | 9,280 | 8,196 |
  | plain | 6,360 | 5,351 |
  | small | 23,005 | 34,335 |
  | types | 3,890,000 | 6,720,000 |

  The user accepted the large values so (2026-12-02): a program that goes on after a read pays for what the read
  allocated either way, and the hold is one of the C's faults.
- **shared is 35 times fewer instructions and 230 times faster,** the C's list of ids searched from its start (§53)
  against a table by id.
- **small is 1.55 times the C's time and types 2.3,** with or without the collector: the reader parses each
  document's type table to a tree, checks it (`readTable`), makes a descriptor of each node, registers each record
  type's dictionary, and makes each type's plan, every document. Step 6's tables kept by their text are for this,
  and both are judged there.
- **The text's scan is not the difference.** `json.take` costs what the C's `quest_json_take` does: with the C's
  in its place the reader took 4,728, 10,904, and 7,194 instructions on tree, records, and plain, no fewer.

## 56. `dynamic.extern` and `dynamic.intern` in Quest, with their tables kept (2026-12-02)

The move of compiled code's serializer into Quest ([dynamic.md](dynamic.md) §3.6), step 6 of 9: the writer keeps a
type's table with its plan and the reader the
last tables it read, by their text. Both halves in Quest (`benchmarks/dynamic/run.py --writer quest --reader quest`)
against both in C, each run begun with the one-minute load under 5 for three minutes (2 to 3 during the runs).

| Workload | N | extern C s | Quest s | intern C s | Quest s | extern C instr/N | Quest | intern C instr/N | Quest |
|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| tree | 1,000,000 | 0.197 | 0.190 | 0.305 | 0.245 | 3,001 | 2,840 | 4,249 | 3,974 |
| records | 1,000,000 | 31.6 | 6.60 | 0.620 | 0.487 | 111,686 | 95,130 | 9,253 | 7,966 |
| plain | 1,000,000 | 26.9 | 0.292 | 0.438 | 0.320 | 9,164 | 2,918 | 6,414 | 5,569 |
| shared | 100,000 | 1.012 | 0.653 | 23.7 | 0.066 | 109,639 | 94,265 | 514,046 | 10,871 |
| small | 100,000 | 0.309 | 0.051 | 0.271 | 0.066 | 27,608 | 7,213 | 22,478 | 11,100 |
| types | 200 | 0.069 | 0.011 | 0.054 | 0.025 | 4,792,893 | 659,527 | 3,891,724 | 1,686,129 |

The serializer in Quest built by the C backend, the same run: extern 0.183, 4.79, 0.293, 0.484, 0.073, and 0.015 s,
and intern 0.299, 0.655, 0.402, 0.092, 0.077, and 0.027 s.

- **small is written 6 times faster and read 4 times; types 6 times and 2.2,** where the target for each was 2. In
  instructions small is read 2.0 times faster and types 2.3. What is left of a small document's reading is mostly
  its text taken from the stream a character at a time (about 40% of it), which the C does too.
- **The large values are read faster than the C reads them,** by 1.24, 1.27, and 1.37 times, where §55 had records
  and plain at 1.3 times slower. Two things changed. The reader's instructions depend on the heap the writer before
  it leaves in the benchmark's process: after the C's writer it takes 4,311, 10,913, and 6,945 instructions an
  object on the three, and after the writer in Quest the table's 3,974, 7,966, and 5,569. And keys are compared by
  one call each.
- **shared's writing is 1.55 times faster,** as at step 4 (§54): its `Real`.
- **types' reading** is 2.2 times faster with a seventh of each document's instructions the benchmark's own
  `dynamic.be`, which checks the 300 types read against the program's, and is the same for both.

## 57. What a program that imports `dynamic` costs, the serializer in Quest (2026-12-02)

The move of compiled code's serializer into Quest ([dynamic.md](dynamic.md) §3.6), step 7 of 9: `lib/dynamic` imports
`dynamic/valueWriter` and
`dynamic/valueReader`, and `runtime/quest_serialization.c` is gone. Two programs, one that writes a line and one
that writes `dynamic.new(:Int 1)` with `dynamic.extern`, by the release before the switch (`0799b3c1`, with its
library and runtime) and by the tree after it. Instructions are of the whole run (`/usr/bin/time -l`), the least of
three.

| Program | | Before | After |
|---|---|--:|--:|
| a line | `quest FILE` (the JIT), instructions | 70.9 M | 69.3 M |
| a line | compiled, arm64, bytes | 277,328 | 242,384 |
| a line | compiled, C, bytes | 272,888 | 238,008 |
| `dynamic.extern` | `quest FILE` (the JIT), instructions | 128.5 M | 126.3 M |
| `dynamic.extern` | compiled, arm64, bytes | 292,456 | 1,487,512 |
| `dynamic.extern` | compiled, C, bytes | 279,816 | 1,068,520 |

- **Every program is 35 KB smaller,** the C serializer having been linked into each.
- **A program that imports `dynamic` is 1.2 MB larger** on arm64 and 0.8 MB with the C backend: it links 22 library
  modules more, each whole. The largest objects are `util/json` (243 KB), `util/iter` (188 KB),
  `dynamic/valueReader` (160 KB), `collections/hashMap` (135 KB), `util/dynamicTypes` (123 KB), `util/realconv`
  (99 KB), `collections/vector` (97 KB), and `util/strutil` (91 KB); the five modules of the serializer itself are
  390 KB. Nothing takes out the functions of a module that a program does not call.
- **The JIT's run is no longer:** importing `dynamic` costs it 57 M instructions before and after.

## 58. Option and auto values that may be shared (2026-12-05)

`dynamic.extern` and `dynamic.intern` keep the sharing of an option value of a case with a `var` component and of an
auto value with one ([dynamic.md](dynamic.md) §2.5). A value of any other case is written and read as before, with no
lookup, and every workload of `benchmarks/dynamic` that was there is within 1% of its instructions before, which is
the benchmark's own variation. `cells` is new: tree with a `var` in each node, so that each node is looked up in the
table by address in both of the writer's walks. arm64, instructions (the load was 27, so the times say little):

| Workload | N | extern instr/N | intern instr/N | bytes |
|---|--:|--:|--:|--:|
| tree | 1,000,000 | 2,905 | 4,286 | 26,151,976 |
| cells | 1,000,000 | 3,492 | 3,929 | 26,151,980 |

- **An entry costs the writer about 590 instructions a node,** a fifth more than the node costs without one: two
  probes of a table that grows to a million entries.
- **The reader pays nothing where no `"@id"` is written:** a case whose key does not begin with `@` is read on the
  path it was before, and tree is read in 4,286 instructions a node, where it was 4,304 before the change. That
  cells is read in fewer than tree is not explained; a node's `var` is stored through the same `put`.

**A shared object written at the least of its types** (the same day; [dynamic.md](dynamic.md) §2.5) costs the
writer the type an object is first reached at, kept in the entry's mark, and a compare where it is reached again;
the walks for a value that needs them are not measured, since no workload has one. Instructions an object with
`QUEST_GC_NEVER` set, at half the sizes, since a collection's timing moves a count here by up to a tenth either way
(plain's reader, 6,054 against 6,772 at full size and 6,436 against 5,716 at half):

| Workload | extern before | extern after | | intern before | intern after | |
|---|--:|--:|--:|--:|--:|--:|
| tree | 2,652 | 2,652 | 0.0% | 3,304 | 3,308 | +0.1% |
| cells | 2,963 | 2,997 | +1.1% | 3,307 | 3,312 | +0.2% |
| records | 93,449 | 93,433 | 0.0% | 8,110 | 8,183 | +0.9% |
| plain | 2,917 | 2,928 | +0.4% | 5,090 | 5,114 | +0.5% |
| shared | 94,626 | 94,708 | +0.1% | 11,056 | 11,154 | +0.9% |
| small | 5,512 | 5,576 | +1.2% | 11,667 | 11,692 | +0.2% |
| types | 696,102 | 706,420 | +1.5% | 1,711,607 | 1,711,626 | 0.0% |

A first version tested for the rare case at every value of both walks, kept the type in a third array, and made the
later walks' tables for every document: 1.2% on tree, 2.6% on cells, 5.7% on small. The test is now where an
object is looked up, and the tables are made when a value needs them.

