# KPIs (ef01b93)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3460 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.36 | 0.36 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.19 | 0.20 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.69 | 0.69 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.53 | 0.54 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.70 | 0.71 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.65 | 0.66 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.36 | 0.36 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.25 | 0.25 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.19 | 0.19 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 5.79 | 5.00 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 2.22 | 1.80 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 12.81 | 12.19 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.12 | 0.12 | ✅ |
| goal | Boot (ms) | at most 20 | 39.61 | 37.37 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 19.25 | 19.17 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.13 | 0.28 | 0.36 | 0.15 | 0.25 |
| go-linux | 0.69 | 0.65 | 0.31 | 0.47 | 0.65 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 568.6 | 230.5 | 49.5 | 119.9 | 371.1 | 90.0 |
| unkernel in Node.js, with its JIT | 4585.6 | 1795.6 | 177.2 | 337.3 | 2495.3 | 367.0 |
| go-linux, with its JIT for basic blocks | 820.1 | 356.7 | 157.6 | 255.5 | 571.6 | 156.0 |
| blood-linux without translation | 6366.8 | 1795.6 | 100.0 | 850.1 | 4152.2 | 2094.9 |
| unkernel in Node.js, without its JIT | 9026.7 | 2646.1 | 177.6 | 1240.7 | 6194.9 | 3125.1 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 45.7 | 45.7 | 45.9 | 81.7 | 48.1 | 46.0 |
| unkernel in Node.js, with its JIT | 203.5 | 198.6 | 196.0 | 227.6 | 198.6 | 197.4 |
| go-linux, with its JIT for basic blocks | 95.0 | 94.8 | 94.7 | 128.7 | 96.9 | 93.9 |
| blood-linux without translation | 38.6 | 38.6 | 38.6 | 71.1 | 40.5 | 38.7 |
| unkernel in Node.js, without its JIT | 159.0 | 164.4 | 156.6 | 188.8 | 157.7 | 166.8 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6151.7 | 2261.0 | 301.1 | 1126.1 | 4745.7 | 1431.0 |
| unkernel in Node.js, with its JIT | 47939.1 | 16590.3 | 1557.6 | 3047.7 | 32632.7 | 5310.1 |
| go-linux, with its JIT for basic blocks | 8877.7 | 3325.1 | 518.7 | 2046.0 | 7358.6 | 2181.9 |
| blood-linux without translation | 73062.8 | 19656.1 | 769.1 | 11207.4 | 54759.2 | 30903.6 |
| unkernel in Node.js, without its JIT | 120103.7 | 32494.3 | 1582.3 | 17915.0 | 90246.9 | 48451.3 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.55 | 0.55 | 2.85 |
| A native process: BusyBox sh answers | 0.36 | 0.44 | 2.85 |
| blood-linux from a snapshot: its shell answers | 1.80 | 3.42 | 12.19 |
| blood-linux boots: its shell answers | 37.37 | 40.48 | 45.66 |
| unkernel boots: its shell answers | 316.14 | 374.58 | 203.35 |
| go-linux boots: its shell answers | 314.85 | 319.98 | 93.54 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `host` | Processor of the host | The part number that Linux reports. GitHub's hosts differ in speed, so times are compared with the latest earlier commit measured on the same processor |
| `correct` | Wrong results | How often the output of a workload differs between blood-linux, unkernel and go-linux |
| `boots` | Failed boots | Of 40 boots, each with other random addresses, those that did not get to a shell and a clean end |
| `cpu` | Failed processor tests | Of 5 tests that compare translated code with the processor itself: every instruction on registers, every load and store, random sequences, compiled functions, and whole programs whose pages move while they run |
| `time.worst` | Run time vs unkernel (worst) | Worst time ratio among the workloads. Both sides translate the guest's code at run time |
| `time.mean` | Run time vs unkernel (mean) | Geometric mean of the same ratios |
| `golinux.time.worst` | Run time vs go-linux (worst) | Worst time ratio among the workloads to go-linux with its JIT for basic blocks. Below 1, blood-linux is faster in every one of them |
| `golinux.time.mean` | Run time vs go-linux (mean) | Geometric mean of the same ratios |
| `emulator.time.worst` | Run time vs unkernel, both interpreting (worst) | Worst time ratio when neither side translates the guest's code. This compares the code of wasm2blood with that of V8 |
| `emulator.time.mean` | Run time vs unkernel, both interpreting (mean) | Geometric mean of the same ratios |
| `memory.worst` | Peak memory vs unkernel (worst) | Worst ratio of the maximum RSS of the process that holds the machine |
| `memory.mean` | Peak memory vs unkernel (mean) | Geometric mean of the same ratios |
| `instructions.mean` | Instructions vs unkernel (mean) | Geometric mean of the ratios of instructions in user mode, boot not included |
| `start.ratio` | Start from a snapshot vs a native process | Time from starting blood-linux until its shell has answered, divided by the same for BusyBox sh as a native process. Medians of 200 |
| `start.ms` | Start from a snapshot (ms) | The same time for blood-linux alone |
| `start.mb` | Peak memory of a machine from a snapshot (MB) | Maximum RSS of that process, which includes pages that machines share |
| `boot.ratio` | Boot vs unkernel | Time from starting the program until the shell of a machine that boots has answered, divided by the same for unkernel |
| `boot.ms` | Boot (ms) | The same time for blood-linux alone |
| `snapshot.mb` | Size of a snapshot (MB) | The file with a machine whose shell waits for its first command |
