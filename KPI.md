# KPIs (86387c1)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.34 | 0.34 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.18 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.66 | 0.67 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.50 | 0.50 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.67 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.62 | 0.63 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.60 | 2.55 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.94 | 0.87 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.38 | 8.33 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 19.61 | 18.48 | ✅ |
| record | First boot (ms) | at most 20 | 24.19 | 22.96 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.03 | 25.02 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.98 | 14.98 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.13 | 0.21 | 0.34 | 0.14 | 0.24 |
| go-linux | 0.67 | 0.63 | 0.24 | 0.44 | 0.63 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 549.1 | 221.5 | 37.0 | 112.9 | 365.8 | 88.6 |
| unkernel in Node.js, with its JIT | 4645.1 | 1711.6 | 173.5 | 336.3 | 2556.1 | 365.6 |
| go-linux, with its JIT for basic blocks | 822.2 | 352.3 | 152.2 | 254.0 | 581.6 | 153.5 |
| blood-linux without translation | 6089.1 | 1660.0 | 93.5 | 816.8 | 4066.6 | 2091.0 |
| unkernel in Node.js, without its JIT | 9069.1 | 2655.5 | 178.5 | 1237.7 | 6215.2 | 3119.8 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.4 | 34.3 | 70.0 | 39.0 | 34.3 |
| unkernel in Node.js, with its JIT | 201.1 | 196.9 | 204.1 | 228.3 | 206.4 | 198.0 |
| go-linux, with its JIT for basic blocks | 95.2 | 95.0 | 95.5 | 128.5 | 97.2 | 94.1 |
| blood-linux without translation | 34.7 | 32.4 | 30.3 | 63.9 | 34.7 | 30.4 |
| unkernel in Node.js, without its JIT | 160.8 | 161.2 | 159.5 | 184.1 | 165.9 | 165.6 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6034.3 | 2225.2 | 240.8 | 1090.2 | 4698.7 | 1427.1 |
| unkernel in Node.js, with its JIT | 48172.8 | 16546.9 | 1581.7 | 3080.9 | 33886.3 | 5334.9 |
| go-linux, with its JIT for basic blocks | 8890.1 | 3295.5 | 524.8 | 2050.5 | 7362.0 | 2186.0 |
| blood-linux without translation | 72338.7 | 19460.0 | 744.1 | 10953.8 | 54327.6 | 30704.1 |
| unkernel in Node.js, without its JIT | 120117.5 | 32494.9 | 1579.2 | 17923.2 | 90216.9 | 48443.4 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.52 | 0.52 | — |
| A native process: BusyBox sh answers | 0.34 | 0.42 | — |
| blood-linux from a snapshot: its shell answers | 0.87 | 2.20 | 8.33 |
| blood-linux boots: its shell answers | 18.48 | 19.58 | 32.87 |
| blood-linux boots for the first time: its shell answers | 22.96 | 23.99 | 32.69 |
| unkernel boots: its shell answers | 301.66 | 359.91 | 195.62 |
| go-linux boots: its shell answers | 299.12 | 304.90 | 93.85 |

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
