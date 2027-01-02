# KPIs (14ed23c)

| Kind | KPI | Limit | Before | Now | Verdict |
|---|---|---|---|---|---|
| record | Workloads | at least 6 | 6 | 6 | — |
| record | Processor of the host | at least 0 | 3401 | 3460 | — |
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
| **must** | Run time vs go-linux (worst) | below 1 | 0.70 | 0.71 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.51 | 0.52 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.72 | 0.72 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.68 | 0.68 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.17 | 0.17 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.69 | 2.59 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.93 | 0.49 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.78 | 8.31 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.05 | 0.05 | ✅ |
| goal | Boot (ms) | at most 20 | 18.24 | 9.87 | ✅ |
| record | First boot (ms) | at most 20 | 12.88 | 13.00 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.03 | 25.05 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 15.03 | 15.03 | — |
| **must** | Missing container timing pairs | at most 0 | 0 | 0 | ✅ |
| goal | All container operations vs both engines (worst) | below 1 | 1.99 | 2.00 | ⚠️ not reached yet |
| goal | All container operations vs go-linux (worst) | below 1 | 0.64 | 0.63 | ✅ |
| goal | Dockerfile build vs go-linux | below 1 | 0.11 | 0.12 | ✅ |
| goal | Alpine to first output vs go-linux | below 1 | 0.05 | 0.06 | ✅ |
| goal | Alpine through exit vs go-linux | below 1 | 0.06 | 0.06 | ✅ |
| goal | Live exec vs go-linux | below 1 | 0.09 | 0.09 | ✅ |
| goal | OCI import vs go-linux | below 1 | 0.52 | 0.51 | ✅ |
| goal | First start after import vs go-linux | below 1 | 0.05 | 0.05 | ✅ |
| goal | Import plus first start vs go-linux | below 1 | 0.10 | 0.11 | ✅ |
| goal | PostgreSQL TCP ready vs go-linux | below 1 | 0.41 | 0.43 | ✅ |
| goal | First SQL from launch vs go-linux | below 1 | 0.41 | 0.43 | ✅ |
| goal | First psql and SELECT vs go-linux | below 1 | 0.50 | 0.53 | ✅ |
| goal | psql reconnect and SELECT vs go-linux | below 1 | 0.64 | 0.63 | ✅ |
| goal | All container operations vs native Docker (worst) | below 1 | 1.99 | 2.00 | ⚠️ not reached yet |
| goal | Dockerfile build vs native Docker | below 1 | 0.06 | 0.06 | ✅ |
| goal | Alpine to first output vs native Docker | below 1 | 0.59 | 0.57 | ✅ |
| goal | Alpine through exit vs native Docker | below 1 | 0.48 | 0.45 | ✅ |
| goal | Live exec vs native Docker | below 1 | 0.53 | 0.53 | ✅ |
| goal | OCI import vs native Docker | below 1 | 0.54 | 0.52 | ✅ |
| goal | First start after import vs native Docker | below 1 | 0.42 | 0.44 | ✅ |
| goal | Import plus first start vs native Docker | below 1 | 0.47 | 0.48 | ✅ |
| goal | PostgreSQL TCP ready vs native Docker | below 1 | 1.99 | 2.00 | ⚠️ not reached yet |
| goal | First SQL from launch vs native Docker | below 1 | 1.98 | 1.99 | ⚠️ not reached yet |
| goal | First psql and SELECT vs native Docker | below 1 | 1.27 | 1.30 | ⚠️ not reached yet |
| goal | psql reconnect and SELECT vs native Docker | below 1 | 1.16 | 1.14 | ⚠️ not reached yet |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.12 | 0.15 | 0.22 | 0.33 | 0.15 | 0.31 |
| go-linux | 0.57 | 0.54 | 0.32 | 0.48 | 0.59 | 0.71 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 312.3 | 131.7 | 16.5 | 107.7 | 217.5 | 72.9 |
| unkernel in Node.js, with its JIT | 2549.2 | 863.5 | 73.5 | 323.2 | 1429.4 | 236.7 |
| go-linux, with its JIT for basic blocks | 547.7 | 243.2 | 52.2 | 222.3 | 371.8 | 103.2 |
| blood-linux without translation | 4819.7 | 1304.0 | 48.2 | 656.2 | 3216.9 | 1460.0 |
| unkernel in Node.js, without its JIT | 6666.5 | 1822.1 | 87.8 | 926.8 | 4587.5 | 2112.1 |

For blood-linux and unkernel with translation, peak memory is the median of 9 fresh processes per workload. Each runs three rounds. The first supplies time and instruction counts. See `results.tsv` for all peaks. Other engines use one process per workload.

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 37.0 | 34.8 | 34.6 | 70.4 | 37.2 | 34.8 |
| unkernel in Node.js, with its JIT | 202.0 | 198.9 | 206.9 | 228.0 | 204.3 | 201.1 |
| go-linux, with its JIT for basic blocks | 95.5 | 95.6 | 97.3 | 129.2 | 97.4 | 94.8 |
| blood-linux without translation | 34.6 | 30.3 | 30.3 | 63.9 | 34.8 | 30.2 |
| unkernel in Node.js, without its JIT | 157.3 | 164.6 | 167.1 | 190.4 | 163.9 | 163.9 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 5214.7 | 1938.6 | 233.9 | 1056.7 | 4272.1 | 1422.7 |
| unkernel in Node.js, with its JIT | 47165.8 | 16537.4 | 1538.7 | 3054.8 | 32755.9 | 5310.4 |
| go-linux, with its JIT for basic blocks | 8888.5 | 3254.7 | 509.0 | 2072.4 | 7344.8 | 2172.8 |
| blood-linux without translation | 72339.5 | 19461.4 | 745.4 | 10952.0 | 54367.7 | 30703.0 |
| unkernel in Node.js, without its JIT | 120165.3 | 32558.9 | 1639.2 | 17946.2 | 90278.0 | 48531.1 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.30 | 0.30 | — |
| A native process: BusyBox sh answers | 0.19 | 0.23 | — |
| blood-linux from a snapshot: its shell answers | 0.49 | 1.29 | 8.31 |
| blood-linux boots: its shell answers | 9.87 | 10.23 | 33.22 |
| blood-linux boots for the first time: its shell answers | 13.00 | 13.68 | 32.92 |
| unkernel boots: its shell answers | 204.88 | 258.47 | 202.31 |
| go-linux boots: its shell answers | 201.05 | 205.01 | 94.23 |

**Direct guest operations**. Both use the same Dockerfile builder with different guests for RUN. Imports start from an empty store. Build, start and exec use local images.

| Median time | blood-linux, ms | go-linux, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 53.98 | 463.46 | 0.116 |
| Alpine to first output | 19.67 | 355.18 | 0.055 |
| Alpine through exit | 20.61 | 363.34 | 0.057 |
| Live exec | 0.3391 | 3.9066 | 0.087 |
| OCI import | 24.81 | 48.98 | 0.507 |
| First start after import | 19.12 | 354.06 | 0.054 |
| Import plus first start | 44.10 | 402.92 | 0.109 |
| PostgreSQL TCP ready | 1749.71 | 4095.95 | 0.427 |
| First SQL from launch | 1768.62 | 4131.38 | 0.428 |
| First psql and SELECT | 19.01 | 35.90 | 0.530 |
| psql reconnect and SELECT | 10.73 | 17.14 | 0.626 |

| Million user instructions through exit | blood-linux | go-linux |
|---|---:|---:|
| Build | 311.0 | 3251.0 |
| Run | 124.0 | 2526.3 |
| OCI import | 122.1 | 479.5 |
| First start after import | 124.1 | 2521.5 |
| Import plus first start | 246.2 | 3000.9 |

**Native arm64 Docker comparison**. The same Docker CLI talks to both servers. Docker uses BuildKit. Both builds disable the layer cache.

| Median time | blood-linux, ms | Docker Engine, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 64.42 | 992.36 | 0.065 |
| Alpine to first output | 31.17 | 54.56 | 0.571 |
| Alpine through exit | 34.20 | 75.47 | 0.453 |
| Live exec | 11.8470 | 22.2726 | 0.532 |
| OCI import | 33.02 | 63.56 | 0.520 |
| First start after import | 32.18 | 73.47 | 0.438 |
| Import plus first start | 65.69 | 137.07 | 0.479 |
| PostgreSQL TCP ready | 1759.48 | 878.83 | 2.002 |
| First SQL from launch | 1778.41 | 893.39 | 1.991 |
| First psql and SELECT | 18.93 | 14.56 | 1.300 |
| psql reconnect and SELECT | 10.78 | 9.46 | 1.139 |

**PostgreSQL 16 Alpine**, medians of 5 fresh initializations from a local image using the blood-linux library

| Image to mount, ms | TCP ready, ms | First SQL from launch, ms | First psql and SELECT, ms | Reconnect and SELECT, ms |
|---:|---:|---:|---:|---:|
| 171.30 | 1749.71 | 1768.62 | 19.01 | 10.73 |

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
