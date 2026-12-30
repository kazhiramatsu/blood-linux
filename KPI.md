# KPIs (d50606d)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.33 | 0.33 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.18 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.67 | 0.67 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.51 | 0.51 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.68 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.63 | 0.63 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.29 | 0.30 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.20 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.45 | 2.51 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.86 | 0.87 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 7.93 | 8.14 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 19.07 | 19.16 | ✅ |
| record | First boot (ms) | at most 20 | 23.18 | 23.30 | — |
| record | Size of a snapshot (MB) | at most 16 | 24.77 | 24.77 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.93 | 14.95 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.12 | 0.23 | 0.33 | 0.14 | 0.24 |
| go-linux | 0.67 | 0.63 | 0.25 | 0.44 | 0.64 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 549.0 | 221.6 | 37.6 | 112.8 | 368.4 | 87.9 |
| unkernel in Node.js, with its JIT | 4703.0 | 1837.8 | 165.4 | 337.4 | 2547.2 | 368.1 |
| go-linux, with its JIT for basic blocks | 820.3 | 354.1 | 150.2 | 257.1 | 575.8 | 151.9 |
| blood-linux without translation | 6114.6 | 1666.8 | 91.0 | 818.1 | 4038.8 | 2091.8 |
| unkernel in Node.js, without its JIT | 9079.2 | 2657.7 | 179.6 | 1240.4 | 6214.6 | 3125.3 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.4 | 34.3 | 70.1 | 39.0 | 34.4 |
| unkernel in Node.js, with its JIT | 199.4 | 199.1 | 200.3 | 231.9 | 198.9 | 204.1 |
| go-linux, with its JIT for basic blocks | 94.9 | 94.4 | 95.2 | 128.9 | 96.7 | 94.4 |
| blood-linux without translation | 34.6 | 32.3 | 30.2 | 63.9 | 34.6 | 30.3 |
| unkernel in Node.js, without its JIT | 160.8 | 159.9 | 158.0 | 184.0 | 158.9 | 157.6 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6038.3 | 2223.2 | 240.4 | 1088.9 | 4705.0 | 1427.0 |
| unkernel in Node.js, with its JIT | 48818.9 | 16846.5 | 1483.0 | 3042.2 | 33349.7 | 5303.4 |
| go-linux, with its JIT for basic blocks | 8951.9 | 3288.1 | 516.8 | 2046.3 | 7358.4 | 2179.0 |
| blood-linux without translation | 72337.9 | 19459.5 | 746.0 | 10953.5 | 54362.7 | 30704.2 |
| unkernel in Node.js, without its JIT | 120094.3 | 32494.9 | 1573.1 | 17905.1 | 90220.6 | 48447.7 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.55 | 0.55 | — |
| A native process: BusyBox sh answers | 0.35 | 0.42 | — |
| blood-linux from a snapshot: its shell answers | 0.87 | 2.24 | 8.14 |
| blood-linux boots: its shell answers | 19.16 | 20.29 | 32.84 |
| blood-linux boots for the first time: its shell answers | 23.30 | 24.29 | 32.60 |
| unkernel boots: its shell answers | 305.31 | 380.86 | 200.76 |
| go-linux boots: its shell answers | 319.97 | 325.26 | 93.55 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `host` | Processor of the host | The part number that Linux reports. GitHub's hosts differ in speed, so times are compared with the latest earlier commit measured on the same processor |
| `correct` | Wrong results | How often the output of a workload differs between blood-linux, unkernel and go-linux |
| `boots` | Failed boots | Of 40 boots, half of them with random addresses and every other one with code from an earlier boot, those that did not get to a shell and a clean end. One more machine has to show what is typed, and what a program writes, before the line ends |
| `cpu` | Failed processor tests | Of 8 tests that compare translated code with the processor itself: every instruction on registers, every load and store, those that fail, code that has moved, random sequences, flags across branches, compiled functions, and whole programs whose pages move while they run |
| `time.worst` | Run time vs unkernel (worst) | Worst time ratio among the workloads. Both sides translate the guest's code at run time |
| `time.mean` | Run time vs unkernel (mean) | Geometric mean of the same ratios |
| `golinux.time.worst` | Run time vs go-linux (worst) | Worst time ratio among the workloads to go-linux with its JIT for basic blocks. Below 1, blood-linux is faster in every one of them |
| `golinux.time.mean` | Run time vs go-linux (mean) | Geometric mean of the same ratios |
| `emulator.time.worst` | Run time vs unkernel, both interpreting (worst) | Worst time ratio when neither side translates the guest's code. This compares the code of wasm2blood with that of V8 |
| `emulator.time.mean` | Run time vs unkernel, both interpreting (mean) | Geometric mean of the same ratios |
| `memory.worst` | Peak memory vs unkernel (worst) | Worst ratio of the maximum RSS of the process that holds the machine |
| `memory.mean` | Peak memory vs unkernel (mean) | Geometric mean of the same ratios |
| `instructions.mean` | Instructions vs unkernel (mean) | Geometric mean of the ratios of instructions in user mode, boot not included |
| `start.ratio` | Start from a snapshot vs a native process | Time from starting blood-linux until its shell has answered, divided by the same for BusyBox sh as a native process, which is the guest's own BusyBox on ARM and the host's elsewhere. Medians of 200, taken by turns |
| `start.ms` | Start from a snapshot (ms) | The same time for blood-linux alone |
| `start.mb` | Peak memory of a machine from a snapshot (MB) | Maximum RSS of that process, which includes pages that machines share |
| `boot.ratio` | Boot vs unkernel | Time from starting the program until the shell of a machine that boots has answered, divided by the same for unkernel |
| `boot.ms` | Boot (ms) | The same time for blood-linux alone. The code that the first machine has translated is kept for the others |
| `boot.first.ms` | First boot (ms) | The same time for a machine that finds no code from an earlier one and translates all of it |
| `snapshot.mb` | Size of a snapshot (MB) | The file with a machine whose shell waits for its first command |
| `snapshot.disk.mb` | Room for a snapshot on the disk (MB) | What that file takes there. Long parts of it that are 0 are not stored |
