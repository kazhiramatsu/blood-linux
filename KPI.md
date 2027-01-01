# KPIs (2d787ea)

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
| **must** | Run time vs unkernel (worst) | below 1 | 0.34 | 0.33 | ✅ |
| goal | Run time vs unkernel (mean) | at most 0.25 | 0.17 | 0.16 | ✅ |
| **must** | Run time vs go-linux (worst) | below 1 | 0.59 | 0.57 | ✅ |
| goal | Run time vs go-linux (mean) | at most 0.70 | 0.46 | 0.46 | ✅ |
| **must** | Run time vs unkernel, both interpreting (worst) | below 1 | 0.68 | 0.67 | ✅ |
| goal | Run time vs unkernel, both interpreting (mean) | at most 0.60 | 0.64 | 0.64 | ⚠️ not reached yet |
| **must** | Peak memory vs unkernel (worst) | below 1 | 0.31 | 0.31 | ✅ |
| goal | Peak memory vs unkernel (mean) | at most 0.50 | 0.19 | 0.19 | ✅ |
| goal | Instructions vs unkernel (mean) | at most 0.40 | 0.17 | 0.17 | ✅ |
| goal | Start from a snapshot vs a native process | at most 2.50 | 2.61 | 2.53 | ⚠️ not reached yet |
| goal | Start from a snapshot (ms) | at most 2 | 0.97 | 0.91 | ✅ |
| goal | Peak memory of a machine from a snapshot (MB) | at most 16 | 8.44 | 8.28 | ✅ |
| **must** | Boot vs unkernel | below 1 | 0.06 | 0.06 | ✅ |
| goal | Boot (ms) | at most 20 | 17.81 | 18.07 | ✅ |
| record | First boot (ms) | at most 20 | 22.61 | 22.69 | — |
| record | Size of a snapshot (MB) | at most 16 | 25.05 | 24.79 | — |
| record | Room for a snapshot on the disk (MB) | at most 16 | 15.03 | 14.98 | — |
| **must** | Missing container timing pairs | at most 0 | 0 | 0 | ✅ |
| goal | All container operations vs both engines (worst) | below 1 | 2.51 | 2.41 | ⚠️ not reached yet |
| goal | All container operations vs go-linux (worst) | below 1 | 0.54 | 0.54 | ✅ |
| goal | Dockerfile build vs go-linux | below 1 | 0.10 | 0.10 | ✅ |
| goal | Alpine to first output vs go-linux | below 1 | 0.05 | 0.05 | ✅ |
| goal | Alpine through exit vs go-linux | below 1 | 0.06 | 0.05 | ✅ |
| goal | Live exec vs go-linux | below 1 | 0.11 | 0.10 | ✅ |
| goal | OCI import vs go-linux | below 1 | 0.53 | 0.54 | ✅ |
| goal | First start after import vs go-linux | below 1 | 0.06 | 0.05 | ✅ |
| goal | Import plus first start vs go-linux | below 1 | 0.10 | 0.10 | ✅ |
| goal | PostgreSQL TCP ready vs go-linux | below 1 | 0.37 | 0.36 | ✅ |
| goal | First SQL from launch vs go-linux | below 1 | 0.37 | 0.36 | ✅ |
| goal | First psql and SELECT vs go-linux | below 1 | 0.43 | 0.41 | ✅ |
| goal | psql reconnect and SELECT vs go-linux | below 1 | 0.54 | 0.54 | ✅ |
| goal | All container operations vs native Docker (worst) | below 1 | 2.51 | 2.41 | ⚠️ not reached yet |
| goal | Dockerfile build vs native Docker | below 1 | 0.09 | 0.09 | ✅ |
| goal | Alpine to first output vs native Docker | below 1 | 0.62 | 0.60 | ✅ |
| goal | Alpine through exit vs native Docker | below 1 | 0.47 | 0.45 | ✅ |
| goal | Live exec vs native Docker | below 1 | 0.53 | 0.55 | ✅ |
| goal | OCI import vs native Docker | below 1 | 0.48 | 0.46 | ✅ |
| goal | First start after import vs native Docker | below 1 | 0.46 | 0.45 | ✅ |
| goal | Import plus first start vs native Docker | below 1 | 0.47 | 0.46 | ✅ |
| goal | PostgreSQL TCP ready vs native Docker | below 1 | 2.51 | 2.41 | ⚠️ not reached yet |
| goal | First SQL from launch vs native Docker | below 1 | 2.49 | 2.39 | ⚠️ not reached yet |
| goal | First psql and SELECT vs native Docker | below 1 | 1.56 | 1.51 | ⚠️ not reached yet |
| goal | psql reconnect and SELECT vs native Docker | below 1 | 1.20 | 1.20 | ⚠️ not reached yet |

## Details

**Run time compared with others**, below 1 is faster

| Compared with | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| unkernel | 0.09 | 0.11 | 0.20 | 0.33 | 0.13 | 0.24 |
| go-linux | 0.56 | 0.52 | 0.22 | 0.45 | 0.55 | 0.57 |

**Run time, ms**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 453.9 | 187.3 | 33.9 | 111.2 | 321.1 | 88.4 |
| unkernel in Node.js, with its JIT | 4893.2 | 1756.3 | 172.2 | 337.2 | 2529.6 | 366.3 |
| go-linux, with its JIT for basic blocks | 817.2 | 360.9 | 155.2 | 248.5 | 581.4 | 154.8 |
| blood-linux without translation | 6108.6 | 1681.8 | 94.4 | 816.0 | 4040.8 | 2090.6 |
| unkernel in Node.js, without its JIT | 9130.2 | 2670.1 | 172.7 | 1237.7 | 6227.6 | 3130.3 |

For blood-linux and unkernel with translation, peak memory is the median of 9 fresh processes per workload. Each runs three rounds. The first supplies time and instruction counts. See `results.tsv` for all peaks. Other engines use one process per workload.

**Peak memory of the process, MB**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 36.9 | 34.6 | 34.5 | 70.3 | 37.1 | 34.6 |
| unkernel in Node.js, with its JIT | 202.1 | 202.2 | 201.5 | 227.8 | 198.7 | 197.6 |
| go-linux, with its JIT for basic blocks | 94.9 | 95.2 | 95.3 | 129.0 | 97.2 | 94.6 |
| blood-linux without translation | 34.6 | 30.2 | 30.3 | 63.8 | 34.6 | 30.5 |
| unkernel in Node.js, without its JIT | 161.2 | 165.0 | 163.5 | 186.7 | 158.0 | 158.6 |

**Million instructions, boot not included**

| Engine | loop | clock | spawn | file | sort | sha256 |
|---|---:|---:|---:|---:|---:|---:|
| blood-linux | 5219.9 | 1934.3 | 231.7 | 1048.8 | 4269.0 | 1421.7 |
| unkernel in Node.js, with its JIT | 49151.7 | 16769.4 | 1563.7 | 3077.1 | 33500.3 | 5339.5 |
| go-linux, with its JIT for basic blocks | 8897.8 | 3295.5 | 520.4 | 2057.7 | 7351.2 | 2180.4 |
| blood-linux without translation | 72337.9 | 19460.1 | 744.1 | 10953.4 | 54364.7 | 30703.9 |
| unkernel in Node.js, without its JIT | 120119.6 | 32457.9 | 1566.7 | 17897.8 | 90231.5 | 48443.4 |

**Starting**, medians

| What | Answer, ms | End, ms | Peak, MB |
|---|---:|---:|---:|
| A native process: /bin/true, start to end | 0.55 | 0.55 | — |
| A native process: BusyBox sh answers | 0.36 | 0.44 | — |
| blood-linux from a snapshot: its shell answers | 0.91 | 2.27 | 8.28 |
| blood-linux boots: its shell answers | 18.07 | 18.94 | 33.23 |
| blood-linux boots for the first time: its shell answers | 22.69 | 23.83 | 32.84 |
| unkernel boots: its shell answers | 309.74 | 373.67 | 200.38 |
| go-linux boots: its shell answers | 319.49 | 325.54 | 93.90 |

**Direct guest operations**. Both use the same Dockerfile builder with different guests for RUN. Imports start from an empty store. Build, start and exec use local images.

| Median time | blood-linux, ms | go-linux, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 75.24 | 767.78 | 0.098 |
| Alpine to first output | 29.45 | 566.92 | 0.052 |
| Alpine through exit | 30.78 | 578.50 | 0.053 |
| Live exec | 0.7790 | 7.6666 | 0.102 |
| OCI import | 29.62 | 55.23 | 0.536 |
| First start after import | 29.59 | 564.04 | 0.052 |
| Import plus first start | 58.92 | 619.38 | 0.095 |
| PostgreSQL TCP ready | 2893.97 | 8110.95 | 0.357 |
| First SQL from launch | 2925.72 | 8188.67 | 0.357 |
| First psql and SELECT | 31.49 | 76.37 | 0.412 |
| psql reconnect and SELECT | 16.83 | 31.00 | 0.543 |

| Million user instructions through exit | blood-linux | go-linux |
|---|---:|---:|
| Build | 309.1 | 3198.8 |
| Run | 123.6 | 2510.9 |
| OCI import | 122.1 | 479.6 |
| First start after import | 123.7 | 2513.6 |
| Import plus first start | 245.8 | 2993.0 |

**Native arm64 Docker comparison**. The same Docker CLI talks to both servers. Docker uses BuildKit. Both builds disable the layer cache.

| Median time | blood-linux, ms | Docker Engine, ms | Ratio |
|---|---:|---:|---:|
| Dockerfile build | 90.48 | 995.66 | 0.091 |
| Alpine to first output | 48.41 | 80.70 | 0.600 |
| Alpine through exit | 52.99 | 116.69 | 0.454 |
| Live exec | 18.9262 | 34.3522 | 0.551 |
| OCI import | 42.39 | 91.63 | 0.463 |
| First start after import | 48.27 | 106.73 | 0.452 |
| Import plus first start | 90.80 | 197.77 | 0.459 |
| PostgreSQL TCP ready | 2846.55 | 1182.72 | 2.407 |
| First SQL from launch | 2877.70 | 1203.94 | 2.390 |
| First psql and SELECT | 30.76 | 20.41 | 1.507 |
| psql reconnect and SELECT | 16.85 | 13.99 | 1.205 |

**PostgreSQL 16 Alpine**, medians of 5 fresh initializations from a local image using the blood-linux library

| Image to mount, ms | TCP ready, ms | First SQL from launch, ms | First psql and SELECT, ms | Reconnect and SELECT, ms |
|---:|---:|---:|---:|---:|
| 202.70 | 2893.97 | 2925.72 | 31.49 | 16.83 |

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
