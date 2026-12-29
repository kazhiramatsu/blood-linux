# KPIs (b5f54cb)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.37 | 0.35 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.24 | 0.23 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.70 | 0.70 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.62 | 0.60 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.76 | 0.75 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.71 | 0.71 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.36 | 0.36 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.25 | 0.25 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.20 | 0.19 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 138 | 135 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 23.07 | 21.75 | ⚠️ not reached yet |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 25.90 | 24.11 | ⚠️ not reached yet |
| **must** | Boot vs unkernel | below 1 | 0.11 | 0.12 | ✅ |
| goal | Boot (ms) | at most 20 | 24.30 | 23.78 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 19.15 | 19.17 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.15 | 0.18 | 0.31 | 0.35 | 0.18 | 0.31 |
| go-linux | 0.68 | 0.66 | 0.43 | 0.51 | 0.69 | 0.70 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 378.2 | 159.4 | 22.2 | 114.0 | 256.9 | 73.9 |
| unkernel in Node.js, with its JIT | 2572.0 | 863.6 | 71.8 | 323.9 | 1439.7 | 237.3 |
| go-linux, with its JIT for basic blocks | 552.4 | 242.3 | 51.8 | 223.2 | 370.1 | 104.9 |
| blood-linux without translation | 4952.8 | 1358.2 | 52.3 | 691.9 | 3263.8 | 1500.8 |
| unkernel in Node.js, without its JIT | 6669.2 | 1807.6 | 84.5 | 929.2 | 4568.6 | 2110.6 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 45.7 | 45.7 | 45.8 | 81.6 | 48.1 | 45.9 |
| unkernel in Node.js, with its JIT | 213.9 | 198.6 | 202.1 | 227.0 | 201.1 | 202.2 |
| go-linux, with its JIT for basic blocks | 95.2 | 95.0 | 97.3 | 128.6 | 97.4 | 94.7 |
| blood-linux without translation | 38.5 | 38.5 | 38.6 | 71.0 | 40.6 | 38.8 |
| unkernel in Node.js, without its JIT | 158.4 | 157.1 | 158.5 | 183.7 | 158.9 | 164.6 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6062.1 | 2252.8 | 314.1 | 1129.1 | 4753.9 | 1431.0 |
| unkernel in Node.js, with its JIT | 47171.7 | 16491.9 | 1474.1 | 3075.4 | 33053.7 | 5310.6 |
| go-linux, with its JIT for basic blocks | 8886.9 | 3266.6 | 507.5 | 2070.6 | 7350.0 | 2173.2 |
| blood-linux without translation | 73038.0 | 19671.2 | 778.3 | 11207.4 | 54763.2 | 30906.6 |
| unkernel in Node.js, without its JIT | 120073.0 | 32489.4 | 1598.0 | 17880.8 | 90188.5 | 48428.1 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.24 | 0.24 | 2.85 |
| A native process: BusyBox sh answers | 0.16 | 0.19 | 2.99 |
| blood-linux from a snapshot: its shell answers | 21.75 | 23.01 | 24.11 |
| blood-linux boots: its shell answers | 23.78 | 25.43 | 45.70 |
| unkernel boots: its shell answers | 202.48 | 253.07 | 196.13 |
| go-linux boots: its shell answers | 191.90 | 195.33 | 94.09 |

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
