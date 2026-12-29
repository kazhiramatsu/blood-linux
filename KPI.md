# KPIs (1553afd)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3460 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | — | 0.35 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | — | 0.23 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | — | 0.70 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | — | 0.60 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | — | 0.75 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | — | 0.71 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.36 | 0.36 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.25 | 0.25 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.19 | 0.19 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | — | 7.91 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | — | 1.29 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 12.41 | 13.04 | ✅ |
| **must** | Boot vs unkernel | below 1 | — | 0.11 | ✅ |
| goal | Boot (ms) | at most 20 | — | 23.81 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 19.20 | 19.15 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.15 | 0.18 | 0.29 | 0.35 | 0.18 | 0.31 |
| go-linux | 0.69 | 0.66 | 0.43 | 0.51 | 0.69 | 0.70 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 380.7 | 155.3 | 22.3 | 114.7 | 255.3 | 73.7 |
| unkernel in Node.js, with its JIT | 2527.5 | 869.3 | 77.3 | 324.6 | 1429.6 | 240.7 |
| go-linux, with its JIT for basic blocks | 550.9 | 236.6 | 52.0 | 224.6 | 371.4 | 104.7 |
| blood-linux without translation | 4960.0 | 1359.7 | 53.1 | 689.0 | 3259.3 | 1513.1 |
| unkernel in Node.js, without its JIT | 6678.5 | 1821.2 | 86.1 | 932.3 | 4586.0 | 2114.4 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 45.7 | 45.7 | 45.8 | 81.6 | 48.1 | 45.9 |
| unkernel in Node.js, with its JIT | 195.9 | 196.5 | 197.8 | 228.3 | 214.9 | 195.8 |
| go-linux, with its JIT for basic blocks | 94.8 | 94.6 | 96.3 | 128.6 | 96.8 | 94.1 |
| blood-linux without translation | 38.4 | 38.4 | 38.5 | 70.9 | 40.5 | 38.6 |
| unkernel in Node.js, without its JIT | 162.5 | 158.2 | 163.1 | 185.8 | 157.5 | 157.0 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6116.5 | 2257.4 | 315.0 | 1130.2 | 4699.7 | 1431.0 |
| unkernel in Node.js, with its JIT | 46691.5 | 16513.3 | 1567.6 | 3088.4 | 32667.9 | 5292.1 |
| go-linux, with its JIT for basic blocks | 8880.5 | 3248.3 | 512.0 | 2075.3 | 7357.0 | 2182.0 |
| blood-linux without translation | 73065.3 | 19664.5 | 778.1 | 11207.8 | 54805.2 | 30903.3 |
| unkernel in Node.js, without its JIT | 120080.4 | 32477.9 | 1596.5 | 17918.8 | 90184.1 | 48413.7 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.24 | 0.24 | 2.85 |
| A native process: BusyBox sh answers | 0.16 | 0.19 | 2.99 |
| blood-linux from a snapshot: its shell answers | 1.29 | 2.45 | 13.04 |
| blood-linux boots: its shell answers | 23.81 | 25.78 | 45.70 |
| unkernel boots: its shell answers | 212.80 | 261.23 | 194.98 |
| go-linux boots: its shell answers | 212.26 | 216.37 | 93.35 |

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
