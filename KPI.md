# KPIs (e0033d7)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.35 | 0.34 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.20 | 0.19 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.71 | 0.69 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.54 | 0.51 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.68 | 0.68 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.64 | 0.64 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.32 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.21 | 0.21 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.19 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 3.95 | 3.65 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 1.27 | 1.38 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 9.49 | 9.44 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.07 | 0.07 | ✅ |
| goal | Boot (ms) | at most 20 | 20.68 | 20.97 | ⚠️ not reached yet |
| record | First boot (ms) | at most 20 | 24.70 | 25.76 | — |
| record | Size of a snapshot (MB) | at most 16 | 16.47 | 16.74 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.13 | 0.25 | 0.34 | 0.14 | 0.24 |
| go-linux | 0.69 | 0.62 | 0.26 | 0.45 | 0.65 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 567.1 | 224.2 | 43.2 | 113.7 | 377.4 | 88.9 |
| unkernel in Node.js, with its JIT | 4633.6 | 1766.3 | 173.0 | 338.0 | 2619.6 | 367.3 |
| go-linux, with its JIT for basic blocks | 820.7 | 363.4 | 165.3 | 255.4 | 582.6 | 154.4 |
| blood-linux without translation | 6187.2 | 1693.3 | 97.1 | 840.3 | 4090.5 | 2095.2 |
| unkernel in Node.js, without its JIT | 9142.7 | 2689.7 | 185.7 | 1248.2 | 6223.0 | 3127.8 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 40.1 | 37.7 | 37.6 | 73.2 | 42.4 | 37.6 |
| unkernel in Node.js, with its JIT | 199.5 | 206.5 | 211.7 | 234.2 | 207.3 | 195.2 |
| go-linux, with its JIT for basic blocks | 94.9 | 95.4 | 95.0 | 128.7 | 97.3 | 94.1 |
| blood-linux without translation | 34.9 | 34.7 | 34.7 | 68.5 | 36.9 | 35.1 |
| unkernel in Node.js, without its JIT | 158.9 | 160.8 | 163.6 | 193.0 | 166.7 | 161.4 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6234.6 | 2244.2 | 248.2 | 1096.0 | 4769.1 | 1428.9 |
| unkernel in Node.js, with its JIT | 48068.3 | 16708.4 | 1590.1 | 3078.0 | 34086.8 | 5338.4 |
| go-linux, with its JIT for basic blocks | 8882.3 | 3307.1 | 514.7 | 2043.1 | 7360.4 | 2179.8 |
| blood-linux without translation | 72912.5 | 19631.1 | 768.6 | 11207.4 | 54732.9 | 30903.2 |
| unkernel in Node.js, without its JIT | 120127.5 | 32494.2 | 1605.4 | 17899.6 | 90283.5 | 48481.9 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.59 | 0.59 | 3.12 |
| A native process: BusyBox sh answers | 0.38 | 0.46 | 3.12 |
| blood-linux from a snapshot: its shell answers | 1.38 | 3.04 | 9.44 |
| blood-linux boots: its shell answers | 20.97 | 21.82 | 37.30 |
| blood-linux boots for the first time: its shell answers | 25.76 | 26.85 | 37.02 |
| unkernel boots: its shell answers | 314.64 | 381.00 | 195.96 |
| go-linux boots: its shell answers | 315.38 | 321.56 | 93.61 |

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
