# KPIs (b616f13)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3460 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.36 | 0.36 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.20 | 0.19 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.69 | 0.68 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.54 | 0.54 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.71 | 0.70 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.66 | 0.65 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.34 | 0.36 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.24 | 0.25 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.19 | 0.19 | ✅ |
| goal | Start from a snapshot vs a native process | at most 1.50 | 5.00 | 3.82 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 1.80 | 1.39 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 12.39 | 9.88 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.12 | 0.12 | ✅ |
| goal | Boot (ms) | at most 20 | 37.37 | 38.97 | ⚠️ not reached yet |
| record | Size of a snapshot (MB) | at most 16 | 19.19 | 16.73 | — |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.12 | 0.28 | 0.36 | 0.15 | 0.24 |
| go-linux | 0.68 | 0.64 | 0.31 | 0.47 | 0.64 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 573.7 | 230.3 | 51.8 | 120.8 | 373.7 | 90.8 |
| unkernel in Node.js, with its JIT | 4842.5 | 1939.2 | 185.0 | 338.4 | 2557.0 | 371.6 |
| go-linux, with its JIT for basic blocks | 843.9 | 362.1 | 166.1 | 257.9 | 583.0 | 155.4 |
| blood-linux without translation | 6398.0 | 1824.0 | 99.3 | 865.2 | 4175.9 | 2100.7 |
| unkernel in Node.js, without its JIT | 9129.1 | 2697.1 | 186.2 | 1243.9 | 6245.7 | 3138.5 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 45.6 | 45.7 | 45.8 | 81.6 | 48.0 | 45.9 |
| unkernel in Node.js, with its JIT | 210.5 | 197.3 | 204.1 | 227.4 | 199.3 | 201.2 |
| go-linux, with its JIT for basic blocks | 94.9 | 94.9 | 95.3 | 129.1 | 97.1 | 94.2 |
| blood-linux without translation | 38.5 | 38.5 | 38.6 | 71.0 | 40.6 | 38.8 |
| unkernel in Node.js, without its JIT | 159.3 | 166.4 | 157.5 | 192.8 | 160.3 | 157.7 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 6162.2 | 2244.5 | 300.5 | 1126.7 | 4747.1 | 1430.9 |
| unkernel in Node.js, with its JIT | 48106.1 | 16673.9 | 1517.5 | 3040.2 | 33236.1 | 5311.0 |
| go-linux, with its JIT for basic blocks | 8889.2 | 3281.8 | 513.8 | 2051.4 | 7351.8 | 2186.2 |
| blood-linux without translation | 73012.5 | 19655.6 | 768.8 | 11207.6 | 54807.8 | 30905.8 |
| unkernel in Node.js, without its JIT | 120225.7 | 32581.8 | 1662.4 | 17961.2 | 90255.6 | 48562.8 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.52 | 0.52 | 2.99 |
| A native process: BusyBox sh answers | 0.36 | 0.44 | 2.99 |
| blood-linux from a snapshot: its shell answers | 1.39 | 2.99 | 9.88 |
| blood-linux boots: its shell answers | 38.97 | 42.30 | 45.66 |
| unkernel boots: its shell answers | 311.98 | 371.14 | 201.01 |
| go-linux boots: its shell answers | 318.90 | 325.10 | 93.65 |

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
