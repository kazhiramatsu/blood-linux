# KPIs (e0bb74c)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.64 | 0.63 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.28 | 0.29 | ⚠️ not reached yet |
| **must** | Run time vs go-linux (worst) | below 1 | 1.21 | 1.22 | ❌ required, but missed |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.76 | 0.78 | ⚠️ not reached yet |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.71 | 0.71 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.67 | 0.67 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.34 | 0.37 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.25 | 0.27 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.24 | 0.24 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 67.69 | 75.06 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 24.69 | 23.68 | ⚠️ not reached yet |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 25.85 | 28.64 | ❌ worse than before |
| **must** | Boot vs unkernel | below 1 | 0.12 | 0.12 | ✅ |
| goal | Boot (ms) | at most 20 | 37.34 | 34.05 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 19.04 | 19.02 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.22 | 0.22 | 0.37 | 0.63 | 0.16 | 0.29 |
| go-linux | **1.22** ❌ | **1.07** ❌ | 0.43 | 0.83 | 0.69 | 0.70 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 988.7 | 372.5 | 62.9 | 210.2 | 397.4 | 107.0 |
| unkernel in Node.js, with its JIT | 4405.5 | 1678.3 | 169.0 | 333.6 | 2496.0 | 366.0 |
| go-linux, with its JIT for basic blocks | 812.9 | 347.2 | 146.9 | 253.4 | 577.2 | 152.3 |
| blood-linux without translation | 6380.1 | 1781.4 | 104.6 | 853.2 | 4135.6 | 2093.2 |
| unkernel in Node.js, without its JIT | 9019.1 | 2600.8 | 170.2 | 1229.5 | 6191.2 | 3112.6 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 49.1 | 49.1 | 49.1 | 85.0 | 51.4 | 49.3 |
| unkernel in Node.js, with its JIT | 194.5 | 197.3 | 203.6 | 232.5 | 197.8 | 193.7 |
| go-linux, with its JIT for basic blocks | 94.9 | 95.2 | 95.4 | 129.1 | 96.8 | 94.3 |
| blood-linux without translation | 40.3 | 40.3 | 40.3 | 72.8 | 42.3 | 40.4 |
| unkernel in Node.js, without its JIT | 162.7 | 159.4 | 159.4 | 200.9 | 164.2 | 158.2 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 10152.7 | 3631.0 | 361.1 | 1292.1 | 5077.9 | 1526.1 |
| unkernel in Node.js, with its JIT | 47190.5 | 16505.8 | 1567.5 | 3079.1 | 32844.8 | 5310.4 |
| go-linux, with its JIT for basic blocks | 8883.0 | 3260.2 | 517.3 | 2047.2 | 7367.8 | 2183.3 |
| blood-linux without translation | 73098.9 | 19660.0 | 778.4 | 11206.3 | 54746.4 | 30904.8 |
| unkernel in Node.js, without its JIT | 120226.9 | 32579.5 | 1695.5 | 17996.7 | 90365.3 | 48547.0 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.46 | 0.46 | 2.85 |
| A native process: BusyBox sh answers | 0.32 | 0.39 | 2.85 |
| blood-linux from a snapshot: its shell answers | 23.68 | 25.56 | 28.64 |
| blood-linux boots: its shell answers | 34.05 | 36.56 | 49.08 |
| unkernel boots: its shell answers | 288.22 | 347.59 | 195.70 |
| go-linux boots: its shell answers | 276.66 | 282.28 | 93.80 |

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
