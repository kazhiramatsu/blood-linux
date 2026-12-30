# KPIs (c8b7e89)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.33 | 0.34 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.18 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.67 | 0.66 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.50 | 0.50 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.69 | 0.69 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.64 | 0.63 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.20 | 0.20 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.71 | 2.38 | ✅ |
| goal | Start from a snapshot (ms) | at most 2 | 0.98 | 1.06 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.62 | 8.33 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 19.24 | 19.60 | ✅ |
| record | First boot (ms) | at most 20 | 23.51 | 24.01 | — |
| record | Size of a snapshot (MB) | at most 16 | 24.77 | 25.02 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.93 | 14.97 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.11 | 0.11 | 0.21 | 0.34 | 0.15 | 0.24 |
| go-linux | 0.66 | 0.61 | 0.24 | 0.44 | 0.64 | 0.57 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 548.7 | 222.3 | 39.0 | 114.8 | 376.4 | 89.4 |
| unkernel in Node.js, with its JIT | 4966.3 | 1938.2 | 186.5 | 341.4 | 2494.1 | 374.0 |
| go-linux, with its JIT for basic blocks | 831.8 | 366.2 | 164.1 | 260.6 | 585.0 | 156.3 |
| blood-linux without translation | 6289.4 | 1728.0 | 94.4 | 830.2 | 4139.4 | 2102.8 |
| unkernel in Node.js, without its JIT | 9155.5 | 2729.2 | 186.0 | 1249.7 | 6284.2 | 3158.8 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.5 | 34.3 | 70.1 | 39.3 | 34.4 |
| unkernel in Node.js, with its JIT | 198.0 | 196.0 | 197.3 | 225.4 | 199.3 | 194.4 |
| go-linux, with its JIT for basic blocks | 94.8 | 95.1 | 95.2 | 128.1 | 96.6 | 94.2 |
| blood-linux without translation | 35.1 | 32.9 | 30.8 | 64.3 | 35.1 | 30.8 |
| unkernel in Node.js, without its JIT | 164.8 | 163.9 | 158.5 | 184.7 | 157.7 | 157.7 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6018.7 | 2218.4 | 241.8 | 1087.2 | 4759.8 | 1428.1 |
| unkernel in Node.js, with its JIT | 48764.7 | 16699.0 | 1592.5 | 3071.0 | 32504.2 | 5308.2 |
| go-linux, with its JIT for basic blocks | 8884.7 | 3313.8 | 522.8 | 2058.2 | 7363.5 | 2184.1 |
| blood-linux without translation | 73113.5 | 19668.7 | 761.8 | 10996.0 | 54927.1 | 30712.4 |
| unkernel in Node.js, without its JIT | 120066.4 | 32476.5 | 1577.3 | 17914.8 | 90232.7 | 48442.8 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.72 | 0.72 | 2.97 |
| A native process: BusyBox sh answers | 0.44 | 0.56 | 2.97 |
| blood-linux from a snapshot: its shell answers | 1.06 | 2.82 | 8.33 |
| blood-linux boots: its shell answers | 19.60 | 20.59 | 32.96 |
| blood-linux boots for the first time: its shell answers | 24.01 | 25.01 | 32.67 |
| unkernel boots: its shell answers | 334.40 | 403.60 | 198.64 |
| go-linux boots: its shell answers | 356.27 | 361.97 | 93.43 |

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
| `start.ratio` | Start from a snapshot vs a native process | Time from starting blood-linux until its shell has answered, divided by the same for BusyBox sh as a native process. Medians of 200, taken by turns |
| `start.ms` | Start from a snapshot (ms) | The same time for blood-linux alone |
| `start.mb` | Peak memory of a machine from a snapshot (MB) | Maximum RSS of that process, which includes pages that machines share |
| `boot.ratio` | Boot vs unkernel | Time from starting the program until the shell of a machine that boots has answered, divided by the same for unkernel |
| `boot.ms` | Boot (ms) | The same time for blood-linux alone. The code that the first machine has translated is kept for the others |
| `boot.first.ms` | First boot (ms) | The same time for a machine that finds no code from an earlier one and translates all of it |
| `snapshot.mb` | Size of a snapshot (MB) | The file with a machine whose shell waits for its first command |
| `snapshot.disk.mb` | Room for a snapshot on the disk (MB) | What that file takes there. Long parts of it that are 0 are not stored |
