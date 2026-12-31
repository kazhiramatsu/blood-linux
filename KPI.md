# KPIs (605d3ee)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3460 | 3460 | — |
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
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.20 | 0.20 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.70 | 0.70 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.52 | 0.51 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.72 | 0.72 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.68 | 0.68 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.30 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.17 | 0.17 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.62 | 2.69 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.44 | 0.47 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.28 | 8.78 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.05 | 0.05 | ✅ |
| goal | Boot (ms) | at most 20 | 9.53 | 9.92 | ✅ |
| record | First boot (ms) | at most 20 | 12.50 | 12.88 | — |
| record | Size of a snapshot (MB) | at most 16 | 24.77 | 25.31 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 15.00 | 15.07 | — |
| **must** | Missing container timing pairs | at most 0 | 0 | 0 | ✅ |
| goal | All container operations vs both engines (worst) | below 1 | 1.97 | 1.99 | ⚠️ not reached yet |
| goal | All container operations vs go-linux (worst) | below 1 | 0.66 | 0.64 | ✅ |
| goal | Dockerfile build vs go-linux | below 1 | 0.12 | 0.11 | ✅ |
| goal | Alpine to first output vs go-linux | below 1 | 0.06 | 0.05 | ✅ |
| goal | Alpine through exit vs go-linux | below 1 | 0.06 | 0.06 | ✅ |
| goal | Live exec vs go-linux | below 1 | 0.10 | 0.09 | ✅ |
| goal | OCI import vs go-linux | below 1 | 0.50 | 0.52 | ✅ |
| goal | First start after import vs go-linux | below 1 | 0.06 | 0.05 | ✅ |
| goal | Import plus first start vs go-linux | below 1 | 0.11 | 0.10 | ✅ |
| goal | PostgreSQL TCP ready vs go-linux | below 1 | 0.44 | 0.41 | ✅ |
| goal | First SQL from launch vs go-linux | below 1 | 0.45 | 0.41 | ✅ |
| goal | First psql and SELECT vs go-linux | below 1 | 0.55 | 0.50 | ✅ |
| goal | psql reconnect and SELECT vs go-linux | below 1 | 0.66 | 0.64 | ✅ |
| goal | All container operations vs native Docker (worst) | below 1 | 1.97 | 1.99 | ⚠️ not reached yet |
| goal | Dockerfile build vs native Docker | below 1 | 0.06 | 0.06 | ✅ |
| goal | Alpine to first output vs native Docker | below 1 | 0.57 | 0.59 | ✅ |
| goal | Alpine through exit vs native Docker | below 1 | 0.47 | 0.48 | ✅ |
| goal | Live exec vs native Docker | below 1 | 0.53 | 0.53 | ✅ |
| goal | OCI import vs native Docker | below 1 | 0.51 | 0.54 | ✅ |
| goal | First start after import vs native Docker | below 1 | 0.42 | 0.42 | ✅ |
| goal | Import plus first start vs native Docker | below 1 | 0.47 | 0.47 | ✅ |
| goal | PostgreSQL TCP ready vs native Docker | below 1 | 1.97 | 1.99 | ⚠️ not reached yet |
| goal | First SQL from launch vs native Docker | below 1 | 1.96 | 1.98 | ⚠️ not reached yet |
| goal | First psql and SELECT vs native Docker | below 1 | 1.34 | 1.27 | ⚠️ not reached yet |
| goal | psql reconnect and SELECT vs native Docker | below 1 | 1.15 | 1.16 | ⚠️ not reached yet |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.15 | 0.22 | 0.33 | 0.15 | 0.31 |
| go-linux | 0.56 | 0.54 | 0.31 | 0.48 | 0.59 | 0.70 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 311.2 | 130.1 | 16.4 | 107.5 | 217.8 | 72.9 |
| unkernel in Node.js, with its JIT | 2569.7 | 874.9 | 73.8 | 325.4 | 1431.9 | 235.8 |
| go-linux, with its JIT for basic blocks | 551.7 | 239.9 | 53.0 | 224.3 | 371.4 | 104.9 |
| blood-linux without translation | 4801.7 | 1303.0 | 48.9 | 656.9 | 3216.5 | 1482.2 |
| unkernel in Node.js, without its JIT | 6677.2 | 1817.0 | 87.4 | 927.9 | 4592.7 | 2115.8 |

For blood-linux and unkernel with translation, peak memory is the median of 9 fresh processes per workload. Each runs three rounds. The first supplies time and instruction counts. See `results.tsv` for all peaks. Other engines use one process per workload.

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.6 | 34.4 | 70.2 | 37.0 | 34.6 |
| unkernel in Node.js, with its JIT | 197.9 | 198.3 | 202.6 | 227.5 | 203.5 | 202.6 |
| go-linux, with its JIT for basic blocks | 94.9 | 95.0 | 96.7 | 128.2 | 97.0 | 94.0 |
| blood-linux without translation | 34.6 | 30.2 | 30.2 | 63.8 | 34.6 | 30.2 |
| unkernel in Node.js, without its JIT | 156.8 | 156.4 | 158.6 | 188.6 | 156.6 | 158.0 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 5219.7 | 1933.7 | 232.2 | 1053.2 | 4268.9 | 1422.5 |
| unkernel in Node.js, with its JIT | 47095.9 | 16526.5 | 1542.4 | 3083.2 | 32624.7 | 5315.3 |
| go-linux, with its JIT for basic blocks | 8872.7 | 3256.9 | 513.5 | 2070.5 | 7348.4 | 2184.4 |
| blood-linux without translation | 72335.6 | 19459.7 | 746.0 | 10953.3 | 54372.2 | 30703.5 |
| unkernel in Node.js, without its JIT | 120036.1 | 32439.7 | 1571.7 | 17902.3 | 90151.3 | 48449.3 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.29 | 0.29 | — |
| A native process: BusyBox sh answers | 0.17 | 0.22 | — |
| blood-linux from a snapshot: its shell answers | 0.47 | 1.34 | 8.78 |
| blood-linux boots: its shell answers | 9.92 | 10.48 | 33.17 |
| blood-linux boots for the first time: its shell answers | 12.88 | 13.60 | 32.84 |
| unkernel boots: its shell answers | 212.51 | 265.35 | 199.48 |
| go-linux boots: its shell answers | 209.84 | 214.41 | 93.48 |

**Direct guest operations**. Both use the same Dockerfile builder with different guests for RUN. Imports start from an empty store. Build, start and exec use local images.

| Median time | blood-linux, ms | go-linux, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 55.48 | 488.71 | 0.114 |
| Alpine to first output | 19.98 | 372.02 | 0.054 |
| Alpine through exit | 21.28 | 381.47 | 0.056 |
| Live exec | 0.3351 | 3.8609 | 0.087 |
| OCI import | 25.31 | 49.06 | 0.516 |
| First start after import | 18.60 | 371.57 | 0.050 |
| Import plus first start | 44.12 | 420.72 | 0.105 |
| PostgreSQL TCP ready | 1777.29 | 4320.46 | 0.411 |
| First SQL from launch | 1796.88 | 4357.18 | 0.412 |
| First psql and SELECT | 19.09 | 38.33 | 0.498 |
| psql reconnect and SELECT | 11.01 | 17.29 | 0.637 |

| Million user instructions through exit | blood-linux | go-linux |
|---|---:|---:|
| Build | 309.7 | 3239.2 |
| Run | 123.6 | 2523.2 |
| OCI import | 122.1 | 479.5 |
| First start after import | 123.6 | 2520.4 |
| Import plus first start | 245.7 | 2999.8 |

**Native arm64 Docker comparison**. The same Docker CLI talks to both servers. Docker uses BuildKit. Both builds disable the layer cache.

| Median time | blood-linux, ms | Docker Engine, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 63.17 | 997.75 | 0.063 |
| Alpine to first output | 32.64 | 55.70 | 0.586 |
| Alpine through exit | 37.58 | 78.36 | 0.480 |
| Live exec | 12.4159 | 23.3444 | 0.532 |
| OCI import | 33.54 | 62.29 | 0.538 |
| First start after import | 32.01 | 75.52 | 0.424 |
| Import plus first start | 65.19 | 138.87 | 0.469 |
| PostgreSQL TCP ready | 1821.12 | 915.16 | 1.990 |
| First SQL from launch | 1840.50 | 929.96 | 1.979 |
| First psql and SELECT | 19.37 | 15.24 | 1.272 |
| psql reconnect and SELECT | 11.69 | 10.03 | 1.165 |

**PostgreSQL 16 Alpine**, medians of 5 fresh initializations from a local image using the blood-linux library

| Image to mount, ms | TCP ready, ms | First SQL from launch, ms | First psql and SELECT, ms | Reconnect and SELECT, ms |
|---:|---:|---:|---:|---:|
| 171.79 | 1777.29 | 1796.88 | 19.09 | 11.01 |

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
