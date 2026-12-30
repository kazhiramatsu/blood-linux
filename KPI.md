# KPIs (7952c74)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.33 | 0.33 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.18 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.66 | 0.67 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.50 | 0.51 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.68 | 0.68 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.63 | 0.63 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.30 | 0.29 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.20 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.53 | 2.45 | ✅ |
| goal | Start from a snapshot (ms) | at most 2 | 1.00 | 0.86 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.36 | 7.93 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 19.98 | 19.07 | ✅ |
| record | First boot (ms) | at most 20 | 24.43 | 23.18 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.02 | 24.77 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.95 | 14.93 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.11 | 0.23 | 0.33 | 0.15 | 0.24 |
| go-linux | 0.67 | 0.63 | 0.25 | 0.44 | 0.64 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 545.9 | 220.0 | 38.4 | 111.7 | 373.6 | 88.3 |
| unkernel in Node.js, with its JIT | 4624.7 | 1919.4 | 169.7 | 338.6 | 2491.9 | 367.4 |
| go-linux, with its JIT for basic blocks | 819.1 | 351.6 | 156.7 | 253.6 | 583.8 | 152.2 |
| blood-linux without translation | 6127.6 | 1677.6 | 94.8 | 818.0 | 4040.5 | 2091.5 |
| unkernel in Node.js, without its JIT | 9074.0 | 2625.4 | 182.3 | 1235.1 | 6176.6 | 3116.9 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.6 | 34.4 | 34.1 | 70.0 | 39.1 | 34.3 |
| unkernel in Node.js, with its JIT | 200.2 | 195.4 | 195.6 | 241.4 | 200.5 | 195.0 |
| go-linux, with its JIT for basic blocks | 95.2 | 95.1 | 94.8 | 128.7 | 97.0 | 94.5 |
| blood-linux without translation | 34.6 | 32.4 | 30.3 | 63.9 | 34.7 | 30.4 |
| unkernel in Node.js, without its JIT | 163.4 | 158.1 | 159.2 | 193.9 | 157.9 | 158.5 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6019.2 | 2215.4 | 239.6 | 1086.9 | 4758.5 | 1427.1 |
| unkernel in Node.js, with its JIT | 48189.3 | 16614.1 | 1503.3 | 3099.6 | 33081.1 | 5333.5 |
| go-linux, with its JIT for basic blocks | 8872.2 | 3257.8 | 498.9 | 2035.4 | 7339.3 | 2163.9 |
| blood-linux without translation | 72341.0 | 19458.5 | 746.9 | 10954.4 | 54329.4 | 30705.0 |
| unkernel in Node.js, without its JIT | 120210.0 | 32572.4 | 1689.7 | 18014.7 | 90342.8 | 48539.0 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.52 | 0.52 | — |
| A native process: BusyBox sh answers | 0.35 | 0.43 | — |
| blood-linux from a snapshot: its shell answers | 0.86 | 2.19 | 7.93 |
| blood-linux boots: its shell answers | 19.07 | 20.08 | 32.73 |
| blood-linux boots for the first time: its shell answers | 23.18 | 24.12 | 32.47 |
| unkernel boots: its shell answers | 308.31 | 366.76 | 194.85 |
| go-linux boots: its shell answers | 311.77 | 317.94 | 93.68 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `host` | Processor of the host | The part number that Linux reports. GitHub's hosts differ in speed, so times are compared with the latest earlier commit measured on the same processor |
| `correct` | Wrong results | How often the output of a workload differs between blood-linux, unkernel and go-linux |
| `boots` | Failed boots | Of 40 boots, half of them with random addresses and every other one with code from an earlier boot, those that did not get to a shell and a clean end. One more machine has to show what is typed, and what a program writes, before the line ends |
| `cpu` | Failed processor tests | Of 7 tests that compare translated code with the processor itself: every instruction on registers, every load and store, those that fail, code that has moved, random sequences, compiled functions, and whole programs whose pages move while they run |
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
