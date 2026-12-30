# KPIs (55745f1)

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
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.51 | 0.51 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.67 | 0.66 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.63 | 0.62 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.30 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.20 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.51 | 2.58 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.87 | 1.07 | ❌ worse than before |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.14 | 8.22 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 19.16 | 20.32 | ⚠️ not reached yet |
| record | First boot (ms) | at most 20 | 23.30 | 25.22 | — |
| record | Size of a snapshot (MB) | at most 16 | 24.77 | 24.77 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.95 | 14.93 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.11 | 0.11 | 0.23 | 0.34 | 0.14 | 0.24 |
| go-linux | 0.66 | 0.62 | 0.25 | 0.44 | 0.64 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 545.1 | 222.5 | 38.8 | 113.4 | 372.4 | 88.6 |
| unkernel in Node.js, with its JIT | 4966.2 | 1971.2 | 170.1 | 338.0 | 2595.4 | 374.5 |
| go-linux, with its JIT for basic blocks | 825.6 | 356.7 | 155.2 | 255.2 | 578.1 | 153.8 |
| blood-linux without translation | 6100.9 | 1654.9 | 94.1 | 819.2 | 4043.3 | 2090.7 |
| unkernel in Node.js, without its JIT | 9184.4 | 2764.7 | 182.3 | 1238.9 | 6199.2 | 3145.4 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.3 | 34.3 | 70.1 | 39.1 | 34.3 |
| unkernel in Node.js, with its JIT | 195.4 | 197.0 | 195.0 | 225.5 | 200.8 | 207.5 |
| go-linux, with its JIT for basic blocks | 95.1 | 94.9 | 94.8 | 129.0 | 97.1 | 94.5 |
| blood-linux without translation | 34.6 | 30.4 | 30.2 | 63.8 | 34.6 | 30.4 |
| unkernel in Node.js, without its JIT | 163.7 | 158.3 | 162.8 | 196.4 | 157.3 | 159.2 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6013.2 | 2220.1 | 240.3 | 1089.1 | 4741.7 | 1427.0 |
| unkernel in Node.js, with its JIT | 48291.8 | 16767.0 | 1554.8 | 3074.7 | 33918.7 | 5310.0 |
| go-linux, with its JIT for basic blocks | 8883.0 | 3251.1 | 518.1 | 2053.2 | 7360.1 | 2185.4 |
| blood-linux without translation | 72339.1 | 19461.2 | 746.9 | 10954.5 | 54333.4 | 30704.9 |
| unkernel in Node.js, without its JIT | 120239.9 | 32585.4 | 1715.8 | 17997.8 | 90282.4 | 48563.0 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.66 | 0.66 | — |
| A native process: BusyBox sh answers | 0.41 | 0.50 | — |
| blood-linux from a snapshot: its shell answers | 1.07 | 2.73 | 8.22 |
| blood-linux boots: its shell answers | 20.32 | 21.09 | 32.82 |
| blood-linux boots for the first time: its shell answers | 25.22 | 26.31 | 32.58 |
| unkernel boots: its shell answers | 334.96 | 405.68 | 194.72 |
| go-linux boots: its shell answers | 335.86 | 341.28 | 93.80 |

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
