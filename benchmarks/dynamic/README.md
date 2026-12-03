# `dynamic`'s Benchmark

What `dynamic.extern` and `dynamic.intern` cost in compiled code
([docs/dynamic-in-quest.md](../../docs/dynamic-in-quest.md) §3, step 1): the numbers the plan's serializer in Quest
is measured against.

| Path | What |
|---|---|
| `dynamic.quest` | The workloads of one or two types: `PROGRAM WORKLOAD PHASE N PATH` builds a value of about N objects, writes it to PATH (phase `extern`), and reads it back (phase `intern`), printing each phase's nanoseconds |
| `run.py` | The runner: it builds `dynamic.quest`, and a program it generates for the workload of many types, with each backend; runs each workload to each phase; and prints the seconds of `extern` and of `intern`, and the instructions retired per object |

```bash
benchmarks/dynamic/run.py
```

`--backends arm64,c` chooses the backends, `--only NAME,...` the workloads, and `--scale X` multiplies each N.
`--writer quest` times `dynamic/valueWriter` in `dynamic.extern`'s place, by building the programs with a copy of
`lib/dynamic` whose `extern` is the writer's, and `--reader quest` times `dynamic/valueReader` in `dynamic.intern`'s
place the same way. The instructions come from `/usr/bin/time -l`, as the difference between a run that stops before a phase and one that
stops after it, and load barely changes them; the seconds need a quiet machine (load under 5 for 3 minutes).

| Workload | N | What it is | What it shows |
|---|---:|---|---|
| `tree` | 1,000,000 | A full binary tree of options, about N nodes | The walk a value: a type's work done at every node |
| `records` | 1,000,000 | An array of N records of four scalar fields (`Int`, `String`, `Real`, `Bool`) | Labels, strings, and reals |
| `plain` | 1,000,000 | The same without the `Real` | What `records` costs apart from writing reals, which is most of it |
| `shared` | 100,000 | An array of 2N references to N records, each reached twice | The table of objects by address, and of `@id`s on reading |
| `small` | 100,000 | N records of one type, a document each | What is done again for every document: the type graph and its table |
| `types` | 200 | N documents of one value nested through 300 distinct record types | The type graph's searches, and the canonical table |
