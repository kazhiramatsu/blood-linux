# KPIs (1ddde92)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | — | — | AMD EPYC 9V45 96-Core Processor | — |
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
| **must** | Run time vs unkernel (worst) | below 1 | 0.57 | 0.48 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.26 | 0.247 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.60 | 0.55 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.51 | 0.47 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.92 | 0.90 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.87 | 0.84 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.33 | 0.29 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.21 | 0.21 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | — | — | — not measured |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.43 | 2.45 | ✅ |
| goal | Start from a snapshot (ms) | at most 2 | 1.31 | 0.89 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 9.00 | 8.93 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 22.73 | 15.27 | ✅ |
| record | First boot (ms) | at most 20 | 21.98 | 22.16 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.38 | 24.87 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 15.05 | 15.08 | — |
| **must** | Missing container timing pairs | at most 0 | 0 | 0 | ✅ |
| goal | All container operations vs both engines (worst) | below 1 | — | — | — not measured |
| goal | All container operations vs go-linux (worst) | below 1 | — | 0.57 | ✅ |
| goal | Dockerfile build vs go-linux | below 1 | — | 0.12 | ✅ |
| goal | Alpine to first output vs go-linux | below 1 | — | 0.06 | ✅ |
| goal | Alpine through exit vs go-linux | below 1 | — | 0.06 | ✅ |
| goal | Live exec vs go-linux | below 1 | — | 0.11 | ✅ |
| goal | OCI import vs go-linux | below 1 | — | 0.57 | ✅ |
| goal | First start after import vs go-linux | below 1 | — | 0.07 | ✅ |
| goal | Import plus first start vs go-linux | below 1 | — | 0.11 | ✅ |
| goal | PostgreSQL TCP ready vs go-linux | below 1 | — | 0.38 | ✅ |
| goal | First SQL from launch vs go-linux | below 1 | — | 0.38 | ✅ |
| goal | First psql and SELECT vs go-linux | below 1 | — | 0.39 | ✅ |
| goal | psql reconnect and SELECT vs go-linux | below 1 | — | 0.49 | ✅ |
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
| unkernel | 0.16 | 0.18 | 0.20 | 0.48 | 0.18 | 0.44 |
| go-linux | 0.55 | 0.55 | 0.34 | 0.51 | 0.50 | 0.43 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 379.1 | 136.9 | 15.5 | 96.5 | 238.1 | 73.4 |
| unkernel in Node.js, with its JIT | 2310.2 | 763.4 | 77.3 | 202.1 | 1295.7 | 166.8 |
| go-linux, with its JIT for basic blocks | 690.8 | 249.9 | 45.7 | 187.7 | 477.3 | 170.4 |
| blood-linux without translation | 8481.0 | 2256.0 | 60.7 | 486.9 | 2885.6 | 1421.3 |
| unkernel in Node.js, without its JIT | 9474.2 | 2516.2 | 85.2 | 613.9 | 3417.3 | 1601.4 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 37.6 | 37.6 | 35.6 | 71.3 | 39.9 | 37.6 |
| unkernel in Node.js, with its JIT | 190.1 | 190.6 | 190.5 | 243.4 | 195.5 | 194.5 |
| go-linux, with its JIT for basic blocks | 102.1 | 101.5 | 104.3 | 134.3 | 103.6 | 101.3 |
| blood-linux without translation | 35.4 | 31.2 | 30.9 | 64.5 | 35.4 | 30.9 |
| unkernel in Node.js, without its JIT | 156.7 | 159.2 | 164.1 | 186.1 | 159.8 | 154.6 |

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
| A native process: /bin/true, start to end | 0.53 | 0.53 | — |
| A native process: BusyBox sh answers | 0.36 | 0.47 | — |
| blood-linux from a snapshot: its shell answers | 0.89 | 2.08 | 8.93 |
| blood-linux boots: its shell answers | 15.27 | 15.88 | 34.10 |
| blood-linux boots for the first time: its shell answers | 22.16 | 23.28 | 33.82 |
| unkernel boots: its shell answers | 251.28 | 299.10 | 189.37 |
| go-linux boots: its shell answers | 234.15 | 239.40 | 99.70 |

**Direct guest operations**. Both use the same Dockerfile builder with different guests for RUN. Imports start from an empty store. Build, start and exec use local images.

| Median time | blood-linux, ms | go-linux, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 74.91 | 620.20 | 0.121 |
| Alpine to first output | 26.11 | 429.68 | 0.061 |
| Alpine through exit | 27.80 | 437.28 | 0.064 |
| Live exec | 0.4401 | 4.1263 | 0.107 |
| OCI import | 26.24 | 46.12 | 0.569 |
| First start after import | 27.58 | 423.21 | 0.065 |
| Import plus first start | 53.74 | 470.16 | 0.114 |
| PostgreSQL TCP ready | 2209.88 | 5766.97 | 0.383 |
| First SQL from launch | 2231.25 | 5812.13 | 0.384 |
| First psql and SELECT | 20.52 | 52.62 | 0.390 |
| psql reconnect and SELECT | 12.54 | 25.83 | 0.486 |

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
| 178.02 | 2209.88 | 2231.25 | 20.52 | 12.54 |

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
