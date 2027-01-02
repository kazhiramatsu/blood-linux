# KPIs (1b6c60a)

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
| **must** | Run time vs unkernel (worst) | below 1 | 0.33 | 0.33 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.17 | 0.17 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.56 | 0.58 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.45 | 0.45 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.67 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.63 | 0.63 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.17 | 0.17 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.51 | 2.56 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.88 | 0.93 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.34 | 8.15 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 18.28 | 18.24 | ✅ |
| record | First boot (ms) | at most 20 | 22.54 | 21.92 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.03 | 25.03 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 15.02 | 15.03 | — |
| **must** | Missing container timing pairs | at most 0 | 0 | 0 | ✅ |
| goal | All container operations vs both engines (worst) | below 1 | 2.41 | 2.41 | ⚠️ not reached yet |
| goal | All container operations vs go-linux (worst) | below 1 | 0.55 | 0.54 | ✅ |
| goal | Dockerfile build vs go-linux | below 1 | 0.10 | 0.10 | ✅ |
| goal | Alpine to first output vs go-linux | below 1 | 0.05 | 0.05 | ✅ |
| goal | Alpine through exit vs go-linux | below 1 | 0.06 | 0.05 | ✅ |
| goal | Live exec vs go-linux | below 1 | 0.11 | 0.11 | ✅ |
| goal | OCI import vs go-linux | below 1 | 0.53 | 0.54 | ✅ |
| goal | First start after import vs go-linux | below 1 | 0.05 | 0.05 | ✅ |
| goal | Import plus first start vs go-linux | below 1 | 0.10 | 0.10 | ✅ |
| goal | PostgreSQL TCP ready vs go-linux | below 1 | 0.38 | 0.35 | ✅ |
| goal | First SQL from launch vs go-linux | below 1 | 0.38 | 0.35 | ✅ |
| goal | First psql and SELECT vs go-linux | below 1 | 0.41 | 0.42 | ✅ |
| goal | psql reconnect and SELECT vs go-linux | below 1 | 0.55 | 0.52 | ✅ |
| goal | All container operations vs native Docker (worst) | below 1 | 2.41 | 2.41 | ⚠️ not reached yet |
| goal | Dockerfile build vs native Docker | below 1 | 0.09 | 0.09 | ✅ |
| goal | Alpine to first output vs native Docker | below 1 | 0.60 | 0.60 | ✅ |
| goal | Alpine through exit vs native Docker | below 1 | 0.43 | 0.45 | ✅ |
| goal | Live exec vs native Docker | below 1 | 0.54 | 0.55 | ✅ |
| goal | OCI import vs native Docker | below 1 | 0.44 | 0.47 | ✅ |
| goal | First start after import vs native Docker | below 1 | 0.45 | 0.46 | ✅ |
| goal | Import plus first start vs native Docker | below 1 | 0.44 | 0.46 | ✅ |
| goal | PostgreSQL TCP ready vs native Docker | below 1 | 2.41 | 2.41 | ⚠️ not reached yet |
| goal | First SQL from launch vs native Docker | below 1 | 2.40 | 2.40 | ⚠️ not reached yet |
| goal | First psql and SELECT vs native Docker | below 1 | 1.62 | 1.60 | ⚠️ not reached yet |
| goal | psql reconnect and SELECT vs native Docker | below 1 | 1.25 | 1.33 | ⚠️ not reached yet |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.10 | 0.11 | 0.19 | 0.33 | 0.12 | 0.24 |
| go-linux | 0.55 | 0.51 | 0.22 | 0.44 | 0.55 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 450.9 | 186.4 | 33.8 | 111.4 | 320.7 | 89.5 |
| unkernel in Node.js, with its JIT | 4470.3 | 1685.1 | 174.2 | 336.3 | 2600.2 | 368.8 |
| go-linux, with its JIT for basic blocks | 818.5 | 363.2 | 152.6 | 254.6 | 580.1 | 154.0 |
| blood-linux without translation | 6112.8 | 1654.8 | 90.0 | 818.2 | 4039.6 | 2091.7 |
| unkernel in Node.js, without its JIT | 9093.7 | 2639.6 | 171.9 | 1236.9 | 6211.7 | 3136.8 |

For blood-linux and unkernel with translation, peak memory is the median of 9 fresh processes per workload. Each runs three rounds. The first supplies time and instruction counts. See `results.tsv` for all peaks. Other engines use one process per workload.

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 37.0 | 34.7 | 34.5 | 70.4 | 37.1 | 34.7 |
| unkernel in Node.js, with its JIT | 203.0 | 197.1 | 202.1 | 226.6 | 203.6 | 199.3 |
| go-linux, with its JIT for basic blocks | 95.1 | 95.3 | 95.5 | 129.0 | 97.2 | 94.5 |
| blood-linux without translation | 34.7 | 32.4 | 30.2 | 63.8 | 34.6 | 30.4 |
| unkernel in Node.js, without its JIT | 160.6 | 177.5 | 158.6 | 191.1 | 156.7 | 159.0 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 5217.1 | 1935.5 | 233.5 | 1051.3 | 4272.6 | 1422.6 |
| unkernel in Node.js, with its JIT | 47750.7 | 16561.3 | 1524.1 | 3061.3 | 34012.0 | 5297.0 |
| go-linux, with its JIT for basic blocks | 8882.7 | 3265.9 | 523.0 | 2050.7 | 7363.6 | 2177.2 |
| blood-linux without translation | 72336.6 | 19459.5 | 746.0 | 10953.5 | 54325.7 | 30703.7 |
| unkernel in Node.js, without its JIT | 120128.4 | 32475.0 | 1587.5 | 17875.6 | 90236.8 | 48433.2 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.58 | 0.58 | — |
| A native process: BusyBox sh answers | 0.36 | 0.44 | — |
| blood-linux from a snapshot: its shell answers | 0.93 | 2.36 | 8.15 |
| blood-linux boots: its shell answers | 18.24 | 19.22 | 33.31 |
| blood-linux boots for the first time: its shell answers | 21.92 | 22.91 | 32.92 |
| unkernel boots: its shell answers | 312.97 | 379.24 | 202.18 |
| go-linux boots: its shell answers | 312.74 | 318.22 | 93.88 |

**Direct guest operations**. Both use the same Dockerfile builder with different guests for RUN. Imports start from an empty store. Build, start and exec use local images.

| Median time | blood-linux, ms | go-linux, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 74.33 | 728.23 | 0.102 |
| Alpine to first output | 29.89 | 561.68 | 0.053 |
| Alpine through exit | 31.21 | 574.26 | 0.054 |
| Live exec | 0.7932 | 7.2845 | 0.109 |
| OCI import | 29.49 | 54.78 | 0.538 |
| First start after import | 29.12 | 546.17 | 0.053 |
| Import plus first start | 58.45 | 600.74 | 0.097 |
| PostgreSQL TCP ready | 2846.99 | 8048.32 | 0.354 |
| First SQL from launch | 2878.25 | 8121.57 | 0.354 |
| First psql and SELECT | 30.18 | 72.55 | 0.416 |
| psql reconnect and SELECT | 15.48 | 29.52 | 0.524 |

| Million user instructions through exit | blood-linux | go-linux |
|---|---:|---:|
| Build | 310.2 | 3207.8 |
| Run | 124.0 | 2502.1 |
| OCI import | 122.1 | 479.6 |
| First start after import | 124.1 | 2526.4 |
| Import plus first start | 246.2 | 3006.4 |

**Native arm64 Docker comparison**. The same Docker CLI talks to both servers. Docker uses BuildKit. Both builds disable the layer cache.

| Median time | blood-linux, ms | Docker Engine, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 87.86 | 997.82 | 0.088 |
| Alpine to first output | 46.27 | 76.58 | 0.604 |
| Alpine through exit | 50.69 | 113.24 | 0.448 |
| Live exec | 19.0073 | 34.6621 | 0.548 |
| OCI import | 41.27 | 88.61 | 0.466 |
| First start after import | 47.38 | 102.31 | 0.463 |
| Import plus first start | 89.13 | 192.37 | 0.463 |
| PostgreSQL TCP ready | 2876.38 | 1194.65 | 2.408 |
| First SQL from launch | 2908.95 | 1214.54 | 2.395 |
| First psql and SELECT | 31.86 | 19.89 | 1.601 |
| psql reconnect and SELECT | 16.74 | 12.57 | 1.332 |

**PostgreSQL 16 Alpine**, medians of 5 fresh initializations from a local image using the blood-linux library

| Image to mount, ms | TCP ready, ms | First SQL from launch, ms | First psql and SELECT, ms | Reconnect and SELECT, ms |
|---:|---:|---:|---:|---:|
| 200.87 | 2846.99 | 2878.25 | 30.18 | 15.48 |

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
