# KPIs (aafb560)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.64 | 0.63 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.29 | 0.28 | ⚠️ not reached yet |
| **must** | Run time vs go-linux (worst) | below 1 | 1.23 | 1.21 | ❌ required, but missed |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.78 | 0.77 | ⚠️ not reached yet |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.70 | 0.70 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.67 | 0.66 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.35 | 0.36 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.26 | 0.25 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.24 | 0.24 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 67.57 | 67.30 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 24.64 | 25.05 | ⚠️ not reached yet |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 27.54 | 27.50 | ⚠️ not reached yet |
| **must** | Boot vs unkernel | below 1 | 0.12 | 0.12 | ✅ |
| goal | Boot (ms) | at most 20 | 36.70 | 39.10 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 14.02 | 13.96 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.20 | 0.21 | 0.38 | 0.63 | 0.15 | 0.29 |
| go-linux | **1.21** ❌ | **1.04** ❌ | 0.42 | 0.83 | 0.69 | 0.69 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 995.9 | 378.2 | 70.8 | 214.5 | 400.2 | 107.7 |
| unkernel in Node.js, with its JIT | 4946.8 | 1831.6 | 186.5 | 338.1 | 2622.7 | 367.5 |
| go-linux, with its JIT for basic blocks | 824.3 | 362.3 | 167.0 | 258.9 | 580.9 | 155.8 |
| blood-linux without translation | 6380.0 | 1825.1 | 109.7 | 857.4 | 4183.2 | 2100.0 |
| unkernel in Node.js, without its JIT | 9105.0 | 2705.5 | 187.4 | 1246.6 | 6242.2 | 3128.0 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 47.2 | 47.0 | 47.1 | 82.9 | 49.2 | 47.3 |
| unkernel in Node.js, with its JIT | 204.6 | 204.0 | 198.7 | 227.3 | 210.6 | 197.3 |
| go-linux, with its JIT for basic blocks | 95.0 | 95.4 | 94.6 | 128.9 | 96.8 | 94.6 |
| blood-linux without translation | 38.2 | 38.2 | 38.2 | 70.7 | 40.3 | 38.5 |
| unkernel in Node.js, without its JIT | 156.6 | 157.0 | 160.5 | 190.3 | 163.4 | 164.8 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 10152.4 | 3666.8 | 377.2 | 1307.1 | 5078.9 | 1527.1 |
| unkernel in Node.js, with its JIT | 48112.3 | 16797.3 | 1554.7 | 3073.8 | 34210.3 | 5344.4 |
| go-linux, with its JIT for basic blocks | 8880.4 | 3276.1 | 513.8 | 2048.8 | 7353.4 | 2203.2 |
| blood-linux without translation | 73045.6 | 19622.7 | 774.9 | 11198.5 | 54756.2 | 30903.5 |
| unkernel in Node.js, without its JIT | 120256.5 | 32616.5 | 1689.6 | 17997.8 | 90330.9 | 48558.7 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.55 | 0.55 | 2.72 |
| A native process: BusyBox sh answers | 0.37 | 0.45 | 2.85 |
| blood-linux from a snapshot: its shell answers | 25.05 | 28.04 | 27.50 |
| blood-linux boots: its shell answers | 39.10 | 42.70 | 47.06 |
| unkernel boots: its shell answers | 323.57 | 384.94 | 195.18 |
| go-linux boots: its shell answers | 314.20 | 319.78 | 93.60 |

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
