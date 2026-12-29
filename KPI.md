# KPIs (7bd0fd8)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.40 | 0.37 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.25 | 0.24 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 1.16 | 0.70 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.68 | 0.62 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.70 | 0.76 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.67 | 0.71 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.37 | 0.36 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.27 | 0.25 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.24 | 0.20 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 66.51 | 138 | ❌ worse than before |
| goal | Start from a snapshot (ms) | at most 2 | 24.72 | 23.07 | ⚠️ not reached yet |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 28.87 | 25.90 | ⚠️ not reached yet |
| **must** | Boot vs unkernel | below 1 | 0.12 | 0.11 | ✅ |
| goal | Boot (ms) | at most 20 | 39.63 | 24.30 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 19.17 | 19.15 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.15 | 0.18 | 0.34 | 0.37 | 0.18 | 0.31 |
| go-linux | 0.69 | 0.66 | 0.46 | 0.55 | 0.69 | 0.70 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 377.9 | 159.2 | 25.1 | 121.4 | 258.0 | 74.1 |
| unkernel in Node.js, with its JIT | 2566.9 | 865.8 | 73.3 | 323.8 | 1435.1 | 242.0 |
| go-linux, with its JIT for basic blocks | 551.6 | 242.9 | 54.5 | 222.2 | 371.5 | 105.9 |
| blood-linux without translation | 4963.6 | 1379.0 | 51.8 | 690.9 | 3258.3 | 1501.2 |
| unkernel in Node.js, without its JIT | 6676.0 | 1817.4 | 86.3 | 932.8 | 4573.5 | 2111.1 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 45.9 | 45.9 | 45.9 | 81.9 | 48.3 | 46.2 |
| unkernel in Node.js, with its JIT | 201.9 | 197.2 | 207.8 | 225.2 | 199.3 | 194.2 |
| go-linux, with its JIT for basic blocks | 94.7 | 94.9 | 97.3 | 128.3 | 96.8 | 94.1 |
| blood-linux without translation | 38.8 | 38.8 | 38.8 | 71.3 | 40.9 | 38.9 |
| unkernel in Node.js, without its JIT | 156.8 | 159.5 | 158.3 | 184.6 | 162.4 | 156.8 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6102.3 | 2261.9 | 372.4 | 1233.5 | 4755.0 | 1437.5 |
| unkernel in Node.js, with its JIT | 46998.5 | 16466.7 | 1533.6 | 3058.2 | 32611.4 | 5285.6 |
| go-linux, with its JIT for basic blocks | 8816.8 | 3234.7 | 513.2 | 2062.4 | 7344.4 | 2173.0 |
| blood-linux without translation | 73047.7 | 19644.9 | 779.2 | 11207.9 | 54793.3 | 30905.5 |
| unkernel in Node.js, without its JIT | 120200.5 | 32521.8 | 1687.3 | 18024.2 | 90285.6 | 48539.8 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.25 | 0.25 | 2.72 |
| A native process: BusyBox sh answers | 0.17 | 0.20 | 2.85 |
| blood-linux from a snapshot: its shell answers | 23.07 | 24.85 | 25.90 |
| blood-linux boots: its shell answers | 24.30 | 26.42 | 45.94 |
| unkernel boots: its shell answers | 215.36 | 270.04 | 200.32 |
| go-linux boots: its shell answers | 210.18 | 214.69 | 93.47 |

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
