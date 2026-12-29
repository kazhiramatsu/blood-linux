# KPIs (e78769f)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.63 | 0.64 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.28 | 0.28 | ⚠️ not reached yet |
| **must** | Run time vs go-linux (worst) | below 1 | 1.21 | 1.21 | ❌ required, but missed |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.77 | 0.76 | ⚠️ not reached yet |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.70 | 0.71 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.66 | 0.67 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.36 | 0.34 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.25 | 0.25 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.24 | 0.24 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 67.30 | 67.69 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 25.05 | 24.69 | ⚠️ not reached yet |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 27.50 | 25.85 | ⚠️ not reached yet |
| **must** | Boot vs unkernel | below 1 | 0.12 | 0.12 | ✅ |
| goal | Boot (ms) | at most 20 | 39.10 | 37.34 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 13.96 | 19.04 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.21 | 0.22 | 0.36 | 0.64 | 0.16 | 0.29 |
| go-linux | **1.21** ❌ | **1.03** ❌ | 0.39 | 0.84 | 0.69 | 0.69 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 991.2 | 373.3 | 62.6 | 214.2 | 399.8 | 107.3 |
| unkernel in Node.js, with its JIT | 4643.9 | 1734.5 | 172.3 | 336.4 | 2579.2 | 367.9 |
| go-linux, with its JIT for basic blocks | 820.0 | 361.8 | 159.7 | 254.7 | 577.0 | 154.9 |
| blood-linux without translation | 6418.1 | 1770.1 | 106.5 | 854.5 | 4193.5 | 2098.1 |
| unkernel in Node.js, without its JIT | 9028.5 | 2643.7 | 175.4 | 1242.9 | 6171.9 | 3120.5 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 47.1 | 47.0 | 47.2 | 83.0 | 49.4 | 47.3 |
| unkernel in Node.js, with its JIT | 202.8 | 196.9 | 193.9 | 245.8 | 205.9 | 194.7 |
| go-linux, with its JIT for basic blocks | 95.2 | 95.3 | 95.4 | 129.2 | 97.0 | 94.4 |
| blood-linux without translation | 38.2 | 38.2 | 38.2 | 70.7 | 40.3 | 38.5 |
| unkernel in Node.js, without its JIT | 157.5 | 160.6 | 158.3 | 189.5 | 163.3 | 166.8 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 10153.1 | 3667.0 | 377.8 | 1307.1 | 5079.4 | 1527.1 |
| unkernel in Node.js, with its JIT | 48155.6 | 16676.3 | 1539.3 | 3067.7 | 34058.3 | 5327.6 |
| go-linux, with its JIT for basic blocks | 8879.5 | 3274.4 | 514.4 | 2042.8 | 7358.4 | 2179.1 |
| blood-linux without translation | 73016.5 | 19626.0 | 775.1 | 11196.7 | 54796.7 | 30904.9 |
| unkernel in Node.js, without its JIT | 120111.5 | 32483.3 | 1582.0 | 17919.8 | 90168.3 | 48464.5 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.54 | 0.54 | 2.59 |
| A native process: BusyBox sh answers | 0.36 | 0.44 | 2.72 |
| blood-linux from a snapshot: its shell answers | 24.69 | 27.25 | 25.85 |
| blood-linux boots: its shell answers | 37.34 | 40.69 | 47.05 |
| unkernel boots: its shell answers | 321.35 | 386.62 | 200.96 |
| go-linux boots: its shell answers | 318.74 | 324.65 | 94.06 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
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
