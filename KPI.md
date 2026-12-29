# KPIs (769ccc8)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.35 | 0.35 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.24 | 0.23 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.71 | 0.70 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.60 | 0.60 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.75 | 0.75 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.71 | 0.71 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.35 | 0.34 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.25 | 0.24 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.19 | 0.19 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 8.75 | 7.98 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 1.47 | 1.21 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 23.33 | 12.48 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.12 | 0.12 | ✅ |
| goal | Boot (ms) | at most 20 | 24.72 | 23.41 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 19.17 | 19.20 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.15 | 0.18 | 0.30 | 0.35 | 0.18 | 0.31 |
| go-linux | 0.70 | 0.65 | 0.42 | 0.51 | 0.70 | 0.70 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 387.7 | 156.1 | 22.1 | 114.1 | 256.3 | 73.6 |
| unkernel in Node.js, with its JIT | 2547.0 | 870.3 | 72.7 | 322.7 | 1425.4 | 235.3 |
| go-linux, with its JIT for basic blocks | 551.3 | 239.8 | 52.5 | 223.3 | 368.7 | 104.5 |
| blood-linux without translation | 4951.0 | 1361.2 | 52.8 | 687.9 | 3268.7 | 1492.6 |
| unkernel in Node.js, without its JIT | 6655.9 | 1816.0 | 85.1 | 924.0 | 4579.7 | 2113.2 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 45.6 | 45.7 | 45.7 | 81.6 | 48.0 | 45.9 |
| unkernel in Node.js, with its JIT | 207.3 | 198.1 | 203.9 | 241.4 | 203.8 | 201.4 |
| go-linux, with its JIT for basic blocks | 95.1 | 94.8 | 95.4 | 128.5 | 97.1 | 94.0 |
| blood-linux without translation | 38.4 | 38.5 | 38.6 | 70.9 | 40.5 | 38.7 |
| unkernel in Node.js, without its JIT | 164.5 | 157.9 | 163.4 | 192.0 | 156.3 | 160.2 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6117.1 | 2260.6 | 314.4 | 1129.8 | 4751.9 | 1430.9 |
| unkernel in Node.js, with its JIT | 47206.6 | 16582.7 | 1570.1 | 3091.3 | 32653.9 | 5347.0 |
| go-linux, with its JIT for basic blocks | 8826.5 | 3265.1 | 514.4 | 2082.0 | 7349.5 | 2183.3 |
| blood-linux without translation | 73051.0 | 19663.9 | 778.6 | 11208.2 | 54840.2 | 30905.4 |
| unkernel in Node.js, without its JIT | 120103.8 | 32460.9 | 1552.3 | 17886.0 | 90143.0 | 48451.1 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.22 | 0.22 | 2.71 |
| A native process: BusyBox sh answers | 0.15 | 0.18 | 2.84 |
| blood-linux from a snapshot: its shell answers | 1.21 | 2.22 | 12.48 |
| blood-linux boots: its shell answers | 23.41 | 25.28 | 45.63 |
| unkernel boots: its shell answers | 201.99 | 255.67 | 195.66 |
| go-linux boots: its shell answers | 191.45 | 195.69 | 93.46 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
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
