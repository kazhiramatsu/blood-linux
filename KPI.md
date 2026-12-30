# KPIs (98237c4)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
| **must** | Wrong results | at most 0 | 0 | 0 | ✅ |
| **must** | Failed boots | at most 0 | 0 | 0 | ✅ |
| **must** | Failed process checks | at most 0 | — | 0 | ✅ |
| **must** | Failed image checks | at most 0 | — | 0 | ✅ |
| **must** | Failed Dockerfile checks | at most 0 | — | 0 | ✅ |
| **must** | Failed or skipped Docker CLI tests | at most 0 | — | 0 | ✅ |
| **must** | Failed Dockerfile example checks | at most 0 | — | 0 | ✅ |
| **must** | Failed live container checks | at most 0 | — | 0 | ✅ |
| **must** | Failed PostgreSQL checks | at most 0 | — | 0 | ✅ |
| **must** | Failed processor tests | at most 0 | 0 | 0 | ✅ |
| **must** | Run time vs unkernel (worst) | below 1 | 0.34 | 0.33 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.18 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.67 | 0.64 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.50 | 0.50 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.67 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.63 | 0.63 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.29 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.20 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.18 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.55 | 2.60 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.87 | 0.93 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.33 | 8.50 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 18.48 | 19.00 | ✅ |
| record | First boot (ms) | at most 20 | 22.96 | 23.40 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.02 | 24.76 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.98 | 14.93 | — |
| **must** | Missing container timing pairs | at most 0 | — | 0 | ✅ |
| goal | All container operations vs both engines (worst) | below 1 | — | 2.75 | ⚠️ not reached yet |
| goal | All container operations vs go-linux (worst) | below 1 | — | 0.58 | ✅ |
| goal | Dockerfile build vs go-linux | below 1 | — | 0.11 | ✅ |
| goal | Alpine to first output vs go-linux | below 1 | — | 0.06 | ✅ |
| goal | Alpine through exit vs go-linux | below 1 | — | 0.06 | ✅ |
| goal | Live exec vs go-linux | below 1 | — | 0.11 | ✅ |
| goal | OCI import vs go-linux | below 1 | — | 0.57 | ✅ |
| goal | First start after import vs go-linux | below 1 | — | 0.05 | ✅ |
| goal | Import plus first start vs go-linux | below 1 | — | 0.10 | ✅ |
| goal | PostgreSQL TCP ready vs go-linux | below 1 | — | 0.42 | ✅ |
| goal | First SQL from launch vs go-linux | below 1 | — | 0.42 | ✅ |
| goal | First psql and SELECT vs go-linux | below 1 | — | 0.46 | ✅ |
| goal | psql reconnect and SELECT vs go-linux | below 1 | — | 0.58 | ✅ |
| goal | All container operations vs native Docker (worst) | below 1 | — | 2.75 | ⚠️ not reached yet |
| goal | Dockerfile build vs native Docker | below 1 | — | 0.10 | ✅ |
| goal | Alpine to first output vs native Docker | below 1 | — | 0.64 | ✅ |
| goal | Alpine through exit vs native Docker | below 1 | — | 0.51 | ✅ |
| goal | Live exec vs native Docker | below 1 | — | 0.54 | ✅ |
| goal | OCI import vs native Docker | below 1 | — | 0.48 | ✅ |
| goal | First start after import vs native Docker | below 1 | — | 0.48 | ✅ |
| goal | Import plus first start vs native Docker | below 1 | — | 0.48 | ✅ |
| goal | PostgreSQL TCP ready vs native Docker | below 1 | — | 2.75 | ⚠️ not reached yet |
| goal | First SQL from launch vs native Docker | below 1 | — | 2.74 | ⚠️ not reached yet |
| goal | First psql and SELECT vs native Docker | below 1 | — | 1.68 | ⚠️ not reached yet |
| goal | psql reconnect and SELECT vs native Docker | below 1 | — | 1.22 | ⚠️ not reached yet |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.11 | 0.12 | 0.21 | 0.33 | 0.14 | 0.24 |
| go-linux | 0.62 | 0.60 | 0.23 | 0.45 | 0.64 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 511.7 | 210.3 | 36.4 | 112.2 | 361.1 | 89.0 |
| unkernel in Node.js, with its JIT | 4837.5 | 1739.9 | 171.5 | 336.2 | 2514.6 | 366.7 |
| go-linux, with its JIT for basic blocks | 823.2 | 349.2 | 155.4 | 247.8 | 564.9 | 153.4 |
| blood-linux without translation | 6105.9 | 1658.8 | 92.8 | 816.2 | 4039.9 | 2093.4 |
| unkernel in Node.js, without its JIT | 9061.5 | 2666.9 | 177.0 | 1234.4 | 6230.6 | 3122.7 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.5 | 34.3 | 70.0 | 39.1 | 34.3 |
| unkernel in Node.js, with its JIT | 196.1 | 195.6 | 195.9 | 238.1 | 201.6 | 194.5 |
| go-linux, with its JIT for basic blocks | 94.7 | 95.1 | 95.1 | 128.6 | 97.2 | 94.7 |
| blood-linux without translation | 34.7 | 32.4 | 30.2 | 63.9 | 34.7 | 30.4 |
| unkernel in Node.js, without its JIT | 163.0 | 163.6 | 155.8 | 197.4 | 157.9 | 159.3 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 5714.2 | 2120.5 | 238.7 | 1089.2 | 4631.5 | 1426.8 |
| unkernel in Node.js, with its JIT | 49063.8 | 16501.8 | 1509.8 | 3044.0 | 33403.3 | 5305.9 |
| go-linux, with its JIT for basic blocks | 8880.4 | 3263.4 | 517.1 | 2050.4 | 7354.9 | 2175.7 |
| blood-linux without translation | 72336.6 | 19459.4 | 745.9 | 10953.7 | 54348.4 | 30703.6 |
| unkernel in Node.js, without its JIT | 120079.3 | 32468.5 | 1576.3 | 17874.8 | 90239.4 | 48429.5 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.56 | 0.56 | — |
| A native process: BusyBox sh answers | 0.36 | 0.44 | — |
| blood-linux from a snapshot: its shell answers | 0.93 | 2.33 | 8.50 |
| blood-linux boots: its shell answers | 19.00 | 20.03 | 32.95 |
| blood-linux boots for the first time: its shell answers | 23.40 | 24.31 | 32.69 |
| unkernel boots: its shell answers | 311.54 | 370.81 | 201.43 |
| go-linux boots: its shell answers | 317.73 | 324.32 | 93.93 |

**Direct guest operations**. Both use the same Dockerfile builder with different guests for RUN. Imports start from an empty store. Build, start and exec use local images.

| Median time | blood-linux, ms | go-linux, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 83.45 | 731.34 | 0.114 |
| Alpine to first output | 30.01 | 531.12 | 0.056 |
| Alpine through exit | 31.13 | 541.87 | 0.057 |
| Live exec | 0.7801 | 7.1649 | 0.109 |
| OCI import | 31.06 | 54.67 | 0.568 |
| First start after import | 29.18 | 536.24 | 0.054 |
| Import plus first start | 60.38 | 591.43 | 0.102 |
| PostgreSQL TCP ready | 3219.81 | 7699.85 | 0.418 |
| First SQL from launch | 3253.14 | 7771.33 | 0.419 |
| First psql and SELECT | 33.10 | 71.21 | 0.465 |
| psql reconnect and SELECT | 16.06 | 27.58 | 0.582 |

| Million user instructions through exit | blood-linux | go-linux |
|---|---:|---:|
| Build | 328.5 | 3207.4 |
| Run | 126.2 | 2509.1 |
| OCI import | 121.9 | 479.5 |
| First start after import | 126.2 | 2512.2 |
| Import plus first start | 248.1 | 2991.6 |

**Native arm64 Docker comparison**. The same Docker CLI talks to both servers. Docker uses BuildKit. Both builds disable the layer cache.

| Median time | blood-linux, ms | Docker Engine, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 95.26 | 983.15 | 0.097 |
| Alpine to first output | 47.45 | 74.54 | 0.637 |
| Alpine through exit | 52.09 | 103.01 | 0.506 |
| Live exec | 17.0381 | 31.7887 | 0.536 |
| OCI import | 41.35 | 86.88 | 0.476 |
| First start after import | 46.43 | 95.97 | 0.484 |
| Import plus first start | 88.50 | 182.60 | 0.485 |
| PostgreSQL TCP ready | 3221.49 | 1170.25 | 2.753 |
| First SQL from launch | 3253.55 | 1189.42 | 2.735 |
| First psql and SELECT | 32.06 | 19.04 | 1.684 |
| psql reconnect and SELECT | 15.79 | 12.90 | 1.224 |

**PostgreSQL 16 Alpine**, medians of 5 fresh initializations from a local image using the blood-linux library

| Image to mount, ms | TCP ready, ms | First SQL from launch, ms | First psql and SELECT, ms | Reconnect and SELECT, ms |
|---:|---:|---:|---:|---:|
| 201.66 | 3219.81 | 3253.14 | 33.10 | 16.06 |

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
