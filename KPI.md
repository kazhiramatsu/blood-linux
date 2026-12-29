# KPIs (813d51d)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.35 | 0.35 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.23 | 0.24 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.70 | 0.71 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.60 | 0.60 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.75 | 0.75 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.71 | 0.71 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.36 | 0.35 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.25 | 0.25 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.19 | 0.19 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 135 | 8.75 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 21.75 | 1.47 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 24.11 | 23.33 | ⚠️ not reached yet |
| **must** | Boot vs unkernel | below 1 | 0.12 | 0.12 | ✅ |
| goal | Boot (ms) | at most 20 | 23.78 | 24.72 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 19.17 | 19.17 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.15 | 0.18 | 0.31 | 0.35 | 0.18 | 0.31 |
| go-linux | 0.70 | 0.66 | 0.42 | 0.53 | 0.70 | 0.71 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 382.5 | 159.1 | 22.2 | 115.0 | 257.9 | 73.9 |
| unkernel in Node.js, with its JIT | 2526.1 | 864.8 | 71.5 | 324.8 | 1419.3 | 236.2 |
| go-linux, with its JIT for basic blocks | 549.8 | 242.8 | 53.5 | 218.5 | 370.4 | 104.8 |
| blood-linux without translation | 4965.4 | 1360.1 | 52.1 | 689.1 | 3274.7 | 1495.6 |
| unkernel in Node.js, without its JIT | 6658.4 | 1818.1 | 88.7 | 925.9 | 4574.8 | 2110.7 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 45.7 | 45.7 | 45.8 | 81.6 | 48.0 | 45.9 |
| unkernel in Node.js, with its JIT | 204.5 | 197.2 | 201.9 | 234.6 | 207.3 | 195.6 |
| go-linux, with its JIT for basic blocks | 94.5 | 94.3 | 96.3 | 128.7 | 96.9 | 94.0 |
| blood-linux without translation | 38.5 | 38.5 | 38.6 | 71.0 | 40.6 | 38.8 |
| unkernel in Node.js, without its JIT | 158.4 | 161.4 | 159.0 | 199.0 | 157.6 | 160.4 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6113.1 | 2246.6 | 313.8 | 1129.8 | 4753.8 | 1431.0 |
| unkernel in Node.js, with its JIT | 46581.7 | 16533.6 | 1574.5 | 3093.9 | 32644.7 | 5358.9 |
| go-linux, with its JIT for basic blocks | 8883.8 | 3266.6 | 521.7 | 2081.4 | 7361.9 | 2187.5 |
| blood-linux without translation | 73025.7 | 19670.8 | 778.7 | 11207.7 | 54792.6 | 30907.2 |
| unkernel in Node.js, without its JIT | 120183.5 | 32572.8 | 1659.0 | 17955.0 | 90332.0 | 48522.0 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.24 | 0.24 | 2.85 |
| A native process: BusyBox sh answers | 0.17 | 0.20 | 2.85 |
| blood-linux from a snapshot: its shell answers | 1.47 | 2.74 | 23.33 |
| blood-linux boots: its shell answers | 24.72 | 26.69 | 45.70 |
| unkernel boots: its shell answers | 209.97 | 263.35 | 193.95 |
| go-linux boots: its shell answers | 204.61 | 208.55 | 93.48 |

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
