# KPIs (5102705)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3460 | 3460 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.35 | 0.35 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.23 | 0.23 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.70 | 0.71 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.60 | 0.60 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.75 | 0.75 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.71 | 0.71 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.36 | 0.36 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.25 | 0.25 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.19 | 0.19 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 7.91 | 6.87 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 1.29 | 1.13 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 13.04 | 12.81 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.11 | 0.12 | ✅ |
| goal | Boot (ms) | at most 20 | 23.81 | 23.41 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 19.15 | 19.25 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.15 | 0.18 | 0.29 | 0.35 | 0.18 | 0.31 |
| go-linux | 0.71 | 0.64 | 0.40 | 0.53 | 0.67 | 0.70 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 391.6 | 156.4 | 21.2 | 114.3 | 250.9 | 73.5 |
| unkernel in Node.js, with its JIT | 2536.9 | 865.8 | 73.2 | 325.2 | 1420.6 | 235.3 |
| go-linux, with its JIT for basic blocks | 549.6 | 243.7 | 53.1 | 217.3 | 371.8 | 104.3 |
| blood-linux without translation | 4954.8 | 1365.5 | 51.6 | 690.2 | 3281.7 | 1499.2 |
| unkernel in Node.js, without its JIT | 6655.6 | 1815.2 | 84.3 | 926.5 | 4573.0 | 2112.1 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 45.9 | 45.8 | 45.9 | 81.7 | 48.2 | 46.1 |
| unkernel in Node.js, with its JIT | 195.8 | 205.6 | 198.5 | 225.3 | 199.2 | 196.9 |
| go-linux, with its JIT for basic blocks | 95.3 | 95.5 | 97.0 | 129.5 | 97.1 | 94.5 |
| blood-linux without translation | 38.6 | 38.6 | 38.6 | 71.1 | 40.5 | 38.7 |
| unkernel in Node.js, without its JIT | 165.5 | 164.5 | 165.8 | 185.0 | 163.4 | 163.7 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6131.1 | 2262.6 | 304.1 | 1130.0 | 4719.8 | 1430.8 |
| unkernel in Node.js, with its JIT | 47078.7 | 16487.9 | 1562.3 | 3078.7 | 32591.7 | 5314.8 |
| go-linux, with its JIT for basic blocks | 8881.0 | 3270.1 | 517.0 | 2071.5 | 7340.5 | 2177.1 |
| blood-linux without translation | 73057.1 | 19668.8 | 768.3 | 11207.3 | 54854.0 | 30902.1 |
| unkernel in Node.js, without its JIT | 120047.8 | 32455.5 | 1558.7 | 17905.2 | 90194.9 | 48402.9 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.24 | 0.24 | 2.85 |
| A native process: BusyBox sh answers | 0.16 | 0.19 | 2.85 |
| blood-linux from a snapshot: its shell answers | 1.13 | 2.13 | 12.81 |
| blood-linux boots: its shell answers | 23.41 | 24.97 | 45.80 |
| unkernel boots: its shell answers | 200.48 | 252.63 | 195.54 |
| go-linux boots: its shell answers | 198.59 | 202.65 | 94.28 |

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
