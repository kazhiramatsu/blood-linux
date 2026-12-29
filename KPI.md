# KPIs (579d244)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3460 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.35 | 0.35 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.23 | 0.23 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.71 | 0.71 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.60 | 0.60 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.75 | 0.75 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.71 | 0.71 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.36 | 0.34 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.25 | 0.24 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.19 | 0.19 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 6.87 | 6.19 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 1.13 | 1.06 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 12.19 | 12.39 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.12 | 0.11 | ✅ |
| goal | Boot (ms) | at most 20 | 23.41 | 24.18 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 19.17 | 19.19 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.15 | 0.18 | 0.29 | 0.35 | 0.18 | 0.31 |
| go-linux | 0.71 | 0.67 | 0.38 | 0.51 | 0.70 | 0.70 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 394.3 | 160.6 | 20.7 | 114.7 | 257.8 | 73.6 |
| unkernel in Node.js, with its JIT | 2545.2 | 870.1 | 72.1 | 323.8 | 1434.9 | 235.5 |
| go-linux, with its JIT for basic blocks | 552.6 | 241.4 | 54.2 | 225.6 | 369.6 | 105.2 |
| blood-linux without translation | 4954.3 | 1361.7 | 52.0 | 685.5 | 3254.1 | 1503.0 |
| unkernel in Node.js, without its JIT | 6642.2 | 1821.2 | 86.8 | 926.3 | 4584.0 | 2110.6 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 45.8 | 45.7 | 45.8 | 81.7 | 48.1 | 46.0 |
| unkernel in Node.js, with its JIT | 195.1 | 209.7 | 199.3 | 242.7 | 200.3 | 211.3 |
| go-linux, with its JIT for basic blocks | 94.7 | 95.4 | 96.7 | 128.6 | 96.3 | 94.1 |
| blood-linux without translation | 38.6 | 38.6 | 38.5 | 71.1 | 40.5 | 38.7 |
| unkernel in Node.js, without its JIT | 166.0 | 159.6 | 157.9 | 195.2 | 160.1 | 163.9 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6125.5 | 2264.8 | 301.4 | 1130.9 | 4753.3 | 1430.9 |
| unkernel in Node.js, with its JIT | 47201.8 | 16489.1 | 1541.7 | 3056.2 | 32640.1 | 5316.4 |
| go-linux, with its JIT for basic blocks | 8824.3 | 3277.2 | 512.9 | 2079.9 | 7354.3 | 2180.3 |
| blood-linux without translation | 72981.3 | 19661.0 | 769.5 | 11207.3 | 54795.9 | 30906.6 |
| unkernel in Node.js, without its JIT | 120041.6 | 32475.0 | 1540.5 | 17881.9 | 90169.7 | 48403.1 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.25 | 0.25 | 2.85 |
| A native process: BusyBox sh answers | 0.17 | 0.20 | 2.99 |
| blood-linux from a snapshot: its shell answers | 1.06 | 2.13 | 12.39 |
| blood-linux boots: its shell answers | 24.18 | 26.17 | 45.75 |
| unkernel boots: its shell answers | 211.61 | 264.00 | 196.90 |
| go-linux boots: its shell answers | 208.72 | 212.45 | 93.25 |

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
