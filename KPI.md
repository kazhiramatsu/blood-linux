# KPIs (59bf642)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | — | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | — | 0.36 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | — | 0.19 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | — | 0.69 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | — | 0.53 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | — | 0.70 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | — | 0.65 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.34 | 0.36 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.24 | 0.25 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.19 | 0.19 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | — | 5.79 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | — | 2.22 | ⚠️ not reached yet |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 12.48 | 12.41 | ✅ |
| **must** | Boot vs unkernel | below 1 | — | 0.12 | ✅ |
| goal | Boot (ms) | at most 20 | — | 39.61 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 19.20 | 19.20 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.11 | 0.30 | 0.36 | 0.14 | 0.24 |
| go-linux | 0.69 | 0.60 | 0.32 | 0.47 | 0.64 | 0.59 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 564.8 | 227.2 | 50.9 | 122.6 | 375.6 | 89.9 |
| unkernel in Node.js, with its JIT | 4762.0 | 1997.7 | 170.4 | 341.0 | 2661.4 | 372.1 |
| go-linux, with its JIT for basic blocks | 822.1 | 377.6 | 158.8 | 260.6 | 586.2 | 153.2 |
| blood-linux without translation | 6359.7 | 1797.3 | 102.0 | 855.7 | 4170.7 | 2096.0 |
| unkernel in Node.js, without its JIT | 9090.7 | 2666.2 | 190.2 | 1246.4 | 6211.6 | 3129.8 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 45.8 | 45.8 | 45.8 | 81.7 | 48.1 | 45.9 |
| unkernel in Node.js, with its JIT | 196.6 | 197.9 | 204.0 | 225.5 | 210.0 | 197.5 |
| go-linux, with its JIT for basic blocks | 94.6 | 94.9 | 95.0 | 128.3 | 96.6 | 94.4 |
| blood-linux without translation | 38.4 | 38.4 | 38.6 | 70.9 | 40.5 | 38.7 |
| unkernel in Node.js, without its JIT | 159.1 | 160.7 | 164.4 | 188.6 | 157.0 | 164.0 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6135.2 | 2246.8 | 313.2 | 1125.6 | 4759.9 | 1431.0 |
| unkernel in Node.js, with its JIT | 48657.8 | 16915.0 | 1540.3 | 3080.3 | 34570.8 | 5310.0 |
| go-linux, with its JIT for basic blocks | 8887.1 | 3275.6 | 522.8 | 2058.3 | 7359.2 | 2188.4 |
| blood-linux without translation | 73032.7 | 19668.6 | 778.7 | 11208.1 | 54831.9 | 30907.1 |
| unkernel in Node.js, without its JIT | 120249.5 | 32612.6 | 1675.1 | 18036.4 | 90363.2 | 48583.8 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.59 | 0.59 | 2.85 |
| A native process: BusyBox sh answers | 0.38 | 0.47 | 2.85 |
| blood-linux from a snapshot: its shell answers | 2.22 | 4.11 | 12.41 |
| blood-linux boots: its shell answers | 39.61 | 43.14 | 45.76 |
| unkernel boots: its shell answers | 327.78 | 392.92 | 195.68 |
| go-linux boots: its shell answers | 329.60 | 335.40 | 93.33 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `host` | Processor of the host | The part number that Linux reports. GitHub's hosts differ in speed, so times are compared with the latest earlier commit measured on the same processor |
| `correct` | Wrong results | How often the output of a workload differs between blood-linux, unkernel and go-linux |
| `boots` | Failed boots | Of 40 boots, each with other random addresses, those that did not get to a shell and a clean end |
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
| `boot.ms` | Boot (ms) | The same time for blood-linux alone |
| `snapshot.mb` | Size of a snapshot (MB) | The file with a machine whose shell waits for its first command |
