# KPIs (f5c7acc)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.36 | 0.35 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.19 | 0.20 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.68 | 0.71 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.54 | 0.54 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.70 | 0.68 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.65 | 0.64 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.36 | 0.32 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.25 | 0.21 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.19 | 0.19 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 3.82 | 3.95 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 1.39 | 1.27 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 9.88 | 9.49 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.12 | 0.07 | ✅ |
| goal | Boot (ms) | at most 20 | 38.97 | 20.68 | ⚠️ not reached yet |
| record | First boot (ms) | at most 20 | — | 24.70 | — |
| record | Size of a snapshot (MB) | at most 16 | 16.73 | 16.47 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.13 | 0.14 | 0.29 | 0.35 | 0.15 | 0.24 |
| go-linux | 0.71 | 0.66 | 0.32 | 0.46 | 0.64 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 574.3 | 232.3 | 47.6 | 117.8 | 367.6 | 88.9 |
| unkernel in Node.js, with its JIT | 4544.5 | 1679.8 | 164.8 | 337.3 | 2494.1 | 365.3 |
| go-linux, with its JIT for basic blocks | 808.5 | 351.8 | 150.4 | 255.3 | 577.1 | 154.4 |
| blood-linux without translation | 6185.0 | 1704.6 | 95.6 | 841.6 | 4086.4 | 2095.5 |
| unkernel in Node.js, without its JIT | 9086.6 | 2607.8 | 178.9 | 1239.9 | 6195.8 | 3119.5 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 39.9 | 37.4 | 37.3 | 73.1 | 42.1 | 37.4 |
| unkernel in Node.js, with its JIT | 196.1 | 197.4 | 197.1 | 227.3 | 204.0 | 195.9 |
| go-linux, with its JIT for basic blocks | 95.1 | 95.2 | 94.8 | 129.2 | 96.8 | 94.4 |
| blood-linux without translation | 34.7 | 34.8 | 34.7 | 68.5 | 36.8 | 35.0 |
| unkernel in Node.js, without its JIT | 163.5 | 158.3 | 160.8 | 204.3 | 156.0 | 164.4 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6051.6 | 2275.4 | 300.9 | 1126.1 | 4705.4 | 1430.9 |
| unkernel in Node.js, with its JIT | 47181.3 | 16514.2 | 1530.3 | 3069.8 | 33168.3 | 5296.7 |
| go-linux, with its JIT for basic blocks | 8868.9 | 3261.3 | 509.3 | 2056.8 | 7358.8 | 2182.4 |
| blood-linux without translation | 72913.4 | 19630.5 | 765.5 | 11206.7 | 54719.7 | 30903.6 |
| unkernel in Node.js, without its JIT | 120177.1 | 32568.0 | 1651.4 | 17955.3 | 90262.4 | 48532.9 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.50 | 0.50 | 2.99 |
| A native process: BusyBox sh answers | 0.32 | 0.39 | 2.99 |
| blood-linux from a snapshot: its shell answers | 1.27 | 2.75 | 9.49 |
| blood-linux boots: its shell answers | 20.68 | 21.54 | 37.13 |
| blood-linux boots for the first time: its shell answers | 24.70 | 25.72 | 36.82 |
| unkernel boots: its shell answers | 299.96 | 354.51 | 201.11 |
| go-linux boots: its shell answers | 285.26 | 290.77 | 93.63 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `host` | Processor of the host | The part number that Linux reports. GitHub's hosts differ in speed, so times are compared with the latest earlier commit measured on the same processor |
| `correct` | Wrong results | How often the output of a workload differs between blood-linux, unkernel and go-linux |
| `boots` | Failed boots | Of 40 boots, half of them with random addresses and every other one with code from an earlier boot, those that did not get to a shell and a clean end |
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
| `boot.ms` | Boot (ms) | The same time for blood-linux alone. The code that the first machine has translated is kept for the others |
| `boot.first.ms` | First boot (ms) | The same time for a machine that finds no code from an earlier one and translates all of it |
| `snapshot.mb` | Size of a snapshot (MB) | The file with a machine whose shell waits for its first command |
