# KPIs (7329a37)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3460 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.34 | 0.33 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.18 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.68 | 0.66 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.51 | 0.51 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.67 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.63 | 0.63 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.51 | 2.60 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.48 | 0.84 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.32 | 8.27 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 10.30 | 18.30 | ✅ |
| record | First boot (ms) | at most 20 | 22.51 | 22.57 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.03 | 24.77 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.98 | 14.95 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.13 | 0.21 | 0.33 | 0.14 | 0.24 |
| go-linux | 0.66 | 0.63 | 0.24 | 0.44 | 0.65 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 547.8 | 221.6 | 36.3 | 112.2 | 373.4 | 88.3 |
| unkernel in Node.js, with its JIT | 4511.4 | 1726.8 | 171.7 | 335.5 | 2626.5 | 368.1 |
| go-linux, with its JIT for basic blocks | 824.9 | 351.9 | 150.6 | 254.5 | 574.0 | 152.4 |
| blood-linux without translation | 6095.5 | 1652.9 | 90.6 | 816.8 | 4045.5 | 2092.6 |
| unkernel in Node.js, without its JIT | 9110.0 | 2622.5 | 172.6 | 1239.8 | 6193.1 | 3132.3 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.4 | 34.1 | 70.0 | 39.0 | 34.3 |
| unkernel in Node.js, with its JIT | 197.6 | 201.9 | 203.1 | 226.9 | 200.9 | 206.6 |
| go-linux, with its JIT for basic blocks | 95.2 | 95.6 | 95.2 | 129.2 | 97.2 | 94.1 |
| blood-linux without translation | 34.7 | 32.4 | 30.3 | 63.8 | 34.7 | 30.3 |
| unkernel in Node.js, without its JIT | 162.8 | 161.0 | 156.0 | 190.0 | 163.9 | 165.5 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6018.0 | 2228.6 | 240.6 | 1089.5 | 4759.1 | 1427.0 |
| unkernel in Node.js, with its JIT | 48140.9 | 16656.0 | 1532.6 | 3045.5 | 34233.0 | 5297.4 |
| go-linux, with its JIT for basic blocks | 8875.9 | 3248.6 | 514.0 | 2052.3 | 7361.1 | 2178.3 |
| blood-linux without translation | 72337.6 | 19459.5 | 743.8 | 10953.5 | 54382.1 | 30703.8 |
| unkernel in Node.js, without its JIT | 120212.3 | 32579.2 | 1704.8 | 18031.5 | 90298.1 | 48553.2 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.51 | 0.51 | — |
| A native process: BusyBox sh answers | 0.32 | 0.40 | — |
| blood-linux from a snapshot: its shell answers | 0.84 | 2.14 | 8.27 |
| blood-linux boots: its shell answers | 18.30 | 19.15 | 32.92 |
| blood-linux boots for the first time: its shell answers | 22.57 | 23.63 | 32.58 |
| unkernel boots: its shell answers | 298.25 | 363.29 | 199.24 |
| go-linux boots: its shell answers | 306.13 | 311.96 | 93.85 |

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
