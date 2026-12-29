# KPIs (18b94a4)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.63 | 0.40 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.29 | 0.25 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 1.22 | 1.16 | ❌ required, but missed |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.78 | 0.68 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.71 | 0.70 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.67 | 0.67 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.37 | 0.37 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.27 | 0.27 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.24 | 0.24 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 75.06 | 66.51 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 23.68 | 24.72 | ⚠️ not reached yet |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 28.64 | 28.87 | ⚠️ not reached yet |
| **must** | Boot vs unkernel | below 1 | 0.12 | 0.12 | ✅ |
| goal | Boot (ms) | at most 20 | 34.05 | 39.63 | ❌ worse than before |
| record | Size of a snapshot (MB) | at most 16 | 19.02 | 19.17 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.20 | 0.20 | 0.40 | 0.39 | 0.15 | 0.25 |
| go-linux | **1.16** ❌ | **1.01** ❌ | 0.41 | 0.51 | 0.66 | 0.59 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 950.4 | 365.8 | 67.9 | 131.4 | 381.0 | 91.3 |
| unkernel in Node.js, with its JIT | 4644.7 | 1808.3 | 170.4 | 338.1 | 2598.6 | 370.7 |
| go-linux, with its JIT for basic blocks | 820.0 | 362.3 | 165.5 | 257.1 | 580.5 | 154.4 |
| blood-linux without translation | 6387.1 | 1841.5 | 110.1 | 856.3 | 4160.6 | 2097.0 |
| unkernel in Node.js, without its JIT | 9119.7 | 2723.8 | 185.7 | 1241.9 | 6209.1 | 3129.2 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 49.4 | 49.2 | 49.4 | 85.1 | 51.6 | 49.5 |
| unkernel in Node.js, with its JIT | 200.2 | 196.5 | 194.9 | 233.2 | 207.1 | 201.5 |
| go-linux, with its JIT for basic blocks | 95.1 | 95.0 | 95.2 | 128.9 | 97.3 | 93.8 |
| blood-linux without translation | 40.2 | 40.2 | 40.2 | 72.7 | 42.2 | 40.4 |
| unkernel in Node.js, without its JIT | 162.1 | 159.3 | 159.0 | 188.4 | 159.5 | 158.5 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 10342.2 | 3742.7 | 362.8 | 1174.4 | 5007.4 | 1439.0 |
| unkernel in Node.js, with its JIT | 48427.0 | 16731.6 | 1531.3 | 3040.7 | 34087.3 | 5284.1 |
| go-linux, with its JIT for basic blocks | 8879.7 | 3273.7 | 514.1 | 2052.8 | 7362.1 | 2179.7 |
| blood-linux without translation | 73099.5 | 19673.1 | 779.0 | 11206.6 | 54771.2 | 30904.7 |
| unkernel in Node.js, without its JIT | 120122.8 | 32465.0 | 1574.9 | 17872.4 | 90195.6 | 48423.7 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.55 | 0.55 | 2.72 |
| A native process: BusyBox sh answers | 0.37 | 0.45 | 2.85 |
| blood-linux from a snapshot: its shell answers | 24.72 | 27.33 | 28.87 |
| blood-linux boots: its shell answers | 39.63 | 42.89 | 49.23 |
| unkernel boots: its shell answers | 318.56 | 377.38 | 195.74 |
| go-linux boots: its shell answers | 306.35 | 312.45 | 93.74 |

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
