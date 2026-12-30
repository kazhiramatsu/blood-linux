# KPIs (aa13d9a)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3460 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.33 | 0.33 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.22 | 0.22 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.70 | 0.70 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.56 | 0.56 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.73 | 0.72 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.69 | 0.68 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.29 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.20 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 3.65 | 2.65 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.83 | 0.48 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 7.74 | 8.32 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.05 | 0.05 | ✅ |
| goal | Boot (ms) | at most 20 | 18.57 | 10.30 | ✅ |
| record | First boot (ms) | at most 20 | 14.01 | 13.81 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.03 | 25.03 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 15.02 | 14.98 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.15 | 0.18 | 0.23 | 0.33 | 0.18 | 0.31 |
| go-linux | 0.69 | 0.62 | 0.32 | 0.48 | 0.67 | 0.70 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 376.4 | 151.7 | 16.9 | 108.3 | 251.8 | 73.3 |
| unkernel in Node.js, with its JIT | 2552.7 | 862.8 | 72.6 | 324.6 | 1421.7 | 235.5 |
| go-linux, with its JIT for basic blocks | 548.7 | 244.0 | 53.1 | 224.8 | 374.8 | 105.0 |
| blood-linux without translation | 4820.3 | 1307.6 | 49.4 | 658.3 | 3211.1 | 1457.3 |
| unkernel in Node.js, without its JIT | 6671.1 | 1820.6 | 85.4 | 926.9 | 4590.2 | 2115.3 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.4 | 34.1 | 70.0 | 39.2 | 34.3 |
| unkernel in Node.js, with its JIT | 202.9 | 204.3 | 197.3 | 226.3 | 205.0 | 204.1 |
| go-linux, with its JIT for basic blocks | 95.2 | 94.9 | 97.2 | 129.2 | 97.4 | 94.4 |
| blood-linux without translation | 34.7 | 30.3 | 30.3 | 63.8 | 34.7 | 30.2 |
| unkernel in Node.js, without its JIT | 163.4 | 156.5 | 161.7 | 185.8 | 158.4 | 159.7 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6027.6 | 2224.0 | 240.2 | 1092.9 | 4722.6 | 1427.0 |
| unkernel in Node.js, with its JIT | 47103.2 | 16490.9 | 1524.0 | 3063.5 | 32539.2 | 5313.9 |
| go-linux, with its JIT for basic blocks | 8879.7 | 3247.9 | 509.8 | 2074.6 | 7351.2 | 2179.7 |
| blood-linux without translation | 72335.9 | 19459.9 | 746.2 | 10953.5 | 54352.2 | 30701.5 |
| unkernel in Node.js, without its JIT | 120094.9 | 32479.6 | 1618.3 | 17926.9 | 90253.8 | 48480.7 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.29 | 0.29 | — |
| A native process: BusyBox sh answers | 0.18 | 0.22 | — |
| blood-linux from a snapshot: its shell answers | 0.48 | 1.30 | 8.32 |
| blood-linux boots: its shell answers | 10.30 | 10.86 | 32.95 |
| blood-linux boots for the first time: its shell answers | 13.81 | 14.34 | 32.64 |
| unkernel boots: its shell answers | 215.11 | 260.99 | 196.84 |
| go-linux boots: its shell answers | 207.35 | 211.36 | 93.90 |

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
