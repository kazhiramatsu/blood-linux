# KPIs (1ddde92)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3401 | — |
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
| **must** | Run time vs unkernel (worst) | below 1 | 0.34 | 0.34 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.17 | 0.18 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.61 | 0.60 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.48 | 0.48 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.68 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.64 | 0.63 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.29 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.20 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.17 | 0.18 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.56 | 2.60 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.89 | 0.84 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.53 | 8.19 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 18.01 | 17.04 | ✅ |
| record | First boot (ms) | at most 20 | 22.69 | 21.84 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.03 | 24.76 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.97 | 14.95 | — |
| **must** | Missing container timing pairs | at most 0 | 0 | 0 | ✅ |
| goal | All container operations vs both engines (worst) | below 1 | 2.73 | 2.72 | ⚠️ not reached yet |
| goal | All container operations vs go-linux (worst) | below 1 | 0.56 | 0.57 | ✅ |
| goal | Dockerfile build vs go-linux | below 1 | 0.11 | 0.11 | ✅ |
| goal | Alpine to first output vs go-linux | below 1 | 0.06 | 0.05 | ✅ |
| goal | Alpine through exit vs go-linux | below 1 | 0.06 | 0.06 | ✅ |
| goal | Live exec vs go-linux | below 1 | 0.11 | 0.11 | ✅ |
| goal | OCI import vs go-linux | below 1 | 0.56 | 0.56 | ✅ |
| goal | First start after import vs go-linux | below 1 | 0.06 | 0.05 | ✅ |
| goal | Import plus first start vs go-linux | below 1 | 0.10 | 0.10 | ✅ |
| goal | PostgreSQL TCP ready vs go-linux | below 1 | 0.41 | 0.41 | ✅ |
| goal | First SQL from launch vs go-linux | below 1 | 0.41 | 0.41 | ✅ |
| goal | First psql and SELECT vs go-linux | below 1 | 0.42 | 0.43 | ✅ |
| goal | psql reconnect and SELECT vs go-linux | below 1 | 0.53 | 0.57 | ✅ |
| goal | All container operations vs native Docker (worst) | below 1 | 2.73 | 2.72 | ⚠️ not reached yet |
| goal | Dockerfile build vs native Docker | below 1 | 0.09 | 0.09 | ✅ |
| goal | Alpine to first output vs native Docker | below 1 | 0.57 | 0.62 | ✅ |
| goal | Alpine through exit vs native Docker | below 1 | 0.43 | 0.49 | ✅ |
| goal | Live exec vs native Docker | below 1 | 0.54 | 0.54 | ✅ |
| goal | OCI import vs native Docker | below 1 | 0.47 | 0.47 | ✅ |
| goal | First start after import vs native Docker | below 1 | 0.44 | 0.47 | ✅ |
| goal | Import plus first start vs native Docker | below 1 | 0.45 | 0.47 | ✅ |
| goal | PostgreSQL TCP ready vs native Docker | below 1 | 2.73 | 2.72 | ⚠️ not reached yet |
| goal | First SQL from launch vs native Docker | below 1 | 2.71 | 2.70 | ⚠️ not reached yet |
| goal | First psql and SELECT vs native Docker | below 1 | 1.61 | 1.64 | ⚠️ not reached yet |
| goal | psql reconnect and SELECT vs native Docker | below 1 | 1.22 | 1.25 | ⚠️ not reached yet |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.11 | 0.12 | 0.21 | 0.34 | 0.14 | 0.24 |
| go-linux | 0.60 | 0.57 | 0.24 | 0.44 | 0.59 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 493.4 | 204.2 | 35.5 | 112.3 | 341.0 | 88.7 |
| unkernel in Node.js, with its JIT | 4527.5 | 1712.1 | 168.6 | 335.0 | 2477.4 | 368.9 |
| go-linux, with its JIT for basic blocks | 818.5 | 356.8 | 145.0 | 255.3 | 580.6 | 154.0 |
| blood-linux without translation | 6098.7 | 1660.7 | 91.6 | 817.9 | 4048.4 | 2095.2 |
| unkernel in Node.js, without its JIT | 9083.0 | 2644.6 | 172.0 | 1237.5 | 6207.8 | 3122.5 |

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.5 | 34.5 | 70.1 | 39.2 | 34.4 |
| unkernel in Node.js, with its JIT | 209.0 | 208.0 | 195.7 | 225.3 | 203.9 | 196.5 |
| go-linux, with its JIT for basic blocks | 94.7 | 94.6 | 94.8 | 128.6 | 97.0 | 93.9 |
| blood-linux without translation | 34.7 | 32.4 | 30.2 | 63.8 | 34.6 | 30.4 |
| unkernel in Node.js, without its JIT | 166.8 | 169.1 | 161.1 | 188.5 | 167.0 | 159.8 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 5606.6 | 2082.9 | 237.5 | 1089.6 | 4513.6 | 1426.5 |
| unkernel in Node.js, with its JIT | 47622.9 | 16498.1 | 1533.0 | 3043.0 | 32748.6 | 5281.2 |
| go-linux, with its JIT for basic blocks | 8883.0 | 3271.3 | 515.0 | 2048.7 | 7362.5 | 2180.9 |
| blood-linux without translation | 72338.6 | 19460.2 | 746.0 | 10953.6 | 54363.3 | 30703.8 |
| unkernel in Node.js, without its JIT | 120225.2 | 32575.0 | 1689.6 | 17982.1 | 90265.0 | 48549.8 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.50 | 0.50 | — |
| A native process: BusyBox sh answers | 0.32 | 0.40 | — |
| blood-linux from a snapshot: its shell answers | 0.84 | 2.07 | 8.19 |
| blood-linux boots: its shell answers | 17.04 | 17.95 | 33.02 |
| blood-linux boots for the first time: its shell answers | 21.84 | 22.71 | 32.83 |
| unkernel boots: its shell answers | 295.30 | 351.60 | 203.05 |
| go-linux boots: its shell answers | 304.75 | 309.83 | 93.59 |

**Direct guest operations**. Both use the same Dockerfile builder with different guests for RUN. Imports start from an empty store. Build, start and exec use local images.

| Median time | blood-linux, ms | go-linux, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 77.39 | 709.43 | 0.109 |
| Alpine to first output | 28.09 | 517.38 | 0.054 |
| Alpine through exit | 29.54 | 528.46 | 0.056 |
| Live exec | 0.7480 | 6.7025 | 0.112 |
| OCI import | 30.31 | 54.13 | 0.560 |
| First start after import | 28.18 | 514.63 | 0.055 |
| Import plus first start | 58.48 | 568.61 | 0.103 |
| PostgreSQL TCP ready | 3084.98 | 7476.09 | 0.413 |
| First SQL from launch | 3117.12 | 7548.03 | 0.413 |
| First psql and SELECT | 30.58 | 71.94 | 0.425 |
| psql reconnect and SELECT | 15.69 | 27.32 | 0.574 |

| Million user instructions through exit | blood-linux | go-linux |
|---|---:|---:|
| Build | 322.6 | 3215.3 |
| Run | 125.9 | 2509.3 |
| OCI import | 121.9 | 479.6 |
| First start after import | 125.9 | 2507.1 |
| Import plus first start | 247.8 | 2986.7 |

**Native arm64 Docker comparison**. The same Docker CLI talks to both servers. Docker uses BuildKit. Both builds disable the layer cache.

| Median time | blood-linux, ms | Docker Engine, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 90.75 | 993.65 | 0.091 |
| Alpine to first output | 45.63 | 73.67 | 0.619 |
| Alpine through exit | 50.39 | 102.37 | 0.492 |
| Live exec | 17.0453 | 31.5832 | 0.540 |
| OCI import | 41.01 | 87.34 | 0.470 |
| First start after import | 45.53 | 95.91 | 0.475 |
| Import plus first start | 86.77 | 183.25 | 0.473 |
| PostgreSQL TCP ready | 3025.06 | 1112.84 | 2.718 |
| First SQL from launch | 3055.33 | 1131.25 | 2.701 |
| First psql and SELECT | 30.29 | 18.46 | 1.641 |
| psql reconnect and SELECT | 15.39 | 12.31 | 1.250 |

**PostgreSQL 16 Alpine**, medians of 5 fresh initializations from a local image using the blood-linux library

| Image to mount, ms | TCP ready, ms | First SQL from launch, ms | First psql and SELECT, ms | Reconnect and SELECT, ms |
|---:|---:|---:|---:|---:|
| 198.78 | 3084.98 | 3117.12 | 30.58 | 15.69 |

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
