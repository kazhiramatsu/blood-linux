# KPIs (2d63444)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.34 | 0.34 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.18 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.66 | 0.68 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.51 | 0.51 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.66 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.62 | 0.63 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.29 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.20 | 0.20 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.58 | 2.51 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 1.07 | 0.83 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.22 | 8.32 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 20.32 | 18.57 | ✅ |
| record | First boot (ms) | at most 20 | 25.22 | 22.51 | — |
| record | Size of a snapshot (MB) | at most 16 | 24.77 | 25.03 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.93 | 15.02 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.12 | 0.22 | 0.34 | 0.15 | 0.24 |
| go-linux | 0.68 | 0.63 | 0.24 | 0.45 | 0.64 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 550.8 | 221.7 | 38.6 | 113.9 | 367.0 | 88.5 |
| unkernel in Node.js, with its JIT | 4684.8 | 1792.6 | 172.2 | 334.8 | 2500.0 | 365.5 |
| go-linux, with its JIT for basic blocks | 815.1 | 352.4 | 158.7 | 253.9 | 577.7 | 151.7 |
| blood-linux without translation | 6100.3 | 1655.9 | 91.9 | 817.6 | 4043.2 | 2089.2 |
| unkernel in Node.js, without its JIT | 9078.1 | 2626.9 | 177.8 | 1308.0 | 6194.0 | 3119.8 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.5 | 34.2 | 70.1 | 39.2 | 34.4 |
| unkernel in Node.js, with its JIT | 203.4 | 196.1 | 202.3 | 238.7 | 197.7 | 193.6 |
| go-linux, with its JIT for basic blocks | 95.5 | 95.2 | 95.2 | 129.2 | 97.7 | 94.6 |
| blood-linux without translation | 34.7 | 30.3 | 30.3 | 63.8 | 34.8 | 30.4 |
| unkernel in Node.js, without its JIT | 162.6 | 158.2 | 163.6 | 185.6 | 158.8 | 159.9 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6034.4 | 2225.8 | 240.3 | 1089.0 | 4698.5 | 1427.1 |
| unkernel in Node.js, with its JIT | 47984.4 | 16599.7 | 1538.8 | 3041.1 | 32950.7 | 5311.1 |
| go-linux, with its JIT for basic blocks | 8881.0 | 3259.9 | 510.7 | 2046.3 | 7354.9 | 2174.1 |
| blood-linux without translation | 72346.1 | 19459.8 | 745.8 | 10952.4 | 54366.6 | 30704.0 |
| unkernel in Node.js, without its JIT | 120197.0 | 32601.4 | 1682.7 | 18005.9 | 90257.7 | 48541.9 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.49 | 0.49 | — |
| A native process: BusyBox sh answers | 0.33 | 0.40 | — |
| blood-linux from a snapshot: its shell answers | 0.83 | 2.09 | 8.32 |
| blood-linux boots: its shell answers | 18.57 | 19.22 | 32.96 |
| blood-linux boots for the first time: its shell answers | 22.51 | 23.49 | 32.71 |
| unkernel boots: its shell answers | 293.50 | 366.03 | 198.74 |
| go-linux boots: its shell answers | 285.54 | 291.75 | 94.06 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `host` | Processor of the host | The part number that Linux reports. GitHub's hosts differ in speed, so times are compared with the latest earlier commit measured on the same processor |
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
