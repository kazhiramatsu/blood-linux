# KPIs (01a1289)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3460 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.33 | 0.33 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.22 | 0.22 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.71 | 0.70 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.57 | 0.56 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.74 | 0.73 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.70 | 0.69 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.20 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 3.80 | 3.65 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.63 | 0.66 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.27 | 7.74 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.05 | ✅ |
| goal | Boot (ms) | at most 20 | 11.29 | 10.66 | ✅ |
| record | First boot (ms) | at most 20 | 14.62 | 14.01 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.02 | 25.30 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.97 | 15.00 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.15 | 0.18 | 0.23 | 0.33 | 0.18 | 0.31 |
| go-linux | 0.69 | 0.63 | 0.31 | 0.48 | 0.69 | 0.70 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 376.2 | 152.2 | 17.2 | 107.9 | 254.6 | 73.4 |
| unkernel in Node.js, with its JIT | 2549.0 | 869.2 | 74.0 | 324.9 | 1453.7 | 235.7 |
| go-linux, with its JIT for basic blocks | 548.0 | 240.4 | 54.6 | 223.4 | 370.5 | 104.8 |
| blood-linux without translation | 4870.9 | 1319.9 | 49.2 | 665.9 | 3261.4 | 1444.7 |
| unkernel in Node.js, without its JIT | 6679.7 | 1817.4 | 86.3 | 927.2 | 4593.9 | 2114.6 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.8 | 34.3 | 34.0 | 69.9 | 39.0 | 34.3 |
| unkernel in Node.js, with its JIT | 196.6 | 204.6 | 195.4 | 227.6 | 205.7 | 197.0 |
| go-linux, with its JIT for basic blocks | 95.1 | 94.9 | 96.7 | 128.6 | 97.0 | 94.3 |
| blood-linux without translation | 34.9 | 30.6 | 30.6 | 64.2 | 34.8 | 30.6 |
| unkernel in Node.js, without its JIT | 161.5 | 164.7 | 163.4 | 183.5 | 162.7 | 166.9 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6027.2 | 2222.6 | 243.4 | 1091.4 | 4707.9 | 1428.3 |
| unkernel in Node.js, with its JIT | 47193.9 | 16518.2 | 1562.5 | 3088.6 | 33127.2 | 5353.4 |
| go-linux, with its JIT for basic blocks | 8825.9 | 3264.6 | 516.8 | 2074.2 | 7358.5 | 2188.4 |
| blood-linux without translation | 73001.1 | 19640.8 | 761.6 | 10997.9 | 54875.9 | 30678.7 |
| unkernel in Node.js, without its JIT | 120094.3 | 32464.0 | 1586.6 | 17924.6 | 90219.9 | 48423.5 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.26 | 0.26 | 2.84 |
| A native process: BusyBox sh answers | 0.18 | 0.21 | 2.84 |
| blood-linux from a snapshot: its shell answers | 0.66 | 1.42 | 7.74 |
| blood-linux boots: its shell answers | 10.66 | 11.13 | 32.78 |
| blood-linux boots for the first time: its shell answers | 14.01 | 14.57 | 32.52 |
| unkernel boots: its shell answers | 211.67 | 260.30 | 200.97 |
| go-linux boots: its shell answers | 198.62 | 202.06 | 93.71 |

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
