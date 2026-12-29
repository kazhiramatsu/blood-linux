# KPIs (53ed2f6)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | — | 6 | — |
| **must** | Wrong results | at most 0 | — | 0 | ✅ |
| **must** | Failed boots | at most 0 | — | 0 | ✅ |
| goal | Run time vs unkernel (worst) | below 1 | — | 5.67 | ⚠️ not reached yet |
| goal | Run time vs unkernel (mean) | at most 0.25 | — | 1.58 | ⚠️ not reached yet |
| goal | Run time vs go-linux (worst) | at most 1 | — | 13.40 | ⚠️ not reached yet |
| goal | Run time vs go-linux (mean) | at most 0.70 | — | 4.35 | ⚠️ not reached yet |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | — | 0.68 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | — | 0.65 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | — | 0.33 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | — | 0.21 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | — | 1.74 | ⚠️ not reached yet |
| **must** | Boot vs unkernel | below 1 | — | 0.16 | ✅ |
| goal | Boot (ms) | at most 20 | — | 49.01 | ⚠️ not reached yet |

## Details

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 5722.3 | 1804.5 | 105.4 | 847.1 | 4166.1 | 2102.2 |
| unkernel in Node.js, with its JIT | 4715.7 | 1858.6 | 180.5 | 340.2 | 2633.9 | 370.8 |
| go-linux, with its JIT for basic blocks | 827.9 | 365.6 | 168.2 | 256.7 | 582.1 | 156.9 |
| unkernel in Node.js, without its JIT | 9183.8 | 2700.2 | 184.0 | 1247.8 | 6227.8 | 3135.9 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 38.1 | 38.1 | 38.1 | 73.8 | 40.3 | 38.2 |
| unkernel in Node.js, with its JIT | 213.7 | 202.8 | 210.1 | 223.6 | 197.5 | 194.9 |
| go-linux, with its JIT for basic blocks | 94.9 | 95.4 | 95.2 | 129.1 | 97.1 | 94.6 |
| unkernel in Node.js, without its JIT | 165.4 | 158.7 | 164.0 | 194.5 | 157.6 | 156.9 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 66352.5 | 19619.3 | 764.6 | 11186.1 | 54721.2 | 30894.1 |
| unkernel in Node.js, with its JIT | 47766.1 | 16617.4 | 1553.0 | 3066.6 | 34074.3 | 5276.7 |
| go-linux, with its JIT for basic blocks | 8885.3 | 3271.5 | 514.7 | 2056.2 | 7357.6 | 2180.0 |
| unkernel in Node.js, without its JIT | 120275.3 | 32589.1 | 1659.3 | 17998.4 | 90301.5 | 48571.9 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.51 | 0.51 | 2.46 |
| A native process: BusyBox sh answers | 0.36 | 0.43 | 2.46 |
| blood-linux boots: its shell answers | 49.01 | 52.22 | 38.07 |
| unkernel boots: its shell answers | 315.92 | 368.55 | 202.92 |
| go-linux boots: its shell answers | 305.57 | 311.23 | 93.78 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `correct` | Wrong results | How often the output of a workload differs between blood-linux, unkernel and go-linux |
| `boots` | Failed boots | Of 40 boots, each with other random addresses, those that did not get to a shell and a clean end |
| `time.worst` | Run time vs unkernel (worst) | Worst time ratio among the workloads. unkernel translates the guest's code at run time, blood-linux does not |
| `time.mean` | Run time vs unkernel (mean) | Geometric mean of the same ratios |
| `golinux.time.worst` | Run time vs go-linux (worst) | Worst time ratio to go-linux with its JIT for basic blocks |
| `golinux.time.mean` | Run time vs go-linux (mean) | Geometric mean of the same ratios |
| `emulator.time.worst` | Run time vs unkernel, both interpreting (worst) | Worst time ratio when neither side translates the guest's code. This compares the code of wasm2blood with that of V8 |
| `emulator.time.mean` | Run time vs unkernel, both interpreting (mean) | Geometric mean of the same ratios |
| `memory.worst` | Peak memory vs unkernel (worst) | Worst ratio of the maximum RSS of the process that holds the machine |
| `memory.mean` | Peak memory vs unkernel (mean) | Geometric mean of the same ratios |
| `instructions.mean` | Instructions vs unkernel (mean) | Geometric mean of the ratios of instructions in user mode, boot not included |
| `boot.ratio` | Boot vs unkernel | Time from starting the program until the shell of a machine that boots has answered, divided by the same for unkernel |
| `boot.ms` | Boot (ms) | The same time for blood-linux alone |
