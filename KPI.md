# KPIs (f90dd0a)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.34 | 0.34 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.18 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.65 | 0.66 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.49 | 0.50 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.67 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.63 | 0.62 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.30 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.57 | 2.60 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.93 | 0.94 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.53 | 8.38 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 19.39 | 19.61 | ✅ |
| record | First boot (ms) | at most 20 | 24.11 | 24.19 | — |
| record | Size of a snapshot (MB) | at most 16 | 24.77 | 25.03 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.95 | 14.98 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.13 | 0.22 | 0.34 | 0.14 | 0.24 |
| go-linux | 0.66 | 0.62 | 0.26 | 0.44 | 0.63 | 0.56 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 547.7 | 221.7 | 39.7 | 113.3 | 366.9 | 88.5 |
| unkernel in Node.js, with its JIT | 4559.1 | 1744.4 | 180.9 | 338.1 | 2620.2 | 368.3 |
| go-linux, with its JIT for basic blocks | 825.9 | 360.2 | 153.8 | 257.3 | 585.1 | 156.6 |
| blood-linux without translation | 6111.8 | 1659.3 | 91.5 | 818.1 | 4049.3 | 2093.9 |
| unkernel in Node.js, without its JIT | 9143.9 | 2742.6 | 185.4 | 1240.1 | 6233.9 | 3146.3 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.4 | 34.3 | 70.2 | 39.2 | 34.3 |
| unkernel in Node.js, with its JIT | 201.8 | 204.4 | 200.0 | 224.1 | 202.1 | 203.7 |
| go-linux, with its JIT for basic blocks | 95.3 | 95.6 | 95.6 | 129.0 | 97.4 | 94.3 |
| blood-linux without translation | 34.7 | 32.4 | 30.3 | 63.9 | 34.7 | 30.4 |
| unkernel in Node.js, without its JIT | 157.5 | 162.1 | 167.1 | 198.0 | 162.0 | 157.9 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6033.5 | 2223.5 | 240.2 | 1090.1 | 4698.5 | 1427.1 |
| unkernel in Node.js, with its JIT | 48584.7 | 16817.6 | 1528.7 | 3048.4 | 34124.3 | 5309.0 |
| go-linux, with its JIT for basic blocks | 8884.7 | 3268.6 | 516.7 | 2057.5 | 7355.5 | 2176.4 |
| blood-linux without translation | 72339.4 | 19458.4 | 747.0 | 10954.6 | 54352.7 | 30705.0 |
| unkernel in Node.js, without its JIT | 120148.2 | 32474.1 | 1559.6 | 17899.5 | 90195.7 | 48427.6 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.58 | 0.58 | — |
| A native process: BusyBox sh answers | 0.36 | 0.44 | — |
| blood-linux from a snapshot: its shell answers | 0.94 | 2.40 | 8.38 |
| blood-linux boots: its shell answers | 19.61 | 20.55 | 32.93 |
| blood-linux boots for the first time: its shell answers | 24.19 | 25.13 | 32.63 |
| unkernel boots: its shell answers | 317.79 | 382.78 | 195.33 |
| go-linux boots: its shell answers | 320.91 | 326.27 | 93.75 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `host` | Processor of the host | The ARM part number or x86-64 model name reported by Linux. Speed ratios are compared with the latest earlier commit measured on the same processor |
| `correct` | Wrong results | How often the output of a workload differs between blood-linux, unkernel and go-linux |
| `boots` | Failed boots | Of 40 boots, half of them with random addresses and every other one with code from an earlier boot, those that did not get to a shell and a clean end. One more machine has to show what is typed, and what a program writes, before the line ends, others have to read and write disks correctly, two have to reach each other through the network, and two through AF_VSOCK |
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
