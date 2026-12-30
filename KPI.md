# KPIs (fcec6b2)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.34 | 0.34 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.18 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.67 | 0.65 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.51 | 0.49 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.67 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.63 | 0.63 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.30 | 0.30 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.49 | 2.57 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.89 | 0.93 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.28 | 8.53 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 18.81 | 19.39 | ✅ |
| record | First boot (ms) | at most 20 | 23.07 | 24.11 | — |
| record | Size of a snapshot (MB) | at most 16 | 24.77 | 24.77 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.95 | 14.95 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.11 | 0.13 | 0.21 | 0.34 | 0.14 | 0.24 |
| go-linux | 0.65 | 0.62 | 0.22 | 0.45 | 0.63 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 543.0 | 224.4 | 36.7 | 115.0 | 364.9 | 89.3 |
| unkernel in Node.js, with its JIT | 4776.1 | 1788.1 | 176.1 | 340.8 | 2584.2 | 370.1 |
| go-linux, with its JIT for basic blocks | 830.6 | 363.9 | 167.8 | 256.8 | 582.8 | 153.7 |
| blood-linux without translation | 6115.4 | 1669.4 | 93.7 | 818.5 | 4049.2 | 2092.5 |
| unkernel in Node.js, without its JIT | 9133.4 | 2756.2 | 180.4 | 1246.4 | 6209.7 | 3128.2 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.8 | 34.5 | 34.2 | 70.0 | 39.2 | 34.3 |
| unkernel in Node.js, with its JIT | 196.5 | 196.2 | 203.0 | 236.6 | 211.5 | 195.3 |
| go-linux, with its JIT for basic blocks | 95.3 | 95.3 | 94.9 | 129.2 | 97.2 | 94.0 |
| blood-linux without translation | 34.7 | 32.4 | 30.2 | 63.8 | 34.7 | 30.4 |
| unkernel in Node.js, without its JIT | 157.7 | 164.2 | 157.0 | 189.3 | 164.0 | 159.3 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6004.0 | 2225.7 | 240.8 | 1090.4 | 4698.1 | 1426.4 |
| unkernel in Node.js, with its JIT | 48331.1 | 16753.6 | 1581.8 | 3099.5 | 34024.6 | 5391.4 |
| go-linux, with its JIT for basic blocks | 8882.2 | 3269.4 | 517.1 | 2046.6 | 7354.3 | 2182.7 |
| blood-linux without translation | 72346.0 | 19457.2 | 745.7 | 10953.2 | 54367.9 | 30703.4 |
| unkernel in Node.js, without its JIT | 120157.3 | 32483.4 | 1584.0 | 17916.0 | 90232.2 | 48457.1 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.57 | 0.57 | — |
| A native process: BusyBox sh answers | 0.36 | 0.44 | — |
| blood-linux from a snapshot: its shell answers | 0.93 | 2.32 | 8.53 |
| blood-linux boots: its shell answers | 19.39 | 20.42 | 32.95 |
| blood-linux boots for the first time: its shell answers | 24.11 | 25.21 | 32.69 |
| unkernel boots: its shell answers | 320.50 | 379.91 | 198.16 |
| go-linux boots: its shell answers | 321.31 | 326.56 | 93.63 |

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
