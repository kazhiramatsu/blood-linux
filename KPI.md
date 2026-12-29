# KPIs (8775f6a)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3460 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.35 | 0.33 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.23 | 0.22 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.71 | 0.71 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.60 | 0.57 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.75 | 0.74 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.71 | 0.70 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.21 | 0.22 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 6.19 | 3.80 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 1.06 | 0.63 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 9.44 | 9.00 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.11 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 24.18 | 11.29 | ✅ |
| record | First boot (ms) | at most 20 | — | 14.62 | — |
| record | Size of a snapshot (MB) | at most 16 | 16.74 | 24.94 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | — | 14.87 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.15 | 0.18 | 0.24 | 0.33 | 0.17 | 0.31 |
| go-linux | 0.67 | 0.64 | 0.34 | 0.48 | 0.68 | 0.71 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 371.0 | 153.3 | 17.8 | 107.6 | 250.8 | 73.4 |
| unkernel in Node.js, with its JIT | 2547.6 | 863.0 | 73.0 | 324.0 | 1434.8 | 237.1 |
| go-linux, with its JIT for basic blocks | 556.7 | 239.9 | 52.0 | 224.8 | 370.2 | 103.7 |
| blood-linux without translation | 4866.6 | 1315.2 | 49.9 | 684.5 | 3224.8 | 1535.6 |
| unkernel in Node.js, without its JIT | 6648.2 | 1823.3 | 85.6 | 927.7 | 4576.8 | 2111.9 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 40.9 | 38.4 | 38.2 | 74.1 | 43.1 | 38.4 |
| unkernel in Node.js, with its JIT | 196.6 | 197.4 | 196.0 | 237.7 | 199.6 | 195.7 |
| go-linux, with its JIT for basic blocks | 95.6 | 95.4 | 97.4 | 129.3 | 97.5 | 94.4 |
| blood-linux without translation | 34.8 | 35.0 | 34.7 | 68.6 | 37.0 | 35.0 |
| unkernel in Node.js, without its JIT | 160.0 | 162.0 | 159.6 | 187.8 | 163.7 | 158.4 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6014.5 | 2240.3 | 247.3 | 1099.3 | 4725.7 | 1428.3 |
| unkernel in Node.js, with its JIT | 47140.4 | 16491.8 | 1551.9 | 3088.5 | 32647.5 | 5313.0 |
| go-linux, with its JIT for basic blocks | 8817.0 | 3275.2 | 514.3 | 2080.9 | 7355.1 | 2173.6 |
| blood-linux without translation | 72911.8 | 19630.9 | 768.8 | 11207.4 | 54741.6 | 30902.7 |
| unkernel in Node.js, without its JIT | 120101.6 | 32500.0 | 1606.0 | 17899.4 | 90213.6 | 48439.5 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.24 | 0.24 | 2.98 |
| A native process: BusyBox sh answers | 0.17 | 0.20 | 2.98 |
| blood-linux from a snapshot: its shell answers | 0.63 | 1.56 | 9.00 |
| blood-linux boots: its shell answers | 11.29 | 11.66 | 36.99 |
| blood-linux boots for the first time: its shell answers | 14.62 | 15.18 | 36.68 |
| unkernel boots: its shell answers | 198.70 | 250.99 | 201.79 |
| go-linux boots: its shell answers | 191.47 | 195.28 | 94.25 |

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
| `snapshot.disk.mb` | Room for a snapshot on the disk (MB) | What that file takes there. Long parts of it that are 0 are not stored |
