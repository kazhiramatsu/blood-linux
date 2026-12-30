# KPIs (05bac51)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3460 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.34 | 0.33 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.18 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.66 | 0.67 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.51 | 0.50 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.68 | 0.69 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.64 | 0.64 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.20 | 0.20 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.86 | 2.71 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 1.06 | 0.98 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 7.74 | 8.62 | ❌ worse than before |
| **must** | Boot vs unkernel | below 1 | 0.07 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 20.69 | 19.24 | ✅ |
| record | First boot (ms) | at most 20 | 25.12 | 23.51 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.30 | 24.77 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 15.00 | 14.93 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.12 | 0.22 | 0.33 | 0.14 | 0.24 |
| go-linux | 0.67 | 0.60 | 0.24 | 0.44 | 0.64 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 546.2 | 220.3 | 40.2 | 112.1 | 371.9 | 88.7 |
| unkernel in Node.js, with its JIT | 4616.8 | 1800.9 | 179.1 | 336.4 | 2582.3 | 371.6 |
| go-linux, with its JIT for basic blocks | 817.5 | 365.4 | 167.1 | 256.0 | 576.8 | 153.8 |
| blood-linux without translation | 6208.7 | 1705.5 | 95.6 | 827.2 | 4092.8 | 2089.8 |
| unkernel in Node.js, without its JIT | 9032.8 | 2696.7 | 181.7 | 1241.2 | 6202.8 | 3126.4 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 37.1 | 34.7 | 34.4 | 70.2 | 39.5 | 34.6 |
| unkernel in Node.js, with its JIT | 204.6 | 202.9 | 196.3 | 226.0 | 204.9 | 195.4 |
| go-linux, with its JIT for basic blocks | 94.9 | 95.1 | 95.5 | 128.6 | 97.1 | 94.2 |
| blood-linux without translation | 35.2 | 30.8 | 30.8 | 64.4 | 35.2 | 31.0 |
| unkernel in Node.js, without its JIT | 156.8 | 157.0 | 158.2 | 190.4 | 158.8 | 163.2 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6045.7 | 2224.0 | 242.2 | 1086.3 | 4750.7 | 1428.1 |
| unkernel in Node.js, with its JIT | 47589.2 | 16691.6 | 1546.2 | 3076.5 | 33706.6 | 5306.5 |
| go-linux, with its JIT for basic blocks | 8876.9 | 3268.4 | 501.3 | 2046.7 | 7350.3 | 2164.1 |
| blood-linux without translation | 73112.9 | 19668.9 | 762.0 | 10995.5 | 54902.1 | 30712.0 |
| unkernel in Node.js, without its JIT | 120061.5 | 32469.2 | 1590.3 | 17915.8 | 90268.7 | 48455.2 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.51 | 0.51 | 2.85 |
| A native process: BusyBox sh answers | 0.36 | 0.44 | 2.85 |
| blood-linux from a snapshot: its shell answers | 0.98 | 2.31 | 8.62 |
| blood-linux boots: its shell answers | 19.24 | 20.08 | 33.03 |
| blood-linux boots for the first time: its shell answers | 23.51 | 24.42 | 32.78 |
| unkernel boots: its shell answers | 306.87 | 366.48 | 205.09 |
| go-linux boots: its shell answers | 297.66 | 303.62 | 93.72 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `host` | Processor of the host | The part number that Linux reports. GitHub's hosts differ in speed, so times are compared with the latest earlier commit measured on the same processor |
| `correct` | Wrong results | How often the output of a workload differs between blood-linux, unkernel and go-linux |
| `boots` | Failed boots | Of 40 boots, half of them with random addresses and every other one with code from an earlier boot, those that did not get to a shell and a clean end. One more machine has to show what is typed, and what a program writes, before the line ends |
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
