# KPIs (9981065)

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
| **must** | Run time vs unkernel (worst) | below 1 | 0.33 | 0.34 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.17 | 0.17 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.58 | 0.58 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.47 | 0.46 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.67 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.63 | 0.64 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.20 | 0.20 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.17 | 0.17 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.58 | 2.48 | ✅ |
| goal | Start from a snapshot (ms) | at most 2 | 1.02 | 0.79 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.38 | 8.52 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 18.92 | 16.85 | ✅ |
| record | First boot (ms) | at most 20 | 24.20 | 21.46 | — |
| record | Size of a snapshot (MB) | at most 16 | 24.77 | 25.05 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 14.95 | 15.03 | — |
| **must** | Missing container timing pairs | at most 0 | 0 | 0 | ✅ |
| goal | All container operations vs both engines (worst) | below 1 | 2.52 | 2.54 | ⚠️ not reached yet |
| goal | All container operations vs go-linux (worst) | below 1 | 0.55 | 0.55 | ✅ |
| goal | Dockerfile build vs go-linux | below 1 | 0.10 | 0.10 | ✅ |
| goal | Alpine to first output vs go-linux | below 1 | 0.05 | 0.05 | ✅ |
| goal | Alpine through exit vs go-linux | below 1 | 0.05 | 0.05 | ✅ |
| goal | Live exec vs go-linux | below 1 | 0.11 | 0.12 | ✅ |
| goal | OCI import vs go-linux | below 1 | 0.55 | 0.53 | ✅ |
| goal | First start after import vs go-linux | below 1 | 0.05 | 0.05 | ✅ |
| goal | Import plus first start vs go-linux | below 1 | 0.10 | 0.10 | ✅ |
| goal | PostgreSQL TCP ready vs go-linux | below 1 | 0.35 | 0.38 | ✅ |
| goal | First SQL from launch vs go-linux | below 1 | 0.35 | 0.38 | ✅ |
| goal | First psql and SELECT vs go-linux | below 1 | 0.41 | 0.42 | ✅ |
| goal | psql reconnect and SELECT vs go-linux | below 1 | 0.54 | 0.55 | ✅ |
| goal | All container operations vs native Docker (worst) | below 1 | 2.52 | 2.54 | ⚠️ not reached yet |
| goal | Dockerfile build vs native Docker | below 1 | 0.09 | 0.09 | ✅ |
| goal | Alpine to first output vs native Docker | below 1 | 0.62 | 0.64 | ✅ |
| goal | Alpine through exit vs native Docker | below 1 | 0.48 | 0.49 | ✅ |
| goal | Live exec vs native Docker | below 1 | 0.55 | 0.54 | ✅ |
| goal | OCI import vs native Docker | below 1 | 0.44 | 0.47 | ✅ |
| goal | First start after import vs native Docker | below 1 | 0.48 | 0.50 | ✅ |
| goal | Import plus first start vs native Docker | below 1 | 0.46 | 0.49 | ✅ |
| goal | PostgreSQL TCP ready vs native Docker | below 1 | 2.52 | 2.54 | ⚠️ not reached yet |
| goal | First SQL from launch vs native Docker | below 1 | 2.51 | 2.52 | ⚠️ not reached yet |
| goal | First psql and SELECT vs native Docker | below 1 | 1.59 | 1.54 | ⚠️ not reached yet |
| goal | psql reconnect and SELECT vs native Docker | below 1 | 1.23 | 1.19 | ⚠️ not reached yet |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.10 | 0.11 | 0.21 | 0.34 | 0.13 | 0.24 |
| go-linux | 0.55 | 0.54 | 0.23 | 0.45 | 0.55 | 0.58 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 451.2 | 189.7 | 33.9 | 112.8 | 317.2 | 87.9 |
| unkernel in Node.js, with its JIT | 4418.2 | 1658.5 | 164.3 | 334.0 | 2467.0 | 364.7 |
| go-linux, with its JIT for basic blocks | 816.6 | 353.0 | 146.9 | 252.1 | 577.8 | 152.4 |
| blood-linux without translation | 6088.0 | 1655.7 | 91.9 | 818.0 | 4039.2 | 2093.4 |
| unkernel in Node.js, without its JIT | 9024.1 | 2582.7 | 174.9 | 1236.7 | 6206.3 | 3117.6 |

For blood-linux and unkernel with translation, peak memory is the median of 9 fresh processes per workload. Each runs three rounds. The first supplies time and instruction counts. See `results.tsv` for all peaks. Other engines use one process per workload.

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 37.0 | 34.6 | 34.5 | 70.2 | 37.0 | 34.6 |
| unkernel in Node.js, with its JIT | 197.5 | 199.5 | 199.1 | 227.3 | 201.0 | 197.2 |
| go-linux, with its JIT for basic blocks | 94.9 | 94.8 | 95.0 | 128.3 | 96.8 | 94.1 |
| blood-linux without translation | 34.6 | 30.2 | 30.2 | 63.8 | 34.7 | 30.2 |
| unkernel in Node.js, without its JIT | 158.5 | 158.4 | 158.6 | 187.6 | 170.1 | 159.4 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 5213.0 | 1966.1 | 236.4 | 1057.9 | 4271.7 | 1422.9 |
| unkernel in Node.js, with its JIT | 47117.3 | 16486.7 | 1550.1 | 3067.0 | 32714.4 | 5324.9 |
| go-linux, with its JIT for basic blocks | 8874.1 | 3268.2 | 506.4 | 2043.4 | 7348.3 | 2178.6 |
| blood-linux without translation | 72338.6 | 19460.1 | 746.0 | 10953.7 | 54349.3 | 30704.2 |
| unkernel in Node.js, without its JIT | 120231.6 | 32623.7 | 1677.0 | 18028.8 | 90256.3 | 48554.1 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.47 | 0.47 | — |
| A native process: BusyBox sh answers | 0.32 | 0.39 | — |
| blood-linux from a snapshot: its shell answers | 0.79 | 1.98 | 8.52 |
| blood-linux boots: its shell answers | 16.85 | 17.63 | 33.16 |
| blood-linux boots for the first time: its shell answers | 21.46 | 22.34 | 32.83 |
| unkernel boots: its shell answers | 290.41 | 356.14 | 196.62 |
| go-linux boots: its shell answers | 290.29 | 294.99 | 93.65 |

**Direct guest operations**. Both use the same Dockerfile builder with different guests for RUN. Imports start from an empty store. Build, start and exec use local images.

| Median time | blood-linux, ms | go-linux, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 72.73 | 707.10 | 0.103 |
| Alpine to first output | 27.87 | 518.72 | 0.054 |
| Alpine through exit | 29.13 | 529.78 | 0.055 |
| Live exec | 0.7630 | 6.6324 | 0.115 |
| OCI import | 28.52 | 54.00 | 0.528 |
| First start after import | 27.69 | 519.06 | 0.053 |
| Import plus first start | 56.57 | 572.82 | 0.099 |
| PostgreSQL TCP ready | 2780.68 | 7330.08 | 0.379 |
| First SQL from launch | 2809.99 | 7403.87 | 0.380 |
| First psql and SELECT | 29.26 | 69.19 | 0.423 |
| psql reconnect and SELECT | 14.66 | 26.90 | 0.545 |

| Million user instructions through exit | blood-linux | go-linux |
|---|---:|---:|
| Build | 311.8 | 3206.8 |
| Run | 124.5 | 2513.0 |
| OCI import | 122.1 | 479.5 |
| First start after import | 124.5 | 2518.1 |
| Import plus first start | 246.6 | 2997.6 |

**Native arm64 Docker comparison**. The same Docker CLI talks to both servers. Docker uses BuildKit. Both builds disable the layer cache.

| Median time | blood-linux, ms | Docker Engine, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 85.73 | 997.38 | 0.086 |
| Alpine to first output | 44.71 | 69.38 | 0.644 |
| Alpine through exit | 48.89 | 98.78 | 0.495 |
| Live exec | 16.3032 | 29.9339 | 0.545 |
| OCI import | 38.73 | 82.97 | 0.467 |
| First start after import | 45.83 | 91.11 | 0.503 |
| Import plus first start | 84.89 | 174.69 | 0.486 |
| PostgreSQL TCP ready | 2805.52 | 1106.15 | 2.536 |
| First SQL from launch | 2835.13 | 1125.62 | 2.519 |
| First psql and SELECT | 28.75 | 18.70 | 1.538 |
| psql reconnect and SELECT | 14.57 | 12.20 | 1.194 |

**PostgreSQL 16 Alpine**, medians of 5 fresh initializations from a local image using the blood-linux library

| Image to mount, ms | TCP ready, ms | First SQL from launch, ms | First psql and SELECT, ms | Reconnect and SELECT, ms |
|---:|---:|---:|---:|---:|
| 196.65 | 2780.68 | 2809.99 | 29.26 | 14.66 |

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
