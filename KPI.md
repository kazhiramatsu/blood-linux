# KPIs (79e0132)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3460 | 3460 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.33 | 0.34 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.22 | 0.22 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.71 | 0.70 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.57 | 0.56 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.74 | 0.73 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.70 | 0.70 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.22 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 3.80 | 4.23 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.63 | 0.80 | ❌ worse than before |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 9.00 | 8.99 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 11.29 | 12.41 | ✅ |
| record | First boot (ms) | at most 20 | 14.62 | 16.10 | — |
| record | Size of a snapshot (MB) | at most 16 | 24.94 | 25.21 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.87 | 14.92 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.15 | 0.18 | 0.22 | 0.34 | 0.18 | 0.31 |
| go-linux | 0.68 | 0.63 | 0.32 | 0.49 | 0.68 | 0.70 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 376.2 | 154.7 | 17.8 | 109.7 | 254.2 | 73.6 |
| unkernel in Node.js, with its JIT | 2538.9 | 873.5 | 81.3 | 324.6 | 1441.2 | 235.9 |
| go-linux, with its JIT for basic blocks | 554.5 | 247.2 | 56.2 | 225.0 | 376.4 | 104.5 |
| blood-linux without translation | 4867.6 | 1315.8 | 50.1 | 680.7 | 3223.7 | 1537.9 |
| unkernel in Node.js, without its JIT | 6668.6 | 1820.2 | 86.7 | 931.7 | 4587.4 | 2115.1 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.6 | 34.3 | 34.0 | 69.7 | 39.0 | 34.0 |
| unkernel in Node.js, with its JIT | 197.6 | 201.6 | 211.3 | 225.7 | 211.9 | 198.3 |
| go-linux, with its JIT for basic blocks | 94.9 | 95.1 | 96.5 | 128.3 | 96.9 | 94.1 |
| blood-linux without translation | 35.0 | 30.6 | 30.6 | 64.4 | 35.0 | 30.7 |
| unkernel in Node.js, without its JIT | 165.8 | 158.5 | 169.8 | 188.7 | 165.8 | 159.7 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6025.6 | 2240.0 | 246.6 | 1099.5 | 4748.1 | 1428.2 |
| unkernel in Node.js, with its JIT | 46781.3 | 16524.4 | 1591.1 | 3082.3 | 32996.0 | 5345.9 |
| go-linux, with its JIT for basic blocks | 8868.6 | 3276.3 | 508.4 | 2070.4 | 7353.8 | 2174.3 |
| blood-linux without translation | 72918.1 | 19639.2 | 777.2 | 11215.9 | 54773.3 | 30911.2 |
| unkernel in Node.js, without its JIT | 120042.4 | 32477.1 | 1576.8 | 17909.0 | 90191.1 | 48448.8 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.27 | 0.27 | 2.72 |
| A native process: BusyBox sh answers | 0.19 | 0.22 | 2.99 |
| blood-linux from a snapshot: its shell answers | 0.80 | 2.17 | 8.99 |
| blood-linux boots: its shell answers | 12.41 | 13.17 | 32.71 |
| blood-linux boots for the first time: its shell answers | 16.10 | 16.89 | 32.36 |
| unkernel boots: its shell answers | 223.83 | 287.33 | 201.41 |
| go-linux boots: its shell answers | 283.36 | 288.78 | 93.73 |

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
