# KPIs (86387c1)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | — | — | AMD EPYC 9V45 96-Core Processor | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | — | 0.57 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | — | 0.26 | ⚠️ not reached yet |
| **must** | Run time vs go-linux (worst) | below 1 | — | 0.60 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | — | 0.51 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | — | 0.92 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | — | 0.87 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.32 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.21 | 0.21 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | — | — | — not measured |
| goal | Start from a snapshot vs a native process | at most 2.50 | — | 2.43 | ✅ |
| goal | Start from a snapshot (ms) | at most 2 | 0.97 | 0.85 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | — | 9.00 | ✅ |
| **must** | Boot vs unkernel | below 1 | — | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 17.86 | 15.44 | ✅ |
| record | First boot (ms) | at most 20 | — | 21.98 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.10 | 25.10 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 15.03 | 15.03 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.18 | 0.18 | 0.20 | 0.57 | 0.20 | 0.46 |
| go-linux | 0.57 | 0.60 | 0.34 | 0.60 | 0.55 | 0.45 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 410.2 | 148.5 | 16.2 | 114.0 | 260.3 | 80.3 |
| unkernel in Node.js, with its JIT | 2339.1 | 819.4 | 82.1 | 200.2 | 1317.3 | 173.0 |
| go-linux, with its JIT for basic blocks | 720.3 | 247.6 | 47.5 | 190.2 | 470.3 | 176.8 |
| blood-linux without translation | 8821.0 | 2305.6 | 63.1 | 503.8 | 3064.6 | 1439.9 |
| unkernel in Node.js, without its JIT | 9602.9 | 2537.1 | 82.9 | 579.8 | 3426.1 | 1644.3 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 37.6 | 35.4 | 35.2 | 70.9 | 39.8 | 35.3 |
| unkernel in Node.js, with its JIT | 191.1 | 193.7 | 193.3 | 218.6 | 188.5 | 194.8 |
| go-linux, with its JIT for basic blocks | 102.2 | 102.6 | 105.2 | 135.2 | 104.8 | 103.1 |
| blood-linux without translation | 35.4 | 31.2 | 31.1 | 64.7 | 35.5 | 31.1 |
| unkernel in Node.js, without its JIT | 156.5 | 159.2 | 156.1 | 182.0 | 159.8 | 162.5 |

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
| A native process: /bin/true, start to end | 0.49 | 0.49 | — |
| A native process: BusyBox sh answers | 0.35 | 0.45 | — |
| blood-linux from a snapshot: its shell answers | 0.85 | 1.98 | 9.00 |
| blood-linux boots: its shell answers | 15.44 | 16.29 | 33.95 |
| blood-linux boots for the first time: its shell answers | 21.98 | 22.64 | 33.57 |
| unkernel boots: its shell answers | 250.73 | 293.59 | 194.77 |
| go-linux boots: its shell answers | 229.93 | 234.92 | 100.65 |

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
