# Developing blood-linux

[Quick start](README.md#quick-start) · [Machine guide](MACHINE.md) · [Containers](CONTAINERS.md) · [Performance experiments](CONTAINER-PERFORMANCE.md)

Follow the [quick start](README.md#quick-start) to put `blood-linux` on your `PATH` and download the pinned tools. Run `blood-linux help harness` to list the development commands.

The commands `blood-linux`, `./blood-linux` and the original `./harness.sh` use the same [launcher](harness.sh). It downloads the pinned Blood compiler, builds the [harness](harness/blood/) and runs it. CI and older scripts can keep using `./harness.sh`.

## Harness commands

For a quick local check, build the guest translator with `blood-linux translator` or run the [CPU tests](#cpu-tests). Use [GitHub Actions](.github/workflows/ci.yml) for kernel builds, repeated boots, integration tests and measurements. Keep generated kernels, BusyBox, initramfs files, snapshots and translated code out of commits, logs and CI artifacts. See [THIRD-PARTY.md](THIRD-PARTY.md).

### Correctness

| Command | What it checks |
|---|---|
| `blood-linux check --notes DIR` | Types, lint, harness tests, the network and the guest CPU. An arm64 host writes the reference results to `DIR`. An x86-64 host reads them. |
| `blood-linux network` | The network stack with a simulated guest, including packet loss, malformed frames and socket behavior. |
| `blood-linux shared [--sanitize]` | Shared WebAssembly memory and the host RAM adapter. Requires `wat2wasm` from WABT. |
| `blood-linux smp [--docker]` | [Multi-CPU tests](#multi-cpu-tests) for the console, processes, devices and containers. |
| `blood-linux boots` | Repeated boots, console input, disks, networking, snapshots, processes, images and Dockerfiles. |
| `blood-linux docker-tests` | [Ten upstream Docker CLI tests](CONTAINER-PERFORMANCE.md#inputs-and-correctness) on Linux, the example Dockerfile and a command in a running container. |
| `blood-linux postgres` | A [PostgreSQL 16 smoke test](CONTAINERS.md#postgresql-smoke-test) with the host's `psql` and `pg_isready`. |
| `blood-linux volume-tests` | Named volumes and independent clones without Docker. |
| `blood-linux volume-tests --postgres` | Persistence and parallel database clones through a private blood-linux socket. Requires the Docker CLI, PostgreSQL clients and `e2fsprogs`. |
| `blood-linux snapshot-tests` | Detached shell state, an open FIFO and ext4 writer, concurrent restores, busy clients, relay failure, cancellation and damaged files. Requires `e2fsprogs`. |
| `blood-linux snapshot-tests --postgres` | Resume a running PostgreSQL 16 server, verify its PID and start time, isolate commits, remove the source and restore a second generation. Requires `psql` and `pg_isready` as well. |

The [volume suite](.github/actions/volumes/action.yml) runs on all three hosts. It verifies that a committed row survives container removal and recreation, starts two clones concurrently, and checks that their writes stay independent. After shutdown, `e2fsck -fn` checks all three disks without changing them. The Linux jobs add `--repeat 5` to time [five paired starts](CONTAINER-PERFORMANCE.md#initialized-postgresql-volumes).

The same workflow runs [live snapshot tests](harness/blood/live_checks.blood) and the [PostgreSQL restore tests](harness/blood/live_postgres.blood). The [walkthrough check](https://github.com/kazhiramatsu/blood-linux/actions/runs/53097199826) also interrupted an active save by killing the CLI and verified a successful retry. To exercise a specific host filesystem in Actions, set `BLOOD_VOLUME_TEST_DIR` to a writable directory. Both storage suites create their own private subdirectories there.

### Measurements

| Command | Purpose |
|---|---|
| `blood-linux definitions` | Lists the performance indicators and how the harness calculates them. |
| `blood-linux measure --docker` | Full arm64 Linux suite, including native Docker. |
| `blood-linux measure --notes DIR` | Full x86-64 Linux suite with the arm64 reference results. |
| `blood-linux image-starts` | Alpine builds, startup, live exec and import against go-linux. |
| `blood-linux docker-times` | Both Engine sockets through the Docker CLI on arm64 Linux. |
| `blood-linux snapshot-tests --postgres --repeat 5` | Compare [live restore and restart](CONTAINER-PERFORMANCE.md#restoring-a-running-postgresql-server) from one initialized database through first SQL, a committed update and shutdown. |
| `blood-linux profile containers --baseline DIR --suite live-snapshots` | Compare two builds in the [Profile workflow](.github/workflows/profile.yml). Time saves, first restores and repeated restores separately. Each revision uses its own snapshots. |
| `blood-linux profile starts` | Where startup spends time, using Linux `perf`. |
| `blood-linux profile containers --baseline DIR --suite all` | Paired measurements of two prepared checkouts on one runner. |

To investigate a change, follow the [paired experiment guide](CONTAINER-PERFORMANCE.md#reproduce-a-change-on-github-actions). The [New Blood workflow](.github/workflows/blood.yml) checks daily for a newer compiler and tests and measures it when available. Run `blood-linux blood` to check the version or `blood-linux blood --update` to update the pin.

## CPU tests

An error in translated code can surface much later as a guest crash. The [CPU suite](cpu/test/) compares individual instructions, memory faults, branches, sequences, functions and complete programs with hardware results. Add a regression test that exposes the failure before fixing the translator.

On arm64, `blood-linux check` can compare directly with the host processor. For x86-64, [CI](.github/workflows/ci.yml) passes the Linux arm64 job's `--notes` directory to the x86-64 jobs. For programs that use BusyBox, the notes contain only output checksums.

## Shared memory

Processes can share memory through `/dev/shm` with any CPU count. Two other checks exercise the implementation at different levels.

The [WebAssembly test](cpu/shared/threadmem.wat) uses separate globals and one shared memory. It checks atomic updates, waiting, notification and a polling loop on two workers. On first use, `blood-linux shared` builds its own pinned wasm2blood. A [second probe](cpu/shared/ram.blood) runs the same module through the [machine's RAM adapter](machine/ram.c) on four workers. It covers overlapping copies, neighboring writes, accesses that span two words, atomic updates, wait and notify, and a deliberate out-of-bounds trap.

The Linux x86-64 test job adds `--sanitize`. It runs the [C stress test](cpu/shared/stress.c) with AddressSanitizer and UndefinedBehaviorSanitizer, then ThreadSanitizer. Eight threads in seven successive groups check for lost or torn values. Returning to the host must release a worker's access to RAM even if it reads another word before waiting. The test requires Clang's sanitizer runtimes and `timeout`. It exercises the adapter without a Linux guest.

<a id="two-cpu-console"></a>

### Multi-CPU tests

[CI](.github/workflows/ci.yml) runs `blood-linux smp --docker` on Linux arm64 and x86-64. To rerun just this check, select `smp` and the Linux host in the [Profile workflow](.github/workflows/profile.yml). The [harness](harness/blood/shared.blood) uses Node.js to load the shared module from the pinned SDK and builds a [separate machine](MACHINE.md#multiple-cpus) in `target/smp`. The job retains only the test results.

1. Boot a two-CPU console twice with the JIT and once with it disabled. Require positive native instruction and translation counts from both CPU workers in each JIT boot. Two shell processes pin themselves to different CPUs, wait for each other, compute a sum and verify their CPU in `/proc/self/stat`. Both must share their results through files and exit before shutdown. In a separate boot, pin a child to each of the 16 CPUs. Check the results and native instruction and translation counts on every CPU.
2. Pin four processes to four CPUs. Release them from a futex barrier and require exactly 4,096 atomic increments in one shared mapping. Move the parent across CPUs 16 times and check its CPU number and the shared value after each move. Exchange 4,096 messages per pair of CPUs through a single slot using release stores and acquire loads. Repeat with explicit data memory barriers. Check 4,096 LSE additions and 4,096 compare-and-swap increments across the same four CPUs. Verify the sum of the previous values returned by the additions. Verify pipe exchanges in one task, between tasks on one CPU and between CPUs. Run a generated loop on CPU 1, replace its branch on CPU 0, then verify the result after cache maintenance. Reuse a virtual address with changed permissions and instructions. Let the machine go idle, send 65,539 bytes over AF_VSOCK and check the echo and the IP gateway.
3. Exercise the maximum CPU count, then run images with two and three CPUs, including a Dockerfile RUN step. Check that each launch gets the requested CPUs, that command arguments survive parsing and that a nonzero exit code reaches the caller.
4. With `--docker`, start an image on two CPUs through a private Docker endpoint. Check inspect, live exec and shutdown, verify the ext4 disk and read its data on three CPUs. This part needs the Docker CLI and e2fsprogs.

The [processor tests](cpu/test/test.c) run two native loops that wait on each other. They interrupt a linked loop with each polling source, revoke permissions, change code through an alias and check the program counter and budget at each handoff. For forward branches, they check cold and linked destinations, the flags, the exact number of executed instructions and a faulting load on only one path. Short test-bit branches must still reach their destination across a long sequence of loads.

The tests also switch address spaces, retry contended exclusive stores and test every width of ordered access. They check the values returned on successful and failed atomic operations, preserved flags, adjacent bytes and barriers inside exclusive sequences. The shared dispatchers alternate when replaying the register, memory, sequence and flag cases against arm64 hardware results.

`blood-linux check` also lints the guest translator, adapter and CPU tests. The single-CPU and shared tests each compare 1,232 byte-vector cases with arm64 hardware. They cover all MOVI byte values, the boundaries of one to four tables for TBX and every immediate shift for six signed, unsigned and saturating operations in both vector widths.

Each multi-CPU Linux job runs `smp-jit` after the correctness checks. The [Actions summary](.github/actions/smp-jit/action.yml) compares the JIT and the interpreter in the same shared build and reports the worst time ratio. The tables show median time, the number of faster, tied and slower pairs, and millions of host instructions when counters cover every pair. These numbers stay separate from the published single-CPU series. Select `smp-jit` in [Profile](.github/workflows/profile.yml) to repeat both tables. Both modes run on the same runner, first with two CPUs and then four. Before measurement, the Linux harness matches the online CPU list from `lscpu` against the process affinity mask. The summary shows how many logical CPUs and distinct cores the host reports in that mask. These counts describe the available topology. CPU quotas and other processes can still limit throughput. After a warmup, the harness alternates the order of seven pairs. It times startup through a topology check, 262,144 checked load/add/store iterations per pinned child, contended atomics with task migration, message exchange with release and acquire, LSE operations on shared counters, a second message exchange with explicit barriers and a private 24 MiB page sweep per child. The sweep faults in 6,144 pages, updates one word per page on 64 passes and verifies every result.

The eighth probe, `fixed work`, gives four children 16 passes of the arithmetic loop each. The interpreter and JIT both perform 16,777,216 updates on either two or four CPUs. This lets the computation run longer than the short per-CPU probe and keeps total work constant. Each child checks its CPU assignment and verifies the array after every pass.

A profile that names the JIT fails if the host cannot provide it. Each work interval includes guest process creation and exit. Read host instruction counts separately from the native guest instruction counts in the boot test.

The last part of `smp-jit` measures [the same work on more CPUs](CONTAINER-PERFORMANCE.md#fixed-work-on-one-two-and-four-cpus). A single warm JIT guest has four CPUs throughout. Four children start behind one futex barrier and each checks 16 passes of the arithmetic loop. The harness places them all on CPU 0, two each on CPUs 0 and 1, or one per CPU. It checks each child's CPU and exit status. After a warmup it runs every ordering twice and reports all three paired comparisons. This measures the benefit of changing task placement inside one guest. The separate `--cpus 1` build has a different kernel.

Select `smp-layout` to [compare one guest and two independent guests](CONTAINER-PERFORMANCE.md#one-guest-or-two). The two-CPU cases cover both execution modes with concurrent and sequential clients. A second experiment measures [512 pipe round trips](harness/programs/enter.c) in one task, between two tasks on CPU 0 and between two processors. The last case needs a two-CPU guest. Each message has a sequence number and the sender checks each response.

Select `smp-initdb` to compare [one and two CPUs](harness/blood/smp_postgres.blood) with the JIT on and off. Each configuration starts eight fresh databases and occupies each launch position twice on the same host. The harness reports the mount, bootstrap, post-bootstrap, TCP, login, first SQL, reconnect and cleanup intervals. The PostgreSQL setting `jit=off` stays fixed. Only the guest execution mode and CPU configuration change.

Select `smp-postgres` for a [PostgreSQL check](harness/blood/smp_postgres.blood) with TCP and Unix socket clients. This starts an empty database on two CPUs, commits two concurrent updates and reopens the same volume first on two CPUs, then on three. It checks the filesystem after all three shutdowns. The default single-CPU database benchmark keeps its usual timeouts.

Use `smp-databases` to compare fresh PostgreSQL containers on two CPUs with go-linux and, on arm64, native Docker. It uses the single-CPU probes and timeouts. Each engine initializes five empty directories. The harness times TCP readiness, launch to first SQL, the first login and 25 reconnects. The Docker comparison uses the same CLI on both sockets.

For [multi-CPU containers](CONTAINER-PERFORMANCE.md#multi-cpu-container-comparisons), select `smp-containers`. It compares Alpine on two and four CPUs with go-linux and, on Linux arm64, native Docker. Check both time to output and time through exit. Both count toward the worst ratio. The published performance history uses one CPU.

For multi-CPU changes, select `smp-pairs` in Profile and choose a baseline revision that supports `--cpus`. Both builds and all timings stay on one runner. The harness checks the guest CPU count and both workers' sums before reporting results. The same pair of revisions also runs all eight `smp-jit` probes with each build's default engine. A separate step collects [CPU samples](CONTAINER-PERFORMANCE.md#shared-memory-cpu-samples) for each build after timing.

Use `smp-db-pairs` to compare seven pairs of fresh PostgreSQL launches with two CPUs and 1 GiB. Use `smp-db-samples` on one revision to sample bootstrap, post-bootstrap, the first authenticated login on each of three servers and 303 separate psql reconnects. The `first-login` window starts after `pg_isready` succeeds and ends after a fresh `psql` has checked the database identity and exited. It includes client startup, SCRAM and the first SELECT. The five verification reconnects and wrong-password check fall outside both client windows. The `database` profile uses the same windows with one CPU. For each sampled server the harness records the VM process ID and the address range of its private JIT mapping in a temporary file. Samples inside that range count as translated guest code only when the command and process ID also match. Unknown symbols elsewhere remain unresolved. The sampler removes the files on exit. Only fixed categories and aggregate counts leave the runner.

## Reading the results

See the latest [arm64 report](https://github.com/kazhiramatsu/blood-linux/blob/kpi/KPI.md) and [x86-64 report](https://github.com/kazhiramatsu/blood-linux/blob/kpi/x86-64/KPI.md). [kpi.blood](harness/blood/kpi.blood) defines the limits. The reports distinguish required checks, goals and measurements recorded for reference. CI can pass while a goal remains open.

Judge speed by ratios within a single job. A ratio below 1 means blood-linux was faster. For regression checks the harness compares ratios on the same processor model. Elapsed times from different runners are unsuitable for comparison.

### Workloads

All six workloads must give matching outputs. With translation enabled, blood-linux must beat go-linux and unkernel in Node.js on time and use less peak memory than unkernel. With translation disabled, blood-linux must also beat unkernel on time.

For peak memory, the harness runs nine fresh processes per engine for blood-linux and unkernel with translation. Each process runs the same three rounds. The ratio uses the median peak resident set size of each engine. The first process supplies time and instruction counts. The remaining pairs alternate engine order and verify every checksum. See `run.ENGINE.WORKLOAD.peak_mb.sample.0` through `.8` in [results.tsv](https://github.com/kazhiramatsu/blood-linux/blob/kpi/results.tsv). Earlier history used one process per workload.

### Startup

The goal is a first shell response from a [snapshot](MACHINE.md#starting-from-a-snapshot) within 2.5 times the native BusyBox `sh` time. The small [launcher](harness/programs/start.c) alternates the restored machine and the native shell 200 times each and compares the medians. It polls for output to minimize wake-up delays and stops timing when the answer arrives.

### Containers

The goal is to win every one of the eleven operations, including the first PostgreSQL login and fresh connections to a running server. A tie misses the goal. The worst ratio summarizes the full set. Missing required pairs fail CI.

The built-in commands compete with go-linux on both Linux hosts. The separate native Docker comparison includes the Docker CLI on both sides and runs on arm64 Linux. The [container performance guide](CONTAINER-PERFORMANCE.md) tracks individual results, open targets and the next experiments.
