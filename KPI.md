# KPIs (9a880fd)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.34 | 0.34 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.19 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.67 | 0.66 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.51 | 0.51 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.68 | 0.68 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.64 | 0.64 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.20 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 2.95 | 2.86 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 1.06 | 1.06 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.84 | 8.27 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.07 | ✅ |
| goal | Boot (ms) | at most 20 | 19.07 | 20.69 | ⚠️ not reached yet |
| record | First boot (ms) | at most 20 | 23.94 | 25.12 | — |
| record | Size of a snapshot (MB) | at most 16 | 24.95 | 25.02 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.92 | 14.97 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.12 | 0.23 | 0.34 | 0.14 | 0.24 |
| go-linux | 0.66 | 0.62 | 0.25 | 0.44 | 0.64 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 543.4 | 223.7 | 39.7 | 113.8 | 373.6 | 88.8 |
| unkernel in Node.js, with its JIT | 4724.9 | 1824.0 | 171.7 | 337.4 | 2585.7 | 366.1 |
| go-linux, with its JIT for basic blocks | 817.8 | 361.4 | 155.9 | 256.0 | 582.1 | 154.3 |
| blood-linux without translation | 6211.9 | 1698.0 | 96.2 | 839.1 | 4098.8 | 2093.5 |
| unkernel in Node.js, without its JIT | 9119.1 | 2710.6 | 172.2 | 1243.4 | 6224.8 | 3132.3 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.6 | 34.3 | 34.1 | 69.8 | 38.9 | 34.1 |
| unkernel in Node.js, with its JIT | 201.1 | 209.6 | 209.8 | 225.5 | 203.4 | 202.9 |
| go-linux, with its JIT for basic blocks | 95.0 | 95.2 | 95.0 | 128.8 | 97.3 | 94.3 |
| blood-linux without translation | 35.0 | 30.6 | 30.6 | 64.5 | 35.0 | 30.9 |
| unkernel in Node.js, without its JIT | 165.7 | 158.1 | 156.5 | 190.5 | 163.8 | 164.1 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6019.2 | 2247.3 | 247.3 | 1095.7 | 4752.0 | 1428.5 |
| unkernel in Node.js, with its JIT | 48539.2 | 16755.9 | 1534.8 | 3075.4 | 33848.8 | 5339.8 |
| go-linux, with its JIT for basic blocks | 8879.0 | 3276.6 | 506.9 | 2046.6 | 7347.6 | 2172.8 |
| blood-linux without translation | 72914.3 | 19631.6 | 768.8 | 11208.1 | 54739.1 | 30903.2 |
| unkernel in Node.js, without its JIT | 120124.8 | 32479.0 | 1604.2 | 17900.3 | 90176.8 | 48439.8 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.53 | 0.53 | 2.84 |
| A native process: BusyBox sh answers | 0.37 | 0.45 | 2.97 |
| blood-linux from a snapshot: its shell answers | 1.06 | 2.40 | 8.27 |
| blood-linux boots: its shell answers | 20.69 | 21.39 | 32.72 |
| blood-linux boots for the first time: its shell answers | 25.12 | 26.00 | 32.42 |
| unkernel boots: its shell answers | 316.27 | 383.57 | 195.52 |
| go-linux boots: its shell answers | 330.66 | 335.95 | 93.87 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `host` | Processor of the host | The part number that Linux reports. GitHub's hosts differ in speed, so times are compared with the latest earlier commit measured on the same processor |
| `correct` | Wrong results | How often the output of a workload differs between blood-linux, unkernel and go-linux |
| `boots` | Failed boots | Of 40 boots, half of them with random addresses and every other one with code from an earlier boot, those that did not get to a shell and a clean end |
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
| `start.ratio` | Start from a snapshot vs a native process | Time from starting blood-linux until its shell has answered, divided by the same for BusyBox sh as a native process. Medians of 200 |
| `start.ms` | Start from a snapshot (ms) | The same time for blood-linux alone |
| `start.mb` | Peak memory of a machine from a snapshot (MB) | Maximum RSS of that process, which includes pages that machines share |
| `boot.ratio` | Boot vs unkernel | Time from starting the program until the shell of a machine that boots has answered, divided by the same for unkernel |
| `boot.ms` | Boot (ms) | The same time for blood-linux alone. The code that the first machine has translated is kept for the others |
| `boot.first.ms` | First boot (ms) | The same time for a machine that finds no code from an earlier one and translates all of it |
| `snapshot.mb` | Size of a snapshot (MB) | The file with a machine whose shell waits for its first command |
| `snapshot.disk.mb` | Room for a snapshot on the disk (MB) | What that file takes there. Long parts of it that are 0 are not stored |
