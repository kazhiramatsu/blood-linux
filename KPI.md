# KPIs (a1a4689)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.33 | 0.34 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.18 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.66 | 0.67 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.51 | 0.51 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.67 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.63 | 0.63 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.30 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.60 | 2.49 | ✅ |
| goal | Start from a snapshot (ms) | at most 2 | 0.84 | 0.89 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.27 | 8.28 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 18.30 | 18.81 | ✅ |
| record | First boot (ms) | at most 20 | 22.57 | 23.07 | — |
| record | Size of a snapshot (MB) | at most 16 | 24.77 | 24.77 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.95 | 14.95 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.13 | 0.22 | 0.34 | 0.15 | 0.24 |
| go-linux | 0.67 | 0.61 | 0.26 | 0.45 | 0.65 | 0.57 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 546.7 | 221.8 | 38.7 | 112.7 | 378.5 | 89.1 |
| unkernel in Node.js, with its JIT | 4626.5 | 1773.9 | 172.2 | 335.5 | 2551.2 | 370.9 |
| go-linux, with its JIT for basic blocks | 817.9 | 366.2 | 149.2 | 252.9 | 581.9 | 156.6 |
| blood-linux without translation | 6126.2 | 1659.5 | 91.4 | 817.9 | 4042.5 | 2092.2 |
| unkernel in Node.js, without its JIT | 9109.9 | 2672.5 | 180.3 | 1244.0 | 6202.5 | 3126.3 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.4 | 34.2 | 70.0 | 39.2 | 34.3 |
| unkernel in Node.js, with its JIT | 203.2 | 196.5 | 203.6 | 233.6 | 204.8 | 196.6 |
| go-linux, with its JIT for basic blocks | 95.0 | 95.4 | 95.5 | 129.7 | 97.3 | 94.0 |
| blood-linux without translation | 34.6 | 30.4 | 30.3 | 63.9 | 34.8 | 30.5 |
| unkernel in Node.js, without its JIT | 165.5 | 158.8 | 165.7 | 187.8 | 164.0 | 157.4 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6027.6 | 2231.0 | 240.9 | 1090.0 | 4763.4 | 1427.1 |
| unkernel in Node.js, with its JIT | 47889.4 | 16682.4 | 1541.1 | 3074.5 | 33618.9 | 5307.6 |
| go-linux, with its JIT for basic blocks | 8873.2 | 3273.5 | 546.4 | 2083.6 | 7357.0 | 2177.9 |
| blood-linux without translation | 72346.1 | 19459.9 | 743.8 | 10953.3 | 54371.2 | 30703.5 |
| unkernel in Node.js, without its JIT | 120203.5 | 32599.4 | 1688.4 | 18009.5 | 90368.7 | 48577.0 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.55 | 0.55 | — |
| A native process: BusyBox sh answers | 0.36 | 0.43 | — |
| blood-linux from a snapshot: its shell answers | 0.89 | 2.29 | 8.28 |
| blood-linux boots: its shell answers | 18.81 | 19.73 | 32.82 |
| blood-linux boots for the first time: its shell answers | 23.07 | 24.15 | 32.58 |
| unkernel boots: its shell answers | 307.68 | 367.87 | 199.15 |
| go-linux boots: its shell answers | 310.69 | 316.78 | 94.00 |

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
