# KPIs (605d3ee)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | — | — | AMD EPYC 7763 64-Core Processor | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed process checks | at most 0 | 0 | 0 | ✅ |
| **must** | Failed image checks | at most 0 | 0 | 0 | ✅ |
| **must** | Failed Dockerfile checks | at most 0 | 0 | 0 | ✅ |
| **must** | Failed or skipped Docker CLI tests | at most 0 | 0 | 0 | ✅ |
| **must** | Failed Dockerfile example checks | at most 0 | 0 | 0 | ✅ |
| **must** | Failed live container checks | at most 0 | 0 | 0 | ✅ |
| **must** | Failed PostgreSQL checks | at most 0 | 0 | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.47 | 0.47 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.23 | 0.23 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.56 | 0.55 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.45 | 0.46 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.91 | 0.91 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.81 | 0.82 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.33 | 0.34 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.21 | 0.21 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | — | — | — not measured |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.40 | 2.40 | ✅ |
| goal | Start from a snapshot (ms) | at most 2 | 1.03 | 1.27 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 9.15 | 9.20 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.07 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 17.88 | 24.48 | ⚠️ not reached yet |
| record | First boot (ms) | at most 20 | 37.36 | 34.21 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.40 | 25.13 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 15.08 | 15.05 | — |
| **must** | Missing container timing pairs | at most 0 | 0 | 0 | ✅ |
| goal | All container operations vs both engines (worst) | below 1 | — | — | — not measured |
| goal | All container operations vs go-linux (worst) | below 1 | 0.54 | 0.53 | ✅ |
| goal | Dockerfile build vs go-linux | below 1 | 0.11 | 0.10 | ✅ |
| goal | Alpine to first output vs go-linux | below 1 | 0.05 | 0.05 | ✅ |
| goal | Alpine through exit vs go-linux | below 1 | 0.06 | 0.05 | ✅ |
| goal | Live exec vs go-linux | below 1 | 0.13 | 0.12 | ✅ |
| goal | OCI import vs go-linux | below 1 | 0.54 | 0.53 | ✅ |
| goal | First start after import vs go-linux | below 1 | 0.06 | 0.06 | ✅ |
| goal | Import plus first start vs go-linux | below 1 | 0.10 | 0.10 | ✅ |
| goal | PostgreSQL TCP ready vs go-linux | below 1 | 0.36 | 0.35 | ✅ |
| goal | First SQL from launch vs go-linux | below 1 | 0.36 | 0.36 | ✅ |
| goal | First psql and SELECT vs go-linux | below 1 | 0.44 | 0.48 | ✅ |
| goal | psql reconnect and SELECT vs go-linux | below 1 | 0.51 | 0.48 | ✅ |
| goal | All container operations vs native Docker (worst) | below 1 | — | — | — not measured |
| goal | Dockerfile build vs native Docker | below 1 | — | — | — not measured |
| goal | Alpine to first output vs native Docker | below 1 | — | — | — not measured |
| goal | Alpine through exit vs native Docker | below 1 | — | — | — not measured |
| goal | Live exec vs native Docker | below 1 | — | — | — not measured |
| goal | OCI import vs native Docker | below 1 | — | — | — not measured |
| goal | First start after import vs native Docker | below 1 | — | — | — not measured |
| goal | Import plus first start vs native Docker | below 1 | — | — | — not measured |
| goal | PostgreSQL TCP ready vs native Docker | below 1 | — | — | — not measured |
| goal | First SQL from launch vs native Docker | below 1 | — | — | — not measured |
| goal | First psql and SELECT vs native Docker | below 1 | — | — | — not measured |
| goal | psql reconnect and SELECT vs native Docker | below 1 | — | — | — not measured |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.11 | 0.11 | 0.27 | 0.47 | 0.20 | 0.42 |
| go-linux | 0.55 | 0.45 | 0.37 | 0.49 | 0.55 | 0.38 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 693.7 | 269.3 | 41.6 | 140.2 | 511.4 | 145.2 |
| unkernel in Node.js, with its JIT | 6129.8 | 2360.8 | 154.7 | 295.3 | 2531.2 | 345.0 |
| go-linux, with its JIT for basic blocks | 1263.9 | 594.8 | 113.9 | 288.9 | 934.3 | 378.9 |
| blood-linux without translation | 13327.4 | 3581.7 | 108.5 | 835.3 | 5833.3 | 2530.2 |
| unkernel in Node.js, without its JIT | 14909.4 | 4081.7 | 174.4 | 1061.3 | 6867.4 | 2770.4 |

For blood-linux and unkernel with translation, peak memory is the median of 9 fresh processes per workload. Each runs three rounds. The first supplies time and instruction counts. See `results.tsv` for all peaks. Other engines use one process per workload.

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 37.7 | 37.6 | 37.7 | 73.5 | 40.0 | 37.7 |
| unkernel in Node.js, with its JIT | 197.3 | 195.6 | 190.6 | 217.6 | 195.4 | 195.3 |
| go-linux, with its JIT for basic blocks | 102.4 | 100.5 | 102.3 | 134.7 | 102.6 | 100.9 |
| blood-linux without translation | 35.6 | 31.3 | 31.0 | 64.8 | 35.5 | 31.3 |
| unkernel in Node.js, without its JIT | 163.0 | 159.5 | 159.1 | 185.7 | 163.5 | 160.6 |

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
| A native process: /bin/true, start to end | 0.68 | 0.68 | — |
| A native process: BusyBox sh answers | 0.53 | 0.67 | — |
| blood-linux from a snapshot: its shell answers | 1.27 | 2.86 | 9.20 |
| blood-linux boots: its shell answers | 24.48 | 25.58 | 34.30 |
| blood-linux boots for the first time: its shell answers | 34.21 | 36.29 | 34.00 |
| unkernel boots: its shell answers | 381.93 | 447.75 | 194.43 |
| go-linux boots: its shell answers | 425.23 | 431.45 | 99.24 |

**Direct guest operations**. Both use the same Dockerfile builder with different guests for RUN. Imports start from an empty store. Build, start and exec use local images.

| Median time | blood-linux, ms | go-linux, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 102.17 | 1059.77 | 0.096 |
| Alpine to first output | 38.54 | 737.07 | 0.052 |
| Alpine through exit | 39.96 | 746.94 | 0.054 |
| Live exec | 0.8016 | 6.4524 | 0.124 |
| OCI import | 35.43 | 66.78 | 0.531 |
| First start after import | 42.80 | 739.32 | 0.058 |
| Import plus first start | 77.42 | 807.31 | 0.096 |
| PostgreSQL TCP ready | 3572.16 | 10092.45 | 0.354 |
| First SQL from launch | 3614.08 | 10179.96 | 0.355 |
| First psql and SELECT | 41.79 | 87.89 | 0.475 |
| psql reconnect and SELECT | 17.49 | 36.67 | 0.477 |

| Million user instructions through exit | blood-linux | go-linux |
|---|---:|---:|
| Build | — | — |
| Run | — | — |
| OCI import | — | — |
| First start after import | — | — |
| Import plus first start | — | — |

**PostgreSQL 16 Alpine**, medians of 5 fresh initializations from a local image using the blood-linux library

| Image to mount, ms | TCP ready, ms | First SQL from launch, ms | First psql and SELECT, ms | Reconnect and SELECT, ms |
|---:|---:|---:|---:|---:|
| 302.48 | 3572.16 | 3614.08 | 41.79 | 17.49 |

## How it is measured

| ID | KPI | How it is measured |
|---|---|---|
| `workloads` | Workloads | Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit |
| `host` | Processor of the host | The ARM part number or x86-64 model name reported by Linux. Speed ratios are compared with the latest earlier commit measured on the same processor |
| `correct` | Wrong results | How often the output of a workload differs between blood-linux, unkernel and go-linux |
| `boots` | Failed boots | Of 40 boots, half of them with random addresses and every other one with code from an earlier boot, those that did not get to a shell and a clean end. One more machine has to show what is typed, and what a program writes, before the line ends, others have to read and write disks correctly, two have to reach each other through the network, and two through AF_VSOCK |
| `sessions` | Failed process checks | A program in the guest must receive its arguments, directory, environment and binary input, return both streams and its exit status, share files with the next session and respect time and output limits |
| `images` | Failed image checks | An image saved and loaded on the runner must honor its entrypoint, arguments, environment, working directory, user and group, accept overrides and binary input, and report missing commands |
| `dockerfile` | Failed Dockerfile checks | Build in Linux from a directory with ignored files, check additions and deletions across RUN steps, copy to a scratch stage, run the result, and keep its tag when a later build fails |
| `docker.cli` | Failed or skipped Docker CLI tests | Selected upstream Docker CLI tests run unchanged against the local Engine socket. A missing or skipped test fails the check |
| `docker.example` | Failed Dockerfile example checks | Build examples/hello through the Docker CLI using the pinned Alpine base, override the message and check the copied file by running the image |
| `docker.exec` | Failed live container checks | The Docker CLI starts Alpine detached, runs a second command in the same machine, checks both streams, exit status and logs, then stops the container and waits for its status |
| `postgres` | Failed PostgreSQL checks | Start the official PostgreSQL 16 Alpine image, connect over TCP from the runner, write and read after reconnecting, read over a guest Unix socket and shut down cleanly |
| `cpu` | Failed processor tests | Of 8 tests that compare translated code with the processor itself: every instruction on registers, every load and store, those that fail, code that has moved, random sequences, flags across branches, compiled functions, and whole programs whose pages move while they run |
| `time.worst` | Run time vs unkernel (worst) | Worst time ratio among the workloads. Both sides translate the guest's code at run time |
| `time.mean` | Run time vs unkernel (mean) | Geometric mean of the same ratios |
| `golinux.time.worst` | Run time vs go-linux (worst) | Worst time ratio among the workloads to go-linux with its JIT for basic blocks. Below 1, blood-linux is faster in every one of them |
| `golinux.time.mean` | Run time vs go-linux (mean) | Geometric mean of the same ratios |
| `emulator.time.worst` | Run time vs unkernel, both interpreting (worst) | Worst time ratio when neither side translates the guest's code. This compares the code of wasm2blood with that of V8 |
| `emulator.time.mean` | Run time vs unkernel, both interpreting (mean) | Geometric mean of the same ratios |
| `memory.worst` | Peak memory vs unkernel (worst) | Worst workload ratio of median peak RSS over 9 fresh VMs per engine |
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
| `container.missing` | Missing container timing pairs | Require positive times for every operation against go-linux and, on the native arm64 Docker job, against Docker |
| `container.worst` | All container operations vs both engines (worst) | Largest blood-linux time ratio across all operations and both engines on arm64. Any tie or loss misses the goal. Missing comparisons cannot pass |
| `image.worst` | All container operations vs go-linux (worst) | Largest blood-linux to go-linux ratio across all container operations on this runner |
| `image.build` | Dockerfile build vs go-linux | Seven builds with the Blood Dockerfile builder. Switch the RUN guest, verify matching image IDs and run the results. Ratio of medians on this runner |
| `image.start` | Alpine to first output vs go-linux | Eleven fresh Alpine containers from a local image until /bin/echo ready first answers. Ratio of medians on this runner |
| `image.exit` | Alpine through exit vs go-linux | The same eleven Alpine starts through successful exit and cleanup. Ratio of medians on this runner |
| `image.exec` | Live exec vs go-linux | Five running Alpine machines per tool and 31 new command sessions each after warmup, through /bin/echo ready exiting successfully. Ratio of medians on this runner |
| `image.load` | OCI import vs go-linux | Eleven imports of the same local Alpine archive into empty stores, including verification on blood-linux and EROFS conversion on go-linux. Ratio of medians on this runner |
| `image.first` | First start after import vs go-linux | Eleven starts to first output immediately after import. Each pair uses the same archive. Ratio of medians on this runner |
| `image.total` | Import plus first start vs go-linux | Median of eleven per-trial sums of import and first start to output, excluding image inspection and deletion. Ratio of medians on this runner |
| `image.ready` | PostgreSQL TCP ready vs go-linux | Five empty PostgreSQL 16 databases, from local image to TCP readiness detected by pg_isready. Ratio of medians on this runner |
| `image.query` | First SQL from launch vs go-linux | From the same five launches through the first authenticated SQL response. Ratio of medians on this runner |
| `image.connect` | First psql and SELECT vs go-linux | First psql process on each of five servers, including TCP, SCRAM authentication, SELECT and exit. Ratio of medians on this runner |
| `image.reconnect` | psql reconnect and SELECT vs go-linux | After the first SQL response, 5 more psql processes per database with new TCP connections, SCRAM, SELECT and exit. Ratio of medians on this runner |
| `native.worst` | All container operations vs native Docker (worst) | Largest blood-linux to native Docker ratio across all container operations on this runner |
| `native.build` | Dockerfile build vs native Docker | Seven uncached builds through the same CLI. Docker uses BuildKit and blood-linux supports the classic API. Ratio of medians on this runner |
| `native.start` | Alpine to first output vs native Docker | Eleven fresh Alpine containers from a local image until /bin/echo ready first answers. Ratio of medians on this runner |
| `native.exit` | Alpine through exit vs native Docker | The same eleven Alpine starts through successful exit and cleanup. Ratio of medians on this runner |
| `native.exec` | Live exec vs native Docker | Thirty-one docker exec calls on a running Alpine container, including CLI startup through exit. Ratio of medians on this runner |
| `native.load` | OCI import vs native Docker | Eleven docker load calls on the same archive, removing the tag between imports. Layers may remain cached. Ratio of medians on this runner |
| `native.first` | First start after import vs native Docker | Eleven starts to first output immediately after import. Each pair uses the same archive. Ratio of medians on this runner |
| `native.total` | Import plus first start vs native Docker | Median of eleven per-trial sums of import and first start to output, excluding image inspection and deletion. Ratio of medians on this runner |
| `native.ready` | PostgreSQL TCP ready vs native Docker | Five empty PostgreSQL 16 databases, from local image to TCP readiness detected by pg_isready. Ratio of medians on this runner |
| `native.query` | First SQL from launch vs native Docker | From the same five launches through the first authenticated SQL response. Ratio of medians on this runner |
| `native.connect` | First psql and SELECT vs native Docker | First psql process on each of five servers, including TCP, SCRAM authentication, SELECT and exit. Ratio of medians on this runner |
| `native.reconnect` | psql reconnect and SELECT vs native Docker | After the first SQL response, 5 more psql processes per database with new TCP connections, SCRAM, SELECT and exit. Ratio of medians on this runner |
