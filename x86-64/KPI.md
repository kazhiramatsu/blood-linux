# KPIs (f90dd0a)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | — | 6 | — |
| record | Processor of the host | — | — | AMD EPYC 9V74 80-Core Processor | — |
| **must** | Wrong results | at most 0 | — | 0 | ✅ |
| **must** | Failed boots | at most 0 | — | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | — | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | — | 0.54 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | — | 0.27 | ⚠️ not reached yet |
| **must** | Run time vs go-linux (worst) | below 1 | — | 0.62 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | — | 0.50 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | — | 0.90 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | — | 0.82 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | — | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | — | 0.21 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | — | — | — not measured |
| goal | Start from a snapshot vs a native process | at most 2.50 | — | 2.39 | ✅ |
| goal | Start from a snapshot (ms) | at most 2 | — | 0.97 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | — | 9.09 | ✅ |
| **must** | Boot vs unkernel | below 1 | — | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | — | 17.86 | ✅ |
| record | First boot (ms) | at most 20 | — | 25.57 | — |
| record | Size of a snapshot (MB) | at most 16 | — | 25.10 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | — | 15.03 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.18 | 0.19 | 0.24 | 0.54 | 0.22 | 0.43 |
| go-linux | 0.62 | 0.57 | 0.32 | 0.58 | 0.55 | 0.44 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 564.1 | 208.2 | 27.1 | 138.8 | 384.8 | 117.5 |
| unkernel in Node.js, with its JIT | 3100.4 | 1106.0 | 112.4 | 258.3 | 1765.2 | 273.0 |
| go-linux, with its JIT for basic blocks | 911.1 | 362.7 | 85.1 | 240.5 | 694.4 | 268.5 |
| blood-linux without translation | 9021.8 | 2406.2 | 77.9 | 733.5 | 4083.9 | 2131.4 |
| unkernel in Node.js, without its JIT | 10081.4 | 2786.9 | 125.9 | 910.7 | 4805.9 | 2357.3 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 37.5 | 35.5 | 35.4 | 71.0 | 40.0 | 35.4 |
| unkernel in Node.js, with its JIT | 193.8 | 187.1 | 198.6 | 225.9 | 197.7 | 192.2 |
| go-linux, with its JIT for basic blocks | 101.6 | 101.2 | 102.4 | 134.3 | 103.5 | 101.3 |
| blood-linux without translation | 35.3 | 31.1 | 30.9 | 64.5 | 35.3 | 31.1 |
| unkernel in Node.js, without its JIT | 158.3 | 158.0 | 163.6 | 191.3 | 158.4 | 154.2 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | — | — | — | — | — | — |
| unkernel in Node.js, with its JIT | — | — | — | — | — | — |
| go-linux, with its JIT for basic blocks | — | — | — | — | — | — |
| blood-linux without translation | — | — | — | — | — | — |
| unkernel in Node.js, without its JIT | — | — | — | — | — | — |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.54 | 0.54 | — |
| A native process: BusyBox sh answers | 0.41 | 0.51 | — |
| blood-linux from a snapshot: its shell answers | 0.97 | 2.15 | 9.09 |
| blood-linux boots: its shell answers | 17.86 | 18.61 | 34.04 |
| blood-linux boots for the first time: its shell answers | 25.57 | 26.67 | 33.64 |
| unkernel boots: its shell answers | 287.97 | 344.51 | 193.90 |
| go-linux boots: its shell answers | 313.65 | 318.55 | 99.68 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `host` | Processor of the host | The ARM part number or x86-64 model name reported by Linux. Speed ratios are compared with the latest earlier commit measured on the same processor |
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
