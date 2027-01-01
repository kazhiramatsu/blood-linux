# Container performance

The goal is to beat both comparison engines on every measured operation. Start with the latest [arm64 report](https://github.com/kazhiramatsu/blood-linux/blob/kpi/KPI.md) and [x86-64 report](https://github.com/kazhiramatsu/blood-linux/blob/kpi/x86-64/KPI.md). The [container guide](CONTAINERS.md) describes the supported runtime and Dockerfile features.

The published KPI history measures the default single-CPU machine. [Multi-CPU tests](DEVELOPMENT.md#multi-cpu-tests) check concurrency and devices. For several processes, start with [one guest or two](#one-guest-or-two). See the separate results for [Alpine](#multi-cpu-container-comparisons), [PostgreSQL](#postgresql-with-two-cpus), [JIT and interpreter costs](#how-cpu-configuration-affects-initialization) and [shared RAM](#effect-of-the-shared-ram-changes).

For test databases, see [restarting a cloned volume](#initialized-postgresql-volumes) and [restoring a running server](#restoring-a-running-postgresql-server). The latter includes [pause time](#how-long-the-source-pauses) and [the first committed write](#private-disks-on-restore).

## Open goals and next experiments

The following single-CPU measurements are from the [eight-job check](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096350955) of [`46dc98f`](https://github.com/kazhiramatsu/blood-linux/commit/46dc98f). The two Linux jobs passed the ten upstream Docker CLI cases, the sample build, nine volume checks and ten live snapshot checks. The x86-64 job below lacked instruction counters. Both [paired live profiles](#combined-result-for-live-snapshots) had them. See the reports above for the latest published revision.

| Host and comparison | Result in that job | Follow-up |
|---|---|---|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096350955/job/164419102511) vs go-linux | All 11 operations won. Reconnect and SELECT was closest at 0.651. | Use `connections` for the cost of new clients. |
| arm64 vs Docker | Seven wins. The four losses below give both `native.worst` and `container.worst` a ratio of 2.011. | Start with `initdb`, then verify both sockets with the normal KPI job. |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096350955/job/164419668206) vs go-linux | All 11 operations won. OCI import was closest at 0.549. Native Docker was unavailable. | Use `imports` for load and first use with `ubuntu-24.04`. |
| Both hosts vs unkernel and go-linux | All six machine workloads won against both on each host. The mean time ratios against unkernel with the JIT were 0.20 on arm64 and 0.249 on x86-64. The interpreter means missed the 0.60 target at 0.68 and 0.82. | Use `interpreter` for the translated kernel and `workloads` for the guest JIT. |
| Startup | Boot with saved code took 10.14 ms on arm64 and 17.67 ms on x86-64. Shell snapshot startup on arm64 was 2.74 times the native process time against a goal of 2.50. The x86-64 ratio was 2.47. | Use `snapshots` for the restored shell and `boots` for the first and repeated boot. |

| arm64 operation | blood-linux ms | Native Docker ms | Ratio | Reduction to tie |
|---|---:|---:|---:|---:|
| PostgreSQL TCP ready | 1814.38 | 902.29 | 2.011 | 50.3% |
| First SQL from launch | 1834.85 | 917.49 | 2.000 | 50.0% |
| First psql and SELECT | 19.95 | 15.43 | 1.293 | 22.7% |
| psql reconnect and SELECT | 12.19 | 10.36 | 1.177 | 15.0% |

The last column is the fraction of the measured blood-linux time needed to match Docker on the same runner. Winning requires a further reduction. These intervals overlap. Do not add the gaps.

1. For startup, use the [phase breakdown](#where-the-database-spends-time) to isolate post-bootstrap from archive loading. Measure one change to the translated memory checks or the jump path. Keep the single-page checks, guest faults and instruction budget exact. Exercise the CPU tests before merging. A faster mount can still lose at readiness.
2. For connections, use `connections` on an already running server to separate the cost of a new backend from startup. Examine user-mode translation and process creation before changing the socket implementation. Keep fresh psql processes, SCRAM, the wrong-password check and the same SQL.
3. For a small or inconsistent gain, repeat the interleaved pair. Record the losing cases and discarded change here. A green goal still leaves room to improve. Keep measuring through cleanup and retain the first cold trial.

## One guest or two

For independent work, try running two single-CPU guests in parallel. They each get a JIT, a private kernel and their own RAM. Keep work that uses one shared mapping, process tree or writable volume in the same guest. A single CPU can switch between those tasks. Two virtual CPUs also let Linux schedule them at the same time.

The [layout profile](harness/blood/layout.blood) starts two clients together. An extra control on two CPUs starts the second client only after the first exits. This keeps the kernel, CPU count and workload fixed while varying the overlap. Each asks an already running guest to add the integers from 0 through 199 in a shell. Both must return 19,900. Startup ends after reading the online CPU list of every guest. The time for both jobs includes the two clients, the session transport, the shell processes and both exits. It cannot isolate the time for one context switch. The profile also times each trial from the first launch through both results so the total has its own median.

Run `smp-layout` in [Profile](.github/workflows/profile.yml). The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53030713732/job/164206164963) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53030717125/job/164206206968) jobs used [`f47d4d1`](https://github.com/kazhiramatsu/blood-linux/commit/f47d4d1). Times are in milliseconds. Each row gives medians of five trials in alternating order after a warmup. Read each host separately. The first four rows use one CPU per guest. The last two use one two-CPU guest.

| Guest layout | arm64 startup | Both jobs | Total | x86-64 startup | Both jobs | Total |
|---|---:|---:|---:|---:|---:|---:|
| One guest, JIT | 24.89 | 6.25 | 31.45 | 31.54 | 6.73 | 39.10 |
| Two guests, JIT | 27.12 | 4.87 | 32.50 | 41.88 | 6.55 | 48.84 |
| One guest, JIT off | 38.02 | 35.47 | 73.83 | 39.21 | 53.61 | 93.17 |
| Two guests, JIT off | 40.66 | 20.13 | 61.16 | 55.70 | 41.41 | 92.67 |
| Two CPUs, concurrent | 346.69 | 156.55 | 503.50 | 275.22 | 140.62 | 416.59 |
| Two CPUs, sequential | 346.47 | 269.64 | 615.84 | 275.19 | 226.34 | 502.13 |

The lowest launch-to-results median in each job came from one JIT guest. Two JIT guests finished the work phase sooner on each host, but starting a second kernel cost more than that saved. In the same two-CPU guest, submitting both jobs together sped up the work phase by 1.72× on arm64 and 1.61× on x86-64. See the linked job summaries for instructions, startup and full timings.

### When the tasks wait for each other

The [pipe test](harness/programs/enter.c) sends 512 requests, one at a time. Each answer must match its sequence number. The one-task control issues the same four pipe operations per round. The other cases fork a second process and set its CPU affinity. The timer includes the client request, process setup, system calls, waiting and exit. Dividing by the number of messages would give time per exchange, including those overheads.

| Guest | One task | Two on CPU 0 | One on each CPU |
|---|---:|---:|---:|
| arm64, JIT | 0.92 ms | 1.86 ms | — |
| arm64, JIT off | 1.12 ms | 2.44 ms | — |
| arm64, two CPUs | 6.98 ms | 18.76 ms | 45.52 ms |
| x86-64, JIT | 0.80 ms | 1.48 ms | — |
| x86-64, JIT off | 0.94 ms | 1.91 ms | — |
| x86-64, two CPUs | 5.17 ms | 16.40 ms | 46.52 ms |

With two CPUs in the guest, placing the two ends on different CPUs took 2.43× on arm64 and 2.84× on x86-64 as long as keeping them on CPU 0. The same-CPU case executed more instructions on each host (176 M vs 143 M on arm64, 160 M vs 130 M on x86-64). The next request depends on the previous reply. Try batching small requests first. Use the two independent computations above to check parallel throughput separately.

### Minimum guest memory

An image also needs enough working memory to start its first process. The [initial check](https://github.com/kazhiramatsu/blood-linux/actions/runs/52994706279/job/164085802055) and [boundary cases](https://github.com/kazhiramatsu/blood-linux/actions/runs/52998243084/job/164097641723) ran Alpine 3.22 with explicit RAM sizes. Ten CPUs answered at 128 MiB. Twelve timed out at 140 MiB and answered at 148 MiB. Sixteen timed out at 180 MiB and answered at 184 MiB with about 7 MiB available. The [launcher](harness/blood/runtime.blood) rejects undersized configurations before loading the image. The [Alpine check](https://github.com/kazhiramatsu/blood-linux/actions/runs/53003732173/job/164116092399) started a fresh guest at every documented minimum from 10 to 16 CPUs. Recheck those cases when changing the pinned kernel.

### Multi-CPU container comparisons

Run `smp-containers` in [Profile](.github/workflows/profile.yml). The [driver](harness/blood/smp_containers.blood) uses the same local arm64 Alpine image and 256 MiB for each engine. With both 2 and 4 CPUs it checks an echo and two simultaneous shell sums. Both sums must equal 79,800. Each measurement starts a fresh container. The harness times both the checked reply and successful exit from the same start. After one discarded warmup it alternates the launch order seven times. It reports ratios of medians and counts faster, tied and slower trials for both intervals. The highest of the eight ratios in each complete series is the one to beat.

- **Direct commands** compare `blood-linux run` with the [go-linux driver](harness/programs/golinux/image/main.go) using [`CPU.Count`](https://github.com/goccy/go-linux/blob/v0.4.1/README.md) and its basic block JIT. Each engine must expose the requested online CPU list. Counters include the process tree through exit when available.
- **Docker CLI** runs on Linux arm64. The same installed Docker client targets the private blood-linux socket and the native daemon. The harness checks the quota recorded by each endpoint and the online CPUs in the blood-linux guest. Docker's [`--cpus`](https://docs.docker.com/engine/containers/resource_constraints/#cpu) limits CPU time on the host. It can leave other CPUs visible inside a container. The profile skips counts above the daemon's capacity. Client counters alone would omit the servers, so this series reports time only.

The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53030707505/job/164206148590) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53030710618/job/164206154496) measurements at `f47d4d1` give **time to reply / time through exit** as ratios to the other engine. A number below one means blood-linux finished sooner. Each worker case includes both computations. The native series needs an arm64 Docker host.

| Host and comparison | 2 CPUs, echo | 2 CPUs, sums | 4 CPUs, echo | 4 CPUs, sums | Worst |
|---|---:|---:|---:|---:|---:|
| arm64 vs go-linux | 0.436 / 0.439 | 0.832 / 0.828 | 0.423 / 0.424 | 0.755 / 0.751 | 0.832 |
| arm64 vs Docker | 4.551 / 3.213 | 8.738 / 6.167 | 4.945 / 3.611 | 9.342 / 6.416 | 9.342 |
| x86-64 vs go-linux | 0.419 / 0.419 | 0.792 / 0.790 | 0.395 / 0.397 | 0.734 / 0.732 | 0.792 |

Both hosts won all eight intervals against go-linux. On arm64 all eight missed against Docker. The largest gap was the time to both answers on four CPUs, 784.90 ms against 84.02 ms. All seven pairs agreed on the direction of each result. Native Docker on x86-64 is outside this arm64 image comparison.

Startup can dominate short jobs. On arm64 at two CPUs, echo replied in 365.86 ms against 839.27 ms for go-linux. With both sums it took 738.72 ms against 888.21 ms, and blood-linux executed 10,876 M host instructions through exit against 4,140 M. On x86-64 the corresponding time pairs were 317.11 vs 756.79 ms and 633.59 vs 800.14 ms. With both sums the instruction counts were 10,137 M against 6,142 M. Use a longer computation to investigate the additional work.

### PostgreSQL with two CPUs

Use `smp-databases` to run the [fresh database comparison](harness/blood/smp_postgres.blood) with two CPUs and 1 GiB. The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53031361744/job/164208331449) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53031365473/job/164208343495) jobs at `f47d4d1` used the same pinned PostgreSQL 16 Alpine image and probes as the default benchmark. Each engine initialized five empty directories per interface. The harness checked the first authenticated query, five fresh connections per server, password rejection and shutdown. CPU and quota checks run outside the timed intervals.

Each cell gives **blood-linux / the other engine**. The two launch intervals use seconds. The two connection intervals use milliseconds.

| Host and comparison | TCP ready, s | First SQL, s | Login, ms | Reconnect, ms |
|---|---:|---:|---:|---:|
| arm64 vs go-linux | 81.53 / 9.37 | 82.24 / 9.49 | 731.82 / 118.59 | 135.01 / 33.76 |
| arm64 vs Docker | 81.63 / 1.14 | 82.29 / 1.16 | 709.22 / 19.15 | 134.76 / 13.08 |
| x86-64 vs go-linux | 53.65 / 6.78 | 54.04 / 6.85 | 394.21 / 65.47 | 92.58 / 42.21 |

The next table compares the same medians as ratios. First login begins after TCP readiness. Reconnect uses 25 new psql processes per engine. Every measured interval missed the goal. Native arm64 Docker was unavailable on x86-64.

| Host and comparison | TCP ready | Launch to SQL | First login | Reconnect | Worst |
|---|---:|---:|---:|---:|---:|
| arm64 vs go-linux | 8.701 | 8.667 | 6.171 | 3.999 | 8.701 |
| arm64 vs Docker | 71.485 | 70.812 | 37.039 | 10.299 | 71.485 |
| x86-64 vs go-linux | 7.912 | 7.894 | 6.021 | 2.193 | 7.912 |

### How CPU configuration affects initialization

Use `smp-initdb` to measure three configurations of blood-linux on the same runner. The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53033154510/job/164214293341) and [x86-64 at `1085d36`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53037003093/job/164228598838) jobs used the source of [`85324e8`](https://github.com/kazhiramatsu/blood-linux/commit/85324e8) and all six permutations of their launch order. The x86-64 workflow checked for instruction counters before building. Every trial starts with an empty directory and the same local PostgreSQL image, 1 GiB, identical probes and the same SQL settings. The server setting `jit=off` applies to SQL execution. Only the first row for each host uses JIT translation of guest instructions.

The [driver](harness/blood/smp_postgres.blood) measures six launches and 30 psql reconnects per configuration. It checks the online CPUs and requires a wrong password to fail. A client in the guest reads a row over a Unix socket after a TCP client writes it. Host instructions include all those checks and cleanup. The intervals overlap. For an even sample count the [harness](harness/blood/measure.blood) reports the upper median. Bootstrap and post-bootstrap use the entrypoint output to [mark the phases](harness/blood/container_profile.blood).

| Host and configuration | Mount | Bootstrap | Post-bootstrap | First SQL | Login | Reconnect | Through cleanup | Host instructions |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| arm64, 1 CPU, JIT | 203.2 ms | 0.31 s | 1.98 s | 3.01 s | 33.0 ms | 17.7 ms | 3.24 s | 15,415 M |
| arm64, 1 CPU, JIT off | 226.7 ms | 2.04 s | 7.76 s | 11.88 s | 92.2 ms | 31.6 ms | 12.36 s | 129,934 M |
| arm64, 2 CPUs, shared | 1,082.0 ms | 16.05 s | 52.96 s | 82.97 s | 714.8 ms | 133.4 ms | 85.12 s | 1,066,526 M |
| x86-64, 1 CPU, JIT | 308.5 ms | 0.26 s | 1.44 s | 2.50 s | 22.5 ms | 12.4 ms | 2.68 s | 19,445 M |
| x86-64, 1 CPU, JIT off | 327.2 ms | 2.15 s | 7.73 s | 11.93 s | 101.0 ms | 28.9 ms | 12.34 s | 144,162 M |
| x86-64, 2 CPUs, shared | 1,020.0 ms | 12.96 s | 41.95 s | 66.23 s | 535.7 ms | 120.1 ms | 68.02 s | 999,145 M |

On arm64, disabling translation on one CPU multiplied launch-to-SQL time by 3.94. The corresponding factor on x86-64 was 4.77. With guest translation off, the two-CPU build took 6.99 times as long as the single-CPU build on arm64 and 5.55 times as long on x86-64. The second comparison also changes the kernel, synchronization and CPU count. It cannot isolate any one of those costs.

#### One worker with the shared kernel

A separate [arm64 diagnostic](https://github.com/kazhiramatsu/blood-linux/actions/runs/53037145629/job/164227477776) at `fad595d` allowed the shared machine to start with just one CPU worker. It kept the device worker, shared memory adapter and interpreter. This is a diagnostic build. The public `--cpus 1` always selects the ordinary machine. The test used three launch orders with each configuration first, second and third once. All cases used fresh PostgreSQL data and checked the online CPU list.

| Interpreter configuration | First SQL | Post-bootstrap | Through cleanup | Host instructions through cleanup |
|---|---:|---:|---:|---:|
| Ordinary kernel, one CPU | 8.62 s | 5.49 s | 8.99 s | 129,288 M |
| Shared kernel, one CPU | 57.76 s | 36.18 s | 59.93 s | 1,068,210 M |
| Shared kernel, two CPUs | 56.94 s | 36.28 s | 58.45 s | 1,056,760 M |

With one CPU in both cases, the shared build took 6.70 times as long to reach SQL. Adding the second CPU to the shared build gave a ratio of 0.986. The first comparison includes every change between the two kernels and their memory paths. The second holds those paths fixed. Through cleanup the shared build with one CPU executed 8.26 times as many instructions as the ordinary interpreter. A second CPU contending for RAM cannot explain that extra work.

#### CPU samples during PostgreSQL initialization

The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53041094835/job/164240482527) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53041094835/job/164240482067) jobs at `87aa81e` sampled the shared machine at 199 Hz using the same one-worker diagnostic and the usual two-CPU mode. Each group spans three empty databases. The reconnect phase includes 101 extra psql logins per database. Only user CPU samples in the machine executable count. Each percentage uses all samples in that phase as the denominator. Each cell gives **one CPU / two CPUs**. The general column includes variable-width C accessors and Blood helpers. Smaller widths and other runtime code are omitted.

| Host and phase | Eight-byte loads | Eight-byte stores | General helpers | Guest kernel |
|---|---:|---:|---:|---:|
| arm64, bootstrap | 32.9% / 33.7% | 9.3% / 9.2% | 22.6% / 22.5% | 20.0% / 20.8% |
| arm64, post-bootstrap | 33.8% / 33.3% | 9.1% / 9.2% | 21.4% / 21.5% | 20.2% / 20.4% |
| arm64, reconnect | 31.4% / 31.6% | 9.4% / 9.3% | 20.4% / 19.5% | 20.6% / 20.7% |
| x86-64, bootstrap | 25.6% / 25.1% | 7.2% / 7.6% | 19.3% / 19.1% | 39.0% / 38.7% |
| x86-64, post-bootstrap | 26.0% / 24.7% | 7.2% / 7.5% | 19.0% / 19.5% | 38.2% / 38.2% |
| x86-64, reconnect | 24.9% / 25.4% | 7.4% / 7.2% | 19.6% / 19.6% | 36.9% / 35.8% |

Eight-byte reads were the largest category during post-bootstrap on arm64. On x86-64, other guest kernel functions had the largest combined share. The two-CPU samples attributed 24.7% to eight-byte reads and 7.5% to eight-byte writes. In both jobs the shares were similar with one and two CPUs. These are samples of the whole functions, including inlined checks. They do not measure the cost of a hardware memory instruction.

To repeat, use [the database sampling windows](harness/blood/profile.blood) and build the shared machine. Pass the CPU count to `database_once` in `sample_database` and read `perf script --ns -F time,ip,sym,dso`. Keep only the machine executable and group samples with `shared_category`. This experiment uses a temporary driver. Run `smp-initdb` separately to time a change without sampling.

### Reopening the same database

In [`smp-postgres`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53031368563/job/164208355152), the [private endpoint](CONTAINERS.md#use-the-docker-cli) starts three separate guests in order. Initialize a fresh 512 MiB volume on two CPUs, commit two concurrent TCP updates, then shut down. Reopen it on two CPUs and finally on three. Every guest checks its CPU count and PostgreSQL identity. Both restarts must see the correct row. The harness also tests a Unix socket and password rejection on the first launch and checks the ext4 filesystem after each shutdown.

The [arm64 at `c8481fb`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53030303618/job/164204802861) and [x86-64 at `399802e`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53031879914/job/164210145342) jobs ran the same code with a temporary workflow that repeated this sequence three times. Each column gives a separate median. The timer includes a live CPU check and a readiness probe with a two-second polling interval. The counters include the server, daemon and clients. Use these numbers only within each restart job.

| Host and volume | TCP ready | First login | Launch to SQL | Instructions to SQL |
|---|---:|---:|---:|---:|
| arm64, new, 2 CPUs | 82.74 s | 521.3 ms | 83.26 s | 1,008,812 M |
| arm64, reopen, 2 CPUs | 3.21 s | 526.2 ms | 3.74 s | 37,416 M |
| arm64, reopen, 3 CPUs | 3.24 s | 522.7 ms | 3.78 s | 37,553 M |
| x86-64, new, 2 CPUs | 66.54 s | 423.0 ms | 66.97 s | 947,067 M |
| x86-64, reopen, 2 CPUs | 3.19 s | 423.3 ms | 3.62 s | 35,163 M |
| x86-64, reopen, 3 CPUs | 3.20 s | 432.9 ms | 3.63 s | 35,277 M |

Keeping two CPUs and reusing the initialized volume reduced the median time to the first SQL result by 95.5% on arm64 and 94.6% on x86-64. The database server still starts from scratch. The third launch checks that data survives a different CPU count. Its fixed position and polling interval make this a poor measure of CPU scaling. For a repeated test that needs clean data, try [cloning an idle volume](CONTAINERS.md#clone-a-postgresql-database). Keep the fresh-directory KPI separate.

An [early trial](https://github.com/kazhiramatsu/blood-linux/actions/runs/53003804440/job/164116336053) with the original per-access mutex exceeded the 30-minute readiness timeout on the second baseline launch. A later [arm64 comparison](https://github.com/kazhiramatsu/blood-linux/actions/runs/53015338856/job/164155006148) at `842fc66` held RAM handling constant and compared CPU activation at boot with activation at init. All six databases passed. On empty directories the launch-to-SQL medians were 147.355 and 146.618 seconds respectively. CPU activation alone did little for initialization.

### Effect of the shared RAM changes

The `smp-pairs` comparison used [`df2f27c`](https://github.com/kazhiramatsu/blood-linux/commit/df2f27c) as the baseline and [`f47d4d1`](https://github.com/kazhiramatsu/blood-linux/commit/f47d4d1) as the candidate. For x86-64, a temporary workflow required counters before building the same source. The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53030692644/job/164206094414) and [x86-64 at `979fd66`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53033734602/job/164216571167) jobs each built both machines, checked the guest CPU count and alternated seven pairs after warmup. Each trial runs a fresh BusyBox guest and waits for an echo or two simultaneous sums of 0 through 399. Times end at the checked reply. Millions of host instructions (M) include exit. The worst after/before ratios were 0.1598 on arm64 and 0.1686 on x86-64.

| Host and test | Before ms | After ms | Before M | After M | Time ratio | Faster |
|---|---:|---:|---:|---:|---:|---:|
| arm64, 2 CPUs, echo | 2,176.84 | 347.80 | 11,141.68 | 2,602.34 | 0.1598 | 7/7 |
| arm64, 2 CPUs, sums | 20,976.03 | 654.61 | 57,684.74 | 8,866.66 | 0.0312 | 7/7 |
| arm64, 4 CPUs, echo | 2,603.20 | 374.78 | 12,354.93 | 2,739.60 | 0.1440 | 7/7 |
| arm64, 4 CPUs, sums | 20,488.02 | 687.20 | 58,826.36 | 9,047.76 | 0.0335 | 7/7 |
| x86-64, 2 CPUs, echo | 1,639.64 | 276.39 | 12,467.13 | 2,409.81 | 0.1686 | 7/7 |
| x86-64, 2 CPUs, sums | 14,706.55 | 547.90 | 56,637.93 | 8,272.54 | 0.0373 | 7/7 |
| x86-64, 4 CPUs, echo | 1,916.31 | 304.07 | 13,705.92 | 2,535.22 | 0.1587 | 7/7 |
| x86-64, 4 CPUs, sums | 15,365.30 | 573.31 | 59,162.71 | 8,441.25 | 0.0373 | 7/7 |

### Shared memory CPU samples

After the timed trials, `smp-pairs` runs both builds again on the same runner. It uses the [same commands](harness/blood/container_profile.blood) and checks each answer before it [classifies the samples](harness/blood/profile.blood). Search the step summary for `smp: before` and `smp: after`.

The percentages describe user CPU samples in the machine executable at 997 Hz. A worker waiting off CPU contributes no samples. An inlined function counts toward its caller. Use the paired elapsed times and instruction counts to decide whether a change helped. The job keeps addresses, symbols and raw perf data out of the summary and uploads no profile files.

On the two-sum workload, the baseline spent much of its user CPU time in mutex routines. Here is the original mutex share alongside selected categories after the change. The general load and store column includes the Blood helpers and variable-width operations separately from the C functions for a particular width.

| Host | Before, mutex | After, 8-byte loads | 8-byte stores | General loads and stores | Other guest kernel |
|---|---:|---:|---:|---:|---:|
| arm64, 2 CPUs | 50.70% | 30.05% | 12.15% | 23.27% | 19.18% |
| arm64, 4 CPUs | 50.00% | 28.54% | 14.02% | 22.21% | 18.61% |
| x86-64, 2 CPUs | 51.24% | 12.91% | 28.98% | 19.53% | 25.67% |
| x86-64, 4 CPUs | 34.28% | 14.01% | 23.64% | 21.08% | 29.22% |

For the next experiment, keep the guest kernel, memory size and CPU count fixed. Count aligned eight-byte operations and accesses crossing a word boundary on a separate diagnostic build. For PostgreSQL, start with the eight-byte read path on both hosts. Check eight-byte stores separately on x86-64, where they accounted for 29% in the two-CPU shell sample. Sample again on the runner used for the change. Compare a change to the cost of one of those paths with `smp-pairs`, using a parent revision as the baseline on both hosts. Require the standalone tests, topology checks, task migration and oversubscribed 16-CPU boot. Run `smp-initdb` and `smp-databases` to check whether less work in the interpreter reaches the SQL client. A short shell alone cannot establish a database win.

A [shared JIT](MACHINE.md#the-guests-processor) would also need a multi-processor entry point, atomic instructions, synchronization with ordinary memory access and invalidation of stale guest mappings and translated code on every CPU. Keep the single-CPU snapshots and translation cache separate.

### Experiments with CPU startup and shared memory

The first shared machine (`c3f7cb0`) took a mutex for each scalar memory operation. In a [CPU profile](https://github.com/kazhiramatsu/blood-linux/actions/runs/52994706279/job/164085802055), the mutex took about 46% of the user CPU samples on both the two- and four-CPU worker tests. The [RAM adapter](machine/ram.c) lets processors access the same allocation through atomic words. It preserves neighboring bytes on a partial store. To borrow a slice of bytes, copy a range or cross a word boundary, a worker first obtains exclusive access. Task switches and the wait queue release their access before blocking.

Bringing all CPUs up early also costs work. In a [diagnostic console session](https://github.com/kazhiramatsu/blood-linux/actions/runs/53011016081/job/164140564884) with four CPUs, an echo and shutdown, the host saw 801 guest task switches, 183,812 clock calls and 365,094 accesses crossing a word boundary. These are counts for the entire session. They cannot establish the cost of a switch. The [launcher](harness/blood/runtime.blood) now lets CPU 0 boot a session until init runs. Every CPU is available to the first command. A console still brings all CPUs online during boot.

The arm64 [ordered comparison](https://github.com/kazhiramatsu/blood-linux/actions/runs/53018704115/job/164166264729) at `ed89ccb` and the x86-64 [counter run](https://github.com/kazhiramatsu/blood-linux/actions/runs/53018707642/job/164166810193) at `36abcdc` changed CPU activation first, then RAM. Both jobs measured each change separately. They also compared both changes against `df2f27c` in a fresh set of pairs. Each entry below gives the time ratio followed by the host instruction ratio. Each column uses seven pairs after warmup.

| Host and change | 2 CPUs, echo | 2 CPUs, sums | 4 CPUs, echo | 4 CPUs, sums |
|---|---:|---:|---:|---:|
| arm64, activation alone | 0.914 / 0.970 | 0.989 / 0.962 | 0.904 / 0.954 | 0.999 / 0.996 |
| arm64, RAM after activation | 0.242 / 0.459 | 0.049 / 0.308 | 0.202 / 0.431 | 0.049 / 0.308 |
| arm64, both together | 0.209 / 0.441 | 0.048 / 0.312 | 0.192 / 0.417 | 0.053 / 0.310 |
| x86-64, activation alone | 0.753 / 0.945 | 1.527 / 1.164 | 0.739 / 0.917 | 0.870 / 0.938 |
| x86-64, RAM after activation | 0.342 / 0.417 | 0.070 / 0.330 | 0.339 / 0.416 | 0.058 / 0.297 |
| x86-64, both together | 0.260 / 0.396 | 0.056 / 0.292 | 0.235 / 0.375 | 0.068 / 0.312 |

Keep the two changes together. On x86-64, activation alone made two workers on two CPUs slower in six pairs. With [the RAM changes alone](https://github.com/kazhiramatsu/blood-linux/actions/runs/53014970634/job/164154434295), four-CPU startup regressed in all seven pairs. Its separate sampling step failed after timing. With both changes, all 56 paired trials improved. The [reverse order test](https://github.com/kazhiramatsu/blood-linux/actions/runs/53015521181) on both hosts also tested the first task's CPU affinity at 2, 3, 4, 8 and 16 CPUs.

Moving first access to a separate function kept the usual bounds and exclusion checks inside the [scalar helpers](machine/ram.c). It reduced time by 15–17% on [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53016543751/job/164159018762) and 11–19% on [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53019352637/job/164168726590). On the latter host, those helpers and their inlined checks still accounted for 79–82% of the sampled user CPU time.

The converter knows the width of each load and store. Selecting a width-specific helper at build time removed 18–19% of host instructions on [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53019761702/job/164169784940) and about 18% on [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53024074916/job/164184482420). The arm64 job also forced all the scalar functions inline in a separate trial. Peak memory grew by over 1 GiB with less than 0.1% change in instruction counts. We dropped that trial.

An active processor can keep its slot. Only a new access needs to check whether to release it immediately. Moving this check reduced elapsed times by 15–19% on [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53024247173/job/164184719693) and 12–17% on [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53026630657/job/164192623355). On x86-64, eight-byte stores accounted for 29% of user CPU samples when running the two shell commands on either two or four CPUs. Width labels include any work inlined into the corresponding C function.

A further experiment simplified writes until the second worker registered. It made all four [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53028538579/job/164198952932) medians 2–5% slower. On [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53028542284/job/164198966272) the two startup medians improved but the two computations lost six of seven pairs at each CPU count. The extra path was dropped.

The [pinned converter](https://github.com/kazhiramatsu/wasm2blood/blob/2554f9871f58c58b2e711224e8d623fcd858cd64/converter/atomics.blood#L65-L99) uses the same scalar helpers for atomic and ordinary loads and stores. Its lowering of `atomic.fence` relies on ordering in those helpers. Keep the memory operations ordered when changing this code.

Use the [standalone probes](DEVELOPMENT.md#multi-cpu-tests) before changing synchronization. In [one alternative](https://github.com/kazhiramatsu/blood-linux/actions/runs/53000784150/job/164106148200) a table of locks let four-CPU workers finish sooner but made four-CPU startup 1.43 times as long on arm64. [Retaining large converter callbacks](https://github.com/kazhiramatsu/blood-linux/actions/runs/52993069775/job/164080300918) raised peak build memory from 9.6 to 12.6 GiB. [A separate path for the clock](https://github.com/kazhiramatsu/blood-linux/actions/runs/53012505326/job/164145561037) lost 25 of 28 pairs on arm64. Its post-measurement sampling failed because `perf script` needed an additional field. The [format check](https://github.com/kazhiramatsu/blood-linux/actions/runs/53015205669) confirmed the fix on both hosts.

## Read the measurements

Each ratio is the blood-linux median divided by the comparison median on **one runner in one job**. Smaller is better. Use the unrounded ratio to evaluate a close result. Runner speeds vary too much to subtract times from different jobs. The [KPI definitions](harness/blood/kpi.blood) own all limits.

- `image.*` compares the direct process interface with [go-linux v0.4.1](harness/programs/golinux/go.mod) on both architectures. The [Go driver](harness/programs/golinux/image/main.go) loads the same arm64 image, converts it to EROFS and runs it in go-linux. The build uses the same Blood frontend on both sides. Only the guest executing RUN changes. The resulting IDs must match and both images must run.
- `native.*` compares two Docker sockets through the same Docker client on a native arm64 Linux runner. The Docker server uses BuildKit. The blood-linux server supports the classic API. Both build with `--no-cache --network none` from a local base. Both results must print `ready`. No cross-architecture Docker emulation enters this series.
- `image.worst` and `native.worst` take the largest time ratio in each group. `container.worst` covers all twenty-two pairs on arm64. A tie or a loss on any operation misses the goal. A successful workflow can still have open speed goals. `container.missing` fails CI for absent, nonpositive or nonfinite required times. x86-64 has no native Docker or combined ratio.
- In the source results, direct times start with `image.` and Docker client times start with `docker.`. For example, compare `docker.query.blood.ms` with `docker.query.docker.ms`. Through-exit uses `start.*.end`. The report and [container chart](https://github.com/kazhiramatsu/blood-linux/blob/kpi/containers-light.svg) use the same pairs.

| Operation | Input and timed interval |
|---|---|
| `build` | Seven two-stage builds. RUN writes a timestamped file, COPY brings it into the final image, CMD reads it. |
| `start` | Eleven fresh Alpine containers from local images. Time to the first complete line from `/bin/echo ready`. |
| `exit` | The same eleven launches through successful command exit and cleanup. |
| `exec` | A new command in a live machine. Five batches of 31 commands per direct engine, or 31 independent Docker CLI processes per socket. |
| `load` | Eleven imports of the same archive. Direct imports use empty stores. Docker removes the tag after each pair and can retain layers. |
| `first` | First output of the first container immediately after each import, before inspection. |
| `total` | Median of the eleven per-trial sums of import and first output. This captures work moved between the two operations. |
| `ready` | Five fresh PostgreSQL data directories per engine. From launch using a local image through the first successful TCP readiness probe. |
| `query` | From each of those launches through the first authenticated SQL response. |
| `connect` | The client portion of that first query, including starting a new psql process, TCP, SCRAM, SELECT and exit. |
| `reconnect` | Five more fresh psql clients on each of those five servers. Each of the 25 timed sessions authenticates and verifies the same query. No connection is pooled. |

The harness alternates which engine goes first. Network retrieval and test setup are outside timed trials. Alpine trials have a discarded warmup. The first database is included even when it pays a one-time preparation cost. Compare corresponding rows within a group. Direct starts have no Docker client overhead.

## Reproduce a change on GitHub Actions

Use [Profile](.github/workflows/profile.yml) to build two checkouts on the same runner. The [quick start](README.md#quick-start) exposes the same commands as `blood-linux`. Both revisions need a compatible `./harness.sh` command interface. Choose an ancestor as the baseline. The job checks ancestry and shares the kernel library only for matching build inputs. Each revision has its own machine, helper and private image store. Profiles never publish KPI history.

Profile logs show the after/before ratio of medians, followed by the median of the individual time ratios and counts of faster, tied and slower trials. Check both. Equal medians can hide a change that wins most pairs. A single trial can dominate a small sample. For exec batches and database reconnects, samples in the same process or on the same server share state. The counts describe the observations and do not establish statistical significance.

For a single optimization, push a test branch with the candidate at its tip. The parent is the baseline. Keep performance experiments on GitHub Actions.

```sh
git push origin HEAD:refs/heads/profile/containers/my-change
gh run list --branch profile/containers/my-change --workflow profile.yml
```

For a specific suite on a branch already on GitHub, use the Actions UI or dispatch the workflow. Change the ref and baseline together when comparing earlier commits.

```sh
gh workflow run profile.yml --ref main -f baseline=HEAD^ -f suite=postgres -f runner=ubuntu-24.04-arm
gh run list --branch main --workflow profile.yml
gh run view RUN_ID --log | grep 'container:'
```

| Suite | What to inspect |
|---|---|
| `all` | Direct, Docker CLI and fresh PostgreSQL comparisons. Use this for the overall effect. |
| `smp` | Run [multi-CPU correctness checks](DEVELOPMENT.md#multi-cpu-tests) on one revision. The baseline is unused. |
| `smp-layout` | Compare [one guest or two](#one-guest-or-two) on one revision. Measure startup and two simultaneous jobs separately with and without JIT, then check a shared two-CPU guest. Compare pipe exchanges between tasks on the same CPU and across CPUs. |
| `smp-initdb` | Time the [same fresh database](harness/blood/smp_postgres.blood) on one CPU with the JIT, one CPU without it and two CPUs in one guest. Run all six orders. Count host instructions through cleanup. |
| `smp-postgres` | Start a fresh PostgreSQL 16 Alpine database on two CPUs through the private Docker endpoint. Require password rejection, SQL over TCP and a Unix socket, two concurrent updates, clean shutdown and persistence on fresh two- and three-CPU machines. The readiness probe has a two-second timeout and two seconds between attempts. |
| `smp-databases` | Request two CPUs and 1 GiB for five fresh PostgreSQL 16 Alpine servers per engine. Compare TCP readiness, launch to first SQL, first login and 25 reconnects. Keep direct and Docker CLI times separate. |
| `smp-containers` | [Compare Alpine launches and two shell computations](#multi-cpu-container-comparisons) with go-linux and, on arm64, native Docker. |
| `smp-pairs` | Choose two revisions with `build --cpus 2` and `exec --cpus N`. Alternate seven pairs after a warmup on two and four CPUs. Compare a fresh BusyBox reply and two concurrent shell computations with checked results. The final step [samples each revision](#shared-memory-cpu-samples) outside the timed trials. |
| `direct` | 13 imports with first starts, 21 repeated starts, five exec batches and nine builds. |
| `cli` | 51 execs, 21 starts and nine builds using the same Docker CLI against two blood-linux daemons. |
| `daemon` | 13 first requests on independent fresh daemons. Server setup is outside the timer. |
| `scale` | 101 starts before 81 execs and nine builds to detect growing container lookup costs. |
| `imports` | 51 imports into empty stores, each followed by a first start. Both `direct` and `imports` also report their initial load, first line and sum separately, outside the repeated trials. |
| `builds` | 23 two-stage builds per revision. Check the image ID on every build and run both outputs. |
| `builders` | Repeat small or conflicting build results with 51 direct builds and 61 Docker CLI builds per revision. Keep the CLI exec and start controls. Each group has one warmup pair. Compare the revisions within each interface. |
| `copy` | Run `builds` first, then 23 no-cache builds that copy a 32 MiB file onto the local Alpine base after one warmup. Require identical image IDs and run SHA-256 inside both final guests outside the timer. |
| `sessions` | 41 batches of 31 direct command connections. Time covers a single exec. Instructions cover the whole batch including VM startup and warmup. |
| `large` | Start `/bin/echo` in the PostgreSQL image. Check the unprepared launch separately, then compare 15 fresh VMs to isolate image work from database initialization. |
| `preparation` | For each of 11 pairs, remove the prepared archive from both private stores, keep the OCI blobs and run `/bin/echo` in the PostgreSQL image. Check that the launch recreates the archive. Follow with `large` as a control on the same host. Neither runs a database. |
| `postgres` | Five fresh databases per revision. Inspect detached start, TCP readiness, first SQL, first login, 25 fresh reconnects and cleanup separately. |
| `database` | Sample user CPU time during bootstrap, post-bootstrap and 303 authenticated logins on one revision. This is a separate Actions job. The paired baseline is unused. |
| `initdb` | Use the same instrumented harness with both machines. Alternate eleven fresh databases each. Check mount, bootstrap, post-bootstrap, TCP, SQL and full cleanup including instruction counts. |
| `initdb-long` | Repeat `initdb` with 25 new databases and 125 reconnects per revision. Use this to check a small change or a split result. |
| `connections` | Alternate 51 fresh authenticated clients per revision after two independent servers have started. No pooling. |
| `workloads` | Compare the six standard machine workloads on seven independent machines per revision. Verify all three rounds in each VM and compare the fastest round. Instruction counts cover the full machine lifetime. |
| `memory` | Rotate both revisions and unkernel through 15 fresh VMs each per workload. Use all three KPI rounds, check every output and report median, minimum and maximum peak RSS and the median of each ratio. This diagnostic leaves the normal KPI unchanged. |
| `jit` | Run `workloads` and `initdb` together. This covers six machine workloads, then 11 cold databases and 55 fresh reconnects per revision. |
| `interpreter` | Run the same six workloads with the guest JIT disabled. Check one round per VM, seven VMs per workload. |
| `boots` | Pair 31 first boots and 61 boots with saved translations. Each revision primes its own file. Time to the same first shell reply as the KPI, count instructions through shutdown. On Linux, follow with 21 separate instrumented boots of each kind on the candidate. |
| `snapshots` | Compare four sets of 200 shell restores with native sh. Collect instruction counts separately from 60 more restores per revision. On Linux, break down 51 extra restores on the current revision. |
| `live-snapshots` | Compare [live PostgreSQL snapshots](#restoring-a-running-postgresql-server). Measure five saves and their first restores, then nine restores of the last saved state per revision. Check independent commits and clean shutdown on each trial. |

The database pairs retain the first cold launch and alternate which side goes first. Check both launch orders separately. Both ratios are candidate divided by baseline. Also compare the median of the five new clients on each database, pairing one server with one server. In an [arm64 control with identical machines](https://github.com/kazhiramatsu/blood-linux/actions/runs/52895962869/job/163759082988) the 25 TCP pairs gave a median ratio of 1.0015, with 12 wins. The medians for the two launch orders were 1.0074 and 0.9994. Reconnects grouped by server gave 1.0104 with seven wins. Repeat small differences before crediting a change.

A socket profile opens counters **before** spawning both daemons. Counts include the client, the two process trees and the idle peer. The native Docker KPI intentionally omits client-only instruction counts. A measured improvement should have a paired run, revision IDs, trial count, time and instructions in the commit. If counters are unavailable, repeat on a fresh runner. Confirm the full test workflow before merging. Keep regressions and cold costs visible.

## Inputs and correctness

- [Official CLI selection](harness/blood/official.blood) downloads and verifies [docker/cli at 0fd4807](https://github.com/docker/cli/tree/0fd480722286da80ac4d4210f56102c5b9100efe/e2e). It runs ten unchanged cases against the blood-linux socket. They are `TestBuildFromContextDirectoryWithTag`, `TestRunAttach`, `TestRunInvalidEntrypointWithAutoremove`, `TestAttachExitCode`, `TestContainerRename`, `TestKillContainer`, `TestInspectInvalidReference`, `TestCreateWithEmptySourceVolume`, `TestCreateWithEmptyVolumeSpec` and `TestMountSubvolume`. Separate project tests check live exec, streams, logs, status and shutdown, then build and run [examples/hello](examples/hello/Dockerfile) using the pinned Alpine base. This selection covers basic compatibility only.
- The same file pins the Alpine index used by those upstream tests. [PostgreSQL](harness/blood/postgres.blood) pins the Linux arm64 manifest of the official PostgreSQL 16 Alpine image. Each database starts with a new password and empty storage, a 1 GiB machine or Docker memory limit, 8 MiB shared buffers, ten connections, JIT disabled in PostgreSQL and TCP password authentication. The guest translator stays active. The host waits 20 ms between unsuccessful `pg_isready` attempts. [Client setup](.github/actions/postgres/action.yml) resolves Ubuntu's wrapper once and checks both binary versions for every engine.
- The direct smoke test checks the server identity, rejection of a bad password, table creation, insert, reconnect, the committed row, guest Unix-socket access and a clean stop. The Docker timing check verifies identity, denial of a bad password and exit status on both sockets. Never reuse a database, credentials or a running server in a cold trial.
- Only reports, charts and timing data belong on the KPI branch. Follow [THIRD-PARTY.md](THIRD-PARTY.md) for guest code and binaries.

### Initialized PostgreSQL volumes

The [volume suite](.github/actions/volumes/action.yml) runs separately after measurement on both Linux hosts. macOS runs the same correctness checks without the paired timings. `blood-linux volume-tests --postgres` uses a private store and socket. Its `volumes:` lines time a first launch on a new ext4 disk, reattachment after removal, and two launches from that idle disk's clones. Each launch reports time through the detached Docker client returning, TCP readiness and the first authenticated SQL query. The second clone starts with the first still running. Each clone timing includes the built-in command, file copy or reflink, sync and publication. The suite runs `e2fsck -fn` outside the timings on the original and both concurrent clones. Instruction counts, when available, cover the clone command.

The single launches above test behavior. For comparable times use `blood-linux volume-tests --postgres --repeat 5` as CI does. After the checks, the harness alternates which case starts first in each pair. The image, running Engine and PostgreSQL settings stay the same. Each trial uses a new disk and a new machine. A fresh cluster must have a different identifier. A clone must retain both the identifier and the seed row. Both must pass authentication checks and shut down cleanly.

For each trial add the time of `volume create` or `volume clone` to launch through the first successful SQL query. Report the median for each case and divide the clone median by the create median. Later reconnects, data checks, shutdown and deletion are outside this interval. The seed was initialized once before the trials. The clone cases skip `initdb`. This measures the benefit of reusing an initialized cluster within blood-linux. Keep all eleven comparisons against go-linux and Docker on their existing inputs.

In [the five-pair check of `8e041d7`](https://github.com/kazhiramatsu/blood-linux/actions/runs/52909684039), both Linux filesystems used sparse copies. Read across each row. The two machines have different speeds. The [macOS job](https://github.com/kazhiramatsu/blood-linux/actions/runs/52909684039/job/163803850000) confirmed a reflink and checked the three database disks offline.

| Linux job | Clone command | Clone instructions | Create + SQL | Clone + SQL | Ratio | First login, fresh / cloned |
|---|---:|---:|---:|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52909684039/job/163803850137) | 102.94 ms | 3.357 M | 3103.7 ms | 503.8 ms | 0.162 | 31.13 / 39.09 ms |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52909684039/job/163810313578) | 17.75 ms | 2.299 M | 2599.1 ms | 507.6 ms | 0.195 | 22.11 / 38.34 ms |

The first login alone took longer on both clones. The larger saving came before TCP readiness. A follow-up can count guest disk reads between readiness and the first SELECT and compare them with a second SELECT in a new connection. Keep the first connection separate from the five reconnects. Use [disk request accounting](machine/disk.c) for aggregate counts and leave guest data off the console.

To check another filesystem in Actions, set `BLOOD_VOLUME_TEST_DIR` to a writable directory on it and run `blood-linux volume-tests --postgres --repeat 5`. The harness creates and removes its own private subdirectory there. It keeps the local sockets in a short path under `/tmp`. Look for `median reflink` or `median sparse copy` in the output.

A [separate XFS check of `f895b3b`](https://github.com/kazhiramatsu/blood-linux/actions/runs/52911375005) used a disposable host filesystem with reflinks enabled. Only runner provisioning mounted the host filesystem. The unprivileged harness verified `FICLONE`, independent writes, clean filesystems and removal of its scratch directory. These are five pairs within each job. The sparse and reflink jobs ran on different machines, so their absolute times do not measure the effect of switching filesystems.

| XFS job | Clone command | Clone instructions | Create + SQL | Clone + SQL | Ratio | First login, fresh / cloned |
|---|---:|---:|---:|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52911375005/job/163809386978) | 1.80 ms | 0.823 M | 1975.7 ms | 297.7 ms | 0.151 | 18.91 / 25.83 ms |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52911375005/job/163811145488) | 2.54 ms | 0.977 M | 2599.0 ms | 473.3 ms | 0.182 | 21.81 / 40.01 ms |

The [Linux range-copy experiment](https://github.com/kazhiramatsu/blood-linux/actions/runs/52910773680) paired `aa26ec2` with `0cce6a2` on the same initialized, idle PostgreSQL disk. After a warm-up the two commands alternated for 21 pairs. The variant called `copy_file_range` for each extent reported by `SEEK_DATA` and `SEEK_HOLE`. The first and last copies matched byte for byte. In the final pair on each host, allocation rose from 63,176 to 113,480 blocks of 512 bytes each. Zero-filled regions can still occur inside data extents. Keep the streaming fallback that skips zero buffers.

| Linux job | Median clone time, streaming → range | Median instructions, streaming → range | Faster range copies |
|---|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52910773680/job/163807416762) | 104.58 → 179.22 ms | 6.526 → 0.842 M | 0 of 21 |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52910773680/job/163807416423) | 140.06 → 254.62 ms | 3.947 → 0.978 M | 1 of 21 |

### Restoring a running PostgreSQL server

Use `blood-linux snapshot-tests --postgres --repeat 5` in GitHub Actions. The [suite](harness/blood/live_postgres.blood) saves a running PostgreSQL 16 Alpine server with a committed row. It verifies the postmaster PID, server start time, cluster identifier and row in two copies, tests independent updates and runs read-only ext4 checks after shutdown. A second generation must resume after removing the source, its image and its named volume.

The timed pair uses the built-in CLI on both sides. Restart clones the cleanly stopped original volume and boots the image. Restore copies the saved backing disk and resumes the running server. Both use an initialized cluster, a 1 GiB guest, a 256 MiB disk, 8 MiB shared buffers and the same host clients. The harness warms both paths once and alternates order. The first SQL interval ends after an authenticated query. Login covers just the final client call. Instructions include the harness and inherited processes. Capture is a separate one-time cost. Keep these results separate from the fresh-database Docker and go-linux KPIs.

The suite also measures an authenticated `UPDATE` in a second connection, total time from launch through that commit, and total time through shutdown. Each trial must change one seed row and return the expected server identity. It must leave a clean ext4 disk before cleanup. Read the three intervals independently to spot work delayed until the first WAL flush.

For a change to the runtime, compare two revisions in the [paired profile](harness/blood/live_profile.blood). Both must support `snapshot create --verbose`. Set `baseline` to the parent of the change. The following command starts with the revision that introduced early guest release. Repeat with `runner=ubuntu-24.04` for x86-64.

```sh
gh workflow run profile.yml --ref main -f baseline=5196bf0 -f suite=live-snapshots -f runner=ubuntu-24.04-arm
```

Each revision uses its own build, image store, original disk and running server. Only the pinned image and workload are common. After a warm-up, five alternating pairs measure the save command and first restore of each new snapshot. The harness then shuts down both sources, warms up again and alternates nine pairs from the last two snapshots. A saved machine always resumes on its own build. Compare the command time with the time through guest release. Instruction counts for the save include activity in the running sources. No separate counter sample is taken at the release boundary.

These [five-pair checks](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096350955) used `46dc98f`. Each row compares two paths within one job, including the disk copy. Both used sparse copies. The [earlier baseline](https://github.com/kazhiramatsu/blood-linux/actions/runs/53091145822) at `0366a2c` measured only through the first SQL.

| Linux job | Restart to SQL | Restore to SQL | Restore / restart | Login, restart / restore | M instructions, restart / restore |
|---|---:|---:|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096350955/job/164419102511) | 389.8 ms | 92.3 ms | 0.237 | 25.87 / 14.79 ms | 1958.35 / 116.87 |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096350955/job/164419668206) | 510.1 ms | 142.6 ms | 0.280 | 39.71 / 21.71 ms | unavailable |

| Same job | UPDATE alone, restart / restore | Through commit | Through shutdown | One save, release / publication |
|---|---:|---:|---:|---:|
| arm64 | 19.6 / 20.0 ms | 410.3 / 112.4 ms | 447.7 / 172.1 ms | 109.0 / 1346.6 ms |
| x86-64 | 28.2 / 30.2 ms | 538.4 / 170.4 ms | 589.8 / 241.7 ms | 146.7 / 2184.8 ms |

For a rough estimate of when repeated use pays for the save, divide publication time by the time saved per restore. Using the first SQL medians and the one observed save per job, the first whole numbers of sequential restores that cover the save are five on arm64 and six on x86-64. This estimate excludes preparing the original server, any parallelism and cleanup.

In a [four-way restore](https://github.com/kazhiramatsu/blood-linux/actions/runs/53094003235) at `de43b48`, the test deleted the source, image and volume, waited 75 seconds, then issued four simultaneous restores. Each saw the original PID, postmaster start time and cluster identifier. All four committed different values and kept serving clients after deletion of the snapshot. In the writable, private mappings of the memory file, `/proc/PID/smaps` reported 79,300–79,364 KiB shared clean and 6,284–6,332 KiB private dirty per [arm64 machine](https://github.com/kazhiramatsu/blood-linux/actions/runs/53094003235/job/164411781664). The [x86-64 machines](https://github.com/kazhiramatsu/blood-linux/actions/runs/53094003235/job/164411781511) showed 79,920–84,560 KiB shared clean and 6,236–6,340 KiB private dirty. These figures cover only the selected file mappings. Shared pages count in multiple processes.

Set `BLOOD_VOLUME_TEST_DIR` to a writable directory in Actions to exercise another host filesystem. The [XFS test](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096296528) at `9fc388c` required `FICLONE` for every disk, including read-only mounts and the next generation. The runner provisioned a disposable filesystem. The unprivileged suite passed with sparse fallback disabled on [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096296528/job/164418936647) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096296528/job/164418936326). The regular suite supports both copy paths.

#### Combined result for live snapshots

The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096349814/job/164419106383) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096354154/job/164419116485) profiles compared `5b8cd08` → `46dc98f`. Each column gives paired medians in ms within one job. The parent already supported live snapshots. These trials compare implementation changes to that feature.

| Milestone | arm64 | x86-64 |
|---|---:|---:|
| Request through guest release | 1728.5 → 106.6 | 1918.3 → 123.9 |
| Save through publication | 1731.12 → 1628.36 | 1920.01 → 1916.08 |
| First restore through first SQL | 137.12 → 77.07 | 154.05 → 155.17 |
| First restore through commit | 167.82 → 114.62 | 184.59 → 183.81 |
| Repeated restore through first SQL | 136.66 → 74.47 | 57.82 → 57.13 |
| Repeated restore through commit | 167.02 → 104.58 | 86.81 → 84.80 |
| Repeated restore through shutdown | 247.70 → 183.53 | 145.75 → 150.13 |

All five saves released the guest sooner on each host. Save instructions fell from 142.41 to 20.39 M on arm64 and from 39.37 to 14.67 M on x86-64. The arm64 `UPDATE` alone took longer for both the first restore (30.40 → 31.94 ms) and repeated restores (29.92 → 31.08 ms). On x86-64, the first attach took 122.68 → 123.76 ms and the first SQL also lost. Only four of nine repeated restores won through SQL and three won through shutdown. Prioritize the release interval for a running source and verify the whole transaction for each consumer.

#### How long the source pauses

The [phase probe](https://github.com/kazhiramatsu/blood-linux/actions/runs/53092028601) found that synchronizing the memory file dominated capture. In `5196bf0`, the guest resumes as soon as all bytes have private copies. The controller keeps descriptors open through synchronization and publishes only after the writes succeed. `snapshot create --verbose` reports time from the first park request through release, including any busy retries, and total time through publication.

The [paired check](https://github.com/kazhiramatsu/blood-linux/actions/runs/53092485997) compared the parent `5b8cd08` with this change, using identical initialized databases in two running machines. One warm-up per revision preceded five alternating pairs. Every saved server was restored and probed. Medians are before → after. The shorter pause costs slightly more user instructions. The time to a durable snapshot is similar.

| Linux job | Request through release | Through publication | M instructions per command |
|---|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53092485997/job/164406991005) | 1358.8 → 136.2 ms | 1359.9 → 1357.4 ms | 131.56 → 131.61 |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53092485997/job/164406991140) | 1689.2 → 122.5 ms | 1690.0 → 1686.6 ms | 34.27 → 34.42 |

The [memory writer](machine/snapshot.c) can read a full part directly from the parked machine. It skips free parts, clears the free pages of mixed parts in a buffer and combines adjacent direct writes up to 1 MiB. A comparison with the original writer on 96 synthetic layouts checked every output byte and every mapping record, including a partial bitmap and holes across write boundaries.

Each row below compares **one change** with its parent on one runner. The [direct write trial](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095084747) compared `8d252e4` with `5081791` for `cb9a300`. The [batching trial](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095389634) compared `5081791` with `3fd5841` for `81c9191`. All five pairs in each job shortened the pause. Synchronization still accounts for most of the command time. Publication can vary, including a [counterless x86-64 trial](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095084747/job/164417533182) where direct writes took 2406.51 → 2429.18 ms through publication.

| Change and job | Request through release | Through publication | M instructions per command |
|---|---:|---:|---:|
| Direct, [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095084747/job/164415144259) | 114.6 → 107.9 ms | 1750.13 → 1741.89 ms | 142.66 → 21.93 |
| Direct, [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095084747/job/164418282041) | 144.3 → 137.9 ms | 1920.98 → 1919.63 ms | 39.84 → 15.14 |
| Batching, [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095389634/job/164416103882) | 144.6 → 111.3 ms | 1564.22 → 1526.92 ms | 21.63 → 20.09 |
| Batching, [arm64 repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095389634/job/164416970251) | 138.0 → 105.3 ms | 1558.66 → 1525.49 ms | 21.63 → 20.22 |
| Batching, [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095389634/job/164416104297) | 136.9 → 120.8 ms | 1930.93 → 1922.66 ms | 15.41 → 14.56 |

The restore control had mixed results. In the first arm64 batching job, all nine repeated restores lost through commit, with medians of 91.72 → 97.31 ms. The repeat won seven of nine, with 98.69 → 98.48 ms. On x86-64 the medians were 83.01 → 83.48 ms, with six of nine wins. Batching changes capture only. To reproduce, dispatch `live-snapshots` against `cb9a300` at `81c9191` and keep the release, publication and restore intervals separate.

#### Private disks on restore

Reflinks, read-only disks and durable volume clones sync before use. For a temporary writable Linux disk copied by streaming, `5f7212c` requests writeback while the guest reconnects. The same open file description goes to the [disk adapter](machine/disk.c). Guest flush requests still issue `fdatasync`. An unsupported hint falls back to a synchronous copy. The saved master remains read-only.

The [isolated comparison](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095243589) ran `5196bf0` and `f3e7a54` with the same machine executable and the same saved disk. After warm-up, 21 alternating pairs each ran a first query, committed an update, checked it from another connection, stopped the server and passed `e2fsck -fn`. Times below are medians in ms. The last column gives millions of instructions through commit.

| Job | First SQL | UPDATE alone | Through commit | Through shutdown | M instructions |
|---|---:|---:|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095243589/job/164415650893) | 134.21 → 72.58 | 24.55 → 26.05 | 158.92 → 98.93 | 261.06 → 199.61 | 218.55 → 218.84 |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095243589/job/164416314886) | 53.57 → 51.91 | 23.01 → 23.49 | 76.88 → 75.53 | 149.45 → 149.02 | 235.60 → 235.07 |

Writeback won through commit in 21 of 21 pairs on arm64 and 13 of 21 on x86-64. The isolated update took longer on both hosts. The x86-64 benefit varies with storage. In the [first job without counters](https://github.com/kazhiramatsu/blood-linux/actions/runs/53095243589/job/164415651208) time through shutdown rose from 273.73 to 286.72 ms. An [earlier trial with counters](https://github.com/kazhiramatsu/blood-linux/actions/runs/53094065544/job/164411980573) also lost through first SQL, commit and shutdown with ratios of 1.010, 1.008 and 1.005 respectively. Keep the slow cases in the results.

Simply skipping synchronization on the ephemeral disk [moved the wait to the first commit](https://github.com/kazhiramatsu/blood-linux/actions/runs/53092869547/job/164408907463). On arm64 the first SQL dropped from 131.54 to 51.35 ms, but the update grew from 26.19 to 105.36 ms. That variant was discarded. To improve this further, separate the host disk copy and first WAL flush on the same runner. Check the repeated and first restores in `live-snapshots`. Keep an unmodified master, a real synchronous transaction and the clean-disk check.

## Source map

| Task | Start here |
|---|---|
| Reproduce or extend a pair | [Paired profiler](harness/blood/container_profile.blood), [live database profile](harness/blood/live_profile.blood), [runner steps](.github/workflows/profile.yml), [process timing](harness/blood/process.blood) |
| Direct and Docker comparisons | [Image trials](harness/blood/image_starts.blood), [Docker trials](harness/blood/docker_times.blood), [database probes](harness/blood/postgres.blood) |
| Import and verify | [Archive reader](harness/linux/archive.blood), [image store](harness/blood/store.blood), [prepared files](harness/blood/prepared.blood), [newc output](harness/linux/cpio.blood) |
| Build an image | [Dockerfile](harness/linux/dockerfile.blood), [builder](harness/blood/builder.blood), [tree cache](harness/linux/image.blood), [layer changes](harness/linux/layers.blood) |
| Start and attach | [Machine launch](harness/blood/container.blood), [image reads](machine/host.c), [requests](harness/blood/attach.blood), [records](harness/blood/containers.blood) |
| Named volumes | [Store and clone](harness/blood/volumes.blood), [guest mounts](harness/blood/volume_runtime.blood), [Engine API](harness/blood/volume_api.blood), [PostgreSQL validation](harness/blood/volume_postgres.blood) |
| Live commands and network | [AF_VSOCK sessions](harness/linux/session.blood), [host sockets](machine/net.c), [network stack](net/stack) |
| Live snapshots | [CLI and relay](harness/blood/live.blood), [disk barrier and store](harness/blood/checkpoint.blood), [park and restore](machine/snapshot.c), [shell tests](harness/blood/live_checks.blood), [database trials](harness/blood/live_postgres.blood) |
| Translator changes | [Page identity and dispatch](cpu/guest/cpu.blood), [ARM blocks](cpu/guest/block.blood), [x86-64 blocks](cpu/guest/x64_block.blood), [native tests](cpu/test/test.c) |
| Report a new metric | [KPI definitions](harness/blood/kpi.blood), [charts](harness/blood/chart.blood), [publication](.github/actions/kpi/action.yml) |

## Experiments worth keeping

Each row compares one change against its own baseline on an arm64 Actions runner. Times are paired medians in ms. Counts are millions of host user instructions per trial through completion. Read each row independently. The commit messages include secondary outcomes.

| Change | Action and sample | Before → after (ms) | Before → after (M) |
|---|---|---:|---:|
| `a660f08` Build the guest helper with the machine | [21 starts](https://github.com/kazhiramatsu/blood-linux/actions/runs/52811646798) | 106.36 → 76.31 | 354.11 → 257.02 |
| `267f137` Keep process settings with the live container | [51 CLI execs](https://github.com/kazhiramatsu/blood-linux/actions/runs/52812193385) | 42.97 → 22.37 | 146.46 → 37.69 |
| `cad5bf1` Reuse verified image files | [21 starts](https://github.com/kazhiramatsu/blood-linux/actions/runs/52816131236) | 57.88 → 46.35 | 252.04 → 156.90 |
| `b0759d9` Share one verified base tree per build | [9 builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52816328946) | 131.35 → 106.02 | 748.35 → 459.78 |
| `9dc0ad6` Prepare the image on import | [13 imports plus first starts](https://github.com/kazhiramatsu/blood-linux/actions/runs/52817187965) | 73.14 → 66.38 | 374.74 → 282.25 |
| `7d54599` Pass the verified image file to the machine | [5 PostgreSQL runs through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52818150615) | 2551 → 2473 | 21615 → 21536 |
| `2f9fa31` Index container names | [81 CLI execs after 101 starts](https://github.com/kazhiramatsu/blood-linux/actions/runs/52818938111) | 16.15 → 11.36 | 45.79 → 31.15 |
| `c6dc7d7` Reuse translations of the early boot inside one daemon | [21 CLI starts](https://github.com/kazhiramatsu/blood-linux/actions/runs/52821067709/job/163506670493) | 45.39 → 42.44 | 187.33 → 156.30 |
| `b9492de` Verify stored layers one mapping at a time | [15 large image starts](https://github.com/kazhiramatsu/blood-linux/actions/runs/52821976857/job/163509744449) | 412.52 → 380.02 | 1257.79 → 1257.68 |
| `ec9aa74` Precompute the table index for direct branches | [5 PostgreSQL runs through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52823520066/job/163515009401) | 3947.01 → 3922.83 | 16875.85 → 16793.07 |
| `e4e3b33` Prepare the machine prefix once | [21 starts](https://github.com/kazhiramatsu/blood-linux/actions/runs/52824281244/job/163517569818) | 41.35 → 39.65 | 156.97 → 156.73 |
| `c22f363` Compare unchanged files with the byte library | [23 builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52824811403/job/163519361374) | 104.98 → 102.71 | 459.01 → 386.58 |
| `8c63bae` Borrow guest frame bodies | [23 builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52825043326/job/163520145865) | 105.36 → 104.23 | 459.33 → 456.80 |
| `acefc63` Transfer the RUN archive to its comparison tree | [23 builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52825327272/job/163521122801) | 79.13 → 78.40 | 459.74 → 459.25 |
| `f4e0f19` Sum four lanes of the tar header at once | [9 builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52824554860/job/163518494981) | 102.05 → 100.51 | 460.69 → 454.96 |
| `ff250f7` Overlap archive and layer verification | [5 PostgreSQL runs through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52826138769/job/163523883593) | 3867.08 → 3785.49 | 16781.12 → 16790.19 |
| `67028e3` Check aligned stack pairs with a single mask | [5 PostgreSQL runs through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52826025846/job/163523503977) | 2416.99 → 2412.40 | 16530.40 → 16409.20 |
| `839bcd1` Reuse the negotiation socket | [51 CLI execs](https://github.com/kazhiramatsu/blood-linux/actions/runs/52826606648/job/163525457804) | 21.34 → 20.49 | 37.41 → 36.86 |
| `3a1a7e6` Skip writing identical base blobs | [23 builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52825955337/job/163523265543) | 107.58 → 99.27 | 378.74 → 379.20 |
| `bc3b9de` Compare a cached layer with its verified bytes | [23 builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52827752653/job/163529354332) | 76.22 → 71.49 | 379.98 → 367.33 |
| `139341e` Check parent directories using path prefixes | [51 imports](https://github.com/kazhiramatsu/blood-linux/actions/runs/52829075265/job/163533853680) | 28.63 → 28.52 | 122.16 → 121.80 |
| `fb68fe6` Consume the base tree on the last stage | [23 builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52829201736/job/163534259697) | 91.12 → 89.62 | 366.35 → 365.12 |
| `b39329b` Reuse the machine prefix for RUN | [23 builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52831269462/job/163541324195) | 93.22 → 91.65 | 364.92 → 364.29 |
| `cfdbb32` Verify large prepared archives in two ordered parts | [11 PostgreSQL runs through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52831360867/job/163541639430) | 3795.96 → 3723.40 | 17178.82 → 17161.62 |
| `83212ee` Borrow the verified COPY destination | [23 builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52833805317/job/163549971589) | 89.68 → 86.96 | 365.01 → 363.85 |
| `87a46fa` Keep the original read descriptor on the first launch | [11 unprepared echo launches](https://github.com/kazhiramatsu/blood-linux/actions/runs/52835359550/job/163555214983) | 1236.30 → 1133.80 | 5114.00 → 5114.10 |
| `0a54ca3` Check both sections before publishing the prepared archive | [11 unprepared echo launches](https://github.com/kazhiramatsu/blood-linux/actions/runs/52836114095/job/163557757595) | 1221.79 → 1131.07 | 5114.04 → 5114.19 |
| `388d41a` Reuse the generated layer hash for the diff ID | [11 large COPY builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52837271972/job/163561683677) | 184.84 → 165.66 | 356.05 → 304.14 |
| `a5f6a58` Transfer the local context into its tree | [11 large COPY builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52837647246/job/163562929122) | 187.09 → 177.14 | 356.05 → 351.85 |
| `15de739` Reuse a verified plain tar digest during final checks | [11 large COPY builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52837652367/job/163562947493) | 184.57 → 164.32 | 356.05 → 304.14 |
| `08d7a45` Clear a saturated jump table with one fill | [11 PostgreSQL runs through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52836316230/job/163558439412) | 3958.49 → 3860.46 | 17618.15 → 17543.34 |
| `88ddb3f` Reserve the padded tar entry and both end blocks | [11 large COPY builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52838270818/job/163565036097) | 131.70 → 112.05 | 248.03 → 239.65 |
| `78eccff` Index the final tree without retaining file data | [23 large COPY builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52838758208/job/163566748783) | 114.96 → 103.15 | 239.65 → 235.59 |
| `714a1e8` Verify three archive parts alongside the original blobs | [15 prepared echo launches](https://github.com/kazhiramatsu/blood-linux/actions/runs/52838585314/job/163566137674) | 225.54 → 204.55 | 1257.65 → 1257.57 |
| `ba075f7` Keep guest x25 resident on ARM | [7 sort runs](https://github.com/kazhiramatsu/blood-linux/actions/runs/52838917636/job/163567294587) | 256.94 → 247.76 | 14344.61 → 14119.10 |
| `d1b96a5` Map one checked input layer at a time | [11 unprepared echo launches](https://github.com/kazhiramatsu/blood-linux/actions/runs/52839797441/job/163570250505) | 1012.53 → 978.15 | 5115.45 → 5116.10 |
| `dbe4c12` Hash a large input layer during expansion of the preceding layers | [11 unprepared echo launches](https://github.com/kazhiramatsu/blood-linux/actions/runs/52841839740/job/163577192721) | 983.94 → 957.70 | 5116.13 → 5119.16 |
| `f30c621` Keep large local inputs in their original buffers | [23 large COPY builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52842907924/job/163580813065) | 104.15 → 98.37 | 235.59 → 231.39 |
| `5837cbc` Collect RUN changes with the guest entry helper | [23 two-stage builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52843274418/job/163582053711) | 89.16 → 86.81 | 363.98 → 358.03 |
| `809c233` Check the last generated tar before moving it into the image | [23 large COPY builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52843483327/job/163582777903) | 100.22 → 80.64 | 235.59 → 183.62 |
| `738877f` Check prepared archives from 4 MiB in parts | [21 Alpine starts](https://github.com/kazhiramatsu/blood-linux/actions/runs/52845200599/job/163588618385) | 37.65 → 35.30 | 156.64 → 156.61 |
| `b59011c` Check parts in parallel on import as well as on launch | [51 Alpine imports](https://github.com/kazhiramatsu/blood-linux/actions/runs/52846592619/job/163593379684) | 32.63 → 30.82 | 121.92 → 121.94 |
| `39e9f49` Reuse mount helper translations across direct starts | [21 Alpine starts](https://github.com/kazhiramatsu/blood-linux/actions/runs/52848022061/job/163598280063) | 34.91 → 30.82 | 156.63 → 127.15 |
| `250a6a2` Cache the stack page separately for reads and writes | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52847608989/job/163596865650) | 3666.33 → 3459.08 | 17490.28 → 16943.69 |
| `fcb17e8` Load the page and its displacement in one ARM instruction | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52848571802/job/163600203835) | 3538.84 → 3496.95 | 16938.22 → 16828.18 |
| `98237c4` Include accesses inside a 16-byte group at a fixed stack offset | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52848948315/job/163601427144) | 2170.65 → 2108.90 | 16703.36 → 16506.95 |
| `74a953c` Reuse a verified base layer within a multi-stage build | [23 two-stage builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52849781800/job/163604218710) | 82.52 → 80.44 | 328.14 → 324.06 |
| `33b6a6d` Check both ends of a longer ARM stack access | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52850583032/job/163606920592) | 3514.30 → 3451.84 | 16595.78 → 16350.31 |
| `374adb5` Expand the largest layer while verifying a second mapping of the same file | [11 unprepared echo launches](https://github.com/kazhiramatsu/blood-linux/actions/runs/52853015958/job/163615165348) | 947.61 → 899.83 | 5087.73 → 5087.59 |
| `0dc1f3e` Keep a page number and displacement for ARM byte accesses | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52859800712/job/163638116991) | 3455.20 → 3296.98 | 16318.86 → 15881.81 |
| `eddd679` Hash immutable archive sections while writing | [51 Alpine imports](https://github.com/kazhiramatsu/blood-linux/actions/runs/52871490081/job/163677779335) | 30.80 → 29.73 | 121.94 → 122.11 |
| `eddd679` Same implementation for a larger image | [11 unprepared PostgreSQL image launches with echo](https://github.com/kazhiramatsu/blood-linux/actions/runs/52871490081/job/163677779335) | 989.10 → 932.44 | 5087.39 → 5087.68 |
| `e3c3ad1` Expand a large layer while applying earlier layers | [11 unprepared PostgreSQL image launches with echo](https://github.com/kazhiramatsu/blood-linux/actions/runs/52878119621/job/163699901365) | 942.81 → 902.81 | 5087.63 → 5087.67 |
| `48041ff` Prepare the imported archive while writing OCI blobs | [51 Alpine imports](https://github.com/kazhiramatsu/blood-linux/actions/runs/52878702758/job/163701843170) | 29.17 → 28.25 | 122.10 → 122.11 |
| `7d7dc2c` Share verified input layers with the active RUN | [23 direct Dockerfile builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52880741648/job/163708557257) | 82.23 → 78.98 | 320.05 → 318.71 |
| `c84e84e` Check a process-local page bit before a direct ARM branch | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52881280642/job/163710358698) | 3364.86 → 3303.21 | 15907.22 → 15684.00 |
| `5c8ab3f` Resolve the COPY target before lending layers to the source | [51 direct Dockerfile builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52882693647/job/163715054208) | 79.48 → 78.32 | 318.82 → 318.01 |
| `5c8ab3f` Same change with the Docker client | [61 CLI builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52882693647/job/163715054208) | 93.85 → 91.16 | 345.87 → 346.05 |
| `96f677c` Install the ARM page check on the first successful jump to new code | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52884380287/job/163720689151) | 3209.89 → 3171.21 | 15674.21 → 15530.92 |
| `5725f40` Resolve the taken path of ARM conditional branches across pages | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52886171428/job/163726774161) | 3015.60 → 2959.26 | 15529.65 → 15477.94 |
| `b840b3a` Use the checked FROM copy for a retained build tree | [51 direct builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52884568322/job/163721336086) | 76.13 → 74.16 | 317.72 → 313.63 |
| `b840b3a` Same change through the Docker client | [61 CLI builds](https://github.com/kazhiramatsu/blood-linux/actions/runs/52884568322/job/163721336086) | 92.36 → 89.17 | 345.12 → 340.80 |
| `9981065` Load aligned PC-relative data from a checked host page | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52890539315/job/163741186786) | 3104.42 → 3085.54 | 15497.95 → 15454.55 |
| `9981065` Repeat with vector, sign extension and split-page tests | [25 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52891254138/job/163743526156) | 3173.80 → 3165.21 | 15491.77 → 15440.69 |
| `8bec518` Bound each integer register transfer once | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52897507381/job/163764080794) | 1989.08 → 1963.87 | 15240.06 → 15175.37 |
| `8bec518` Repeat with per-server results and both boot modes | [25 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52898099224/job/163765994563) | 3134.73 → 3109.91 | 15451.67 → 15383.54 |

For `8bec518`, readiness won 9 of 11 in the first job. The repeat won 18 of 25 each at readiness (2888.57 → 2860.59 ms), first SQL (2920.39 → 2892.39 ms) and first connection (32.11 → 31.75 ms). Both launch orders favored the change. Boots with saved code won 40 of 61 at 17.20 → 16.95 ms with 77.98 → 77.19 M instructions. Reconnect grouped by server lost 14 at 17.28 → 17.43 ms. Loop, spawn and SHA-256 rose by at most 0.42%. Clock and file improved in every pair.

For `9981065`, readiness won 9 of 11 at 2868.53 → 2835.10 ms in the first job. In the repeat, readiness won 16 of 25 at 2920.93 → 2909.07 ms. First SQL won 17 of 25 at 2952.33 → 2941.94 ms. Loop and clock improved in all seven pairs, by 2.77% and 3.27%. File rose by 0.05% and restore by 0.24%. Reconnect rose 0.23% in the first job and won only 61 of 125 in the second. Keep the same-block restriction, distinct permissions and conflict tests in `pc_access`. Saved code can retain the page key. Each machine has to fill its own host addresses.

For `b840b3a`, 39 of 51 direct builds and 46 of 61 CLI builds were faster. The [repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/52886892001/job/163729166371) won 35 of 51 direct builds at 77.35 → 76.59 ms and 316.62 → 312.39 M instructions. CLI builds won 37 of 61 at 94.31 → 93.20 ms and 344.21 → 340.16 M. Only reuse a private copy after validating the layer. Keep the image identity and execution checks.

For `5725f40`, post-bootstrap won 10 of 11 at 1826.72 → 1766.44 ms. TCP readiness and first SQL each won nine at 2792.60 → 2728.16 ms and 2821.98 → 2756.75 ms. All six workload medians fell. File used slightly more instructions (3248.88 → 3248.92 M). Restored shells took 0.7808 → 0.7827 ms over 800 pairs, with two of four sets faster. Boot with saved code rose from 16.38 to 16.39 ms. Keep the unmapped target and untaken CBZ cases in `fixed_branches` when changing these links.

For `96f677c`, 9 of 11 TCP readiness pairs improved at 2958.03 → 2875.33 ms. First SQL after launch was 2990.28 → 2906.83 ms, first connection 32.25 → 31.76 ms and reconnect 17.28 → 17.09 ms. All six workload medians fell, though SHA-256 won just two pairs. Boots with saved code improved in 39 of 61 pairs, from 18.49 to 18.22 ms and 79.57 to 79.15 M instructions. On failure of the private page check, the patched code uses the shared dispatcher.

For `7d7dc2c`, the first 23 builds improved in 19 pairs. Another 23 in that job improved in 21 pairs, from 82.96 to 79.18 ms and 320.10 to 318.56 M. CLI builds won five of nine. For `5c8ab3f`, both groups of 23 direct builds improved in the [shorter comparison](https://github.com/kazhiramatsu/blood-linux/actions/runs/52882305747/job/163713756363), but CLI builds lost seven of nine at 68.56 → 71.96 ms and 343.00 → 341.41 M. With more pairs, direct builds won 36 of 51 and CLI builds won 42 of 61. Both series verify identical image IDs and the output of the resulting images.

For `c84e84e`, TCP readiness improved in ten of eleven pairs, from 3107.82 to 3042.63 ms. The first query after launch went from 3141.53 to 3075.42 ms. First connection took 33.17 → 32.69 ms and reconnect took 17.84 → 17.58 ms. All six machine medians fell. File instructions rose from 3250.09 to 3254.02 M. The restored shell lost 425 of 800 pairs at 0.9968 → 1.0045 ms, with 1.86 M instructions for both. A [second database comparison](https://github.com/kazhiramatsu/blood-linux/actions/runs/52880495170/job/163707735570) reduced time through cleanup from 3464.73 to 3385.85 ms and instructions from 15915.05 to 15699.11 M.

For `eddd679`, Alpine import won 47 of 51 pairs. First output by itself took 29.53 → 29.68 ms. Import plus first output won 42 of 51 pairs at 60.27 → 59.44 ms. All eleven cold PostgreSQL preparations improved in that run and in an [independent comparison](https://github.com/kazhiramatsu/blood-linux/actions/runs/52870615733). The hashes run concurrently with writing. All workers finish before the archive can be published. Keep the existing check for a failed write while an earlier archive is in use.

For `e3c3ad1`, all eleven unprepared launches improved in the recorded job and in [another run](https://github.com/kazhiramatsu/blood-linux/actions/runs/52877483626/job/163697777606). Warm echo was 203.07 → 201.84 ms in the recorded job and 198.58 → 203.46 ms in the other. A prepared launch skips layer expansion. Preserve both digest checks, layer order and the cumulative limit when changing the reservation or the fallback for a misleading gzip trailer.

For `48041ff`, import improved in all 51 pairs and import plus first output in 43 of 51 at 58.14 → 57.32 ms. The separate initial sum rose from 63.41 to 64.27 ms. The [earlier trial](https://github.com/kazhiramatsu/blood-linux/actions/runs/52878202497/job/163700176307) won 51 and 42 pairs respectively. No consistent effect appeared on builds. Check a blocked manifest path before changing the publication order.

With `cfdbb32` TCP readiness improved in all 11 pairs, with medians of 3601.37 → 3527.88 ms. Reconnect stayed close at 17.82 → 17.87 ms. The private archive check uses the same open file throughout. OCI digests still cover the original bytes.

The jump-table reset improved TCP readiness in eight of eleven pairs in each of two jobs. The [repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/52837328931/job/163561869296) measured 2167.70 → 2140.64 ms to readiness and 2347.34 → 2336.27 ms through cleanup, with 17330.20 → 17273.23 M instructions. Reconnect took 11.27 → 11.35 ms and sort 249.62 → 252.85 ms. Keep those controls in the next trial.

[Build changes from `45c91f6` through `809c233`](https://github.com/kazhiramatsu/blood-linux/actions/runs/52844450140/job/163586063509) reduced the 32 MiB COPY median by 59.68%, from 167.66 to 67.60 ms. Instructions went from 356.05 to 179.42 M. The candidate won 22 of 23 pairs. Two-stage builds in the same job were close at 68.02 → 67.68 ms and 364.45 → 358.56 M, 14 of 23 wins. For the [first five build changes alone](https://github.com/kazhiramatsu/blood-linux/actions/runs/52839802051/job/163570266986), use the builder from `78eccff` with the same baseline and the current profile driver. The COPY suite compares image IDs and reads the entire payload in the guest after timing.

For `738877f` the import control took 33.69 → 33.61 ms. First output after import took 37.70 → 34.85 ms. Import plus first output took 71.42 → 68.21 ms, 278.55 → 278.59 M instructions and 12 wins out of 13. Only the private prepared archive is divided into parts. The OCI layers still require their individual full digests.

For `b59011c` every import improved. First output after import stayed close at 34.01 → 33.98 ms (25 of 51 wins). Import plus first output took 66.61 → 64.64 ms and 278.55 → 278.56 M instructions. The sum improved in 46 of 51 pairs.

For `39e9f49` the single initial direct start took 35.85 → 35.20 ms and 156.70 → 157.20 M instructions. Repeated starts improved in 20 of 21 pairs. Through exit took 36.26 → 32.20 ms. Two-stage builds won eight of nine pairs at 87.42 → 83.43 ms and 357.64 → 329.01 M. Exec took 0.8070 → 0.8194 ms in the short sample. The [1,271-command control](https://github.com/kazhiramatsu/blood-linux/actions/runs/52848461875/job/163599824692) measured 0.7811 → 0.7748 ms with 664 wins, one tie and 606 losses. Batch instructions include startup and fell from 333.91 to 304.34 M.

The first three stack experiments use `jit`. The first and third independently compare one change to their respective controls. The third starts from the two-load variant of the first, so the individual percentages cannot be added. Keep the remapping, read-only, negative-offset and cross-page tests in [cpu/test](cpu/test/test.c).

The [three stack changes together](https://github.com/kazhiramatsu/blood-linux/actions/runs/52849721514/job/163604020334) compare `66eb8cb` with `98237c4`. The database through cleanup took 3947.00 → 3635.72 ms and 17466.55 → 16628.22 M instructions. TCP readiness took 3536.11 → 3373.37 ms and the first SQL response took 3575.09 → 3408.42 ms, each with 10 wins in 11 pairs. First connection improved in all 11 pairs at 38.81 → 34.20 ms. Reconnect improved in 52 of 55 at 18.79 → 17.97 ms. Loop, clock, spawn and sort improved in all seven pairs each. SHA-256 won four of seven. File took 112.45 → 112.47 ms with just one win.

Two follow-ups on `98237c4` did not justify a change. [Using a resident register to start a memory run](https://github.com/kazhiramatsu/blood-linux/actions/runs/52850069279/job/163605204669) took 3593.99 → 3610.04 ms through cleanup (16598.51 → 16553.83 M) and lost five of seven sort pairs. [Reusing the TLB index](https://github.com/kazhiramatsu/blood-linux/actions/runs/52849816627/job/163604340909) took 3477.56 → 3458.54 ms (16580.44 → 16560.98 M), but the median pair ratio was 0.9995 and sort lost six of seven pairs.

For `33b6a6d`, TCP readiness improved in eight of eleven pairs at 3264.87 → 3206.56 ms. Sort won seven of seven at 360.91 → 341.95 ms. File lost six of seven at 111.90 → 112.66 ms. The boundary test checks that the first pair reaches the guest before a fault in the second, then resumes from the second instruction on a new mapping.

For `374adb5` all eleven cold launches improved. The prepared control took 168.94 → 170.09 ms and 1226.93 → 1226.97 M instructions, four wins in fifteen pairs. The [earlier multi-layer version](https://github.com/kazhiramatsu/blood-linux/actions/runs/52852510216/job/163613426500) also improved all eleven cold launches (1029.71 → 991.57 ms) and won eight of fifteen prepared pairs (199.87 → 200.64 ms). Keep the expansion bound and both digest checks before applying the tar.

With the profile driver at `fac3e63`, repeat the two sets of controls separately.

- [`copy`, baseline `45c91f6`](https://github.com/kazhiramatsu/blood-linux/actions/runs/52840721702/job/163573386803) gave 159.42 → 88.43 ms and 356.05 → 235.59 M instructions on 32 MiB, 22 of 23 wins. Two-stage builds were 64.29 → 64.22 ms and 364.32 → 364.92 M, 14 of 23 wins.
- [`preparation`, baseline `87a46fa`](https://github.com/kazhiramatsu/blood-linux/actions/runs/52840717396/job/163573371894) took 1213.23 → 1058.61 ms and 5114.16 → 5116.05 M for unprepared starts. Prepared starts took 223.84 → 204.45 ms and 1257.52 → 1257.53 M. All 11 and 15 pairs improved. In the separate `dbe4c12` trial all 11 unprepared launches improved and the prepared control was flat at 176.88 → 176.75 ms.

The [three-part verification repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/52838888438/job/163567205250) improved all 11 unprepared launches (1043.14 → 1007.40 ms) and all 15 prepared launches (195.08 → 173.46 ms). On [real databases](https://github.com/kazhiramatsu/blood-linux/actions/runs/52838893266/job/163567218160) readiness took 3434.62 → 3391.31 ms, six of eleven wins. The isolated result is clearer. Mapping layers then improved all eleven unprepared launches. Prepared starts stayed near 175 ms. The archive seal is private. A change to part boundaries triggers a rebuild from the original checked layers on the next launch.

With x25, sort and clock improved in both the [first trial](https://github.com/kazhiramatsu/blood-linux/actions/runs/52837308876/job/163561804622) and the repeat. File took 108.71 → 108.97 ms in the repeat. PostgreSQL through cleanup moved in opposite directions (3869.46 → 3894.27 ms and 2403.13 → 2391.33 ms). Use `jit` for this tradeoff.

There are costs to check on the next change. In the import experiment, import itself rose from 22.50 to 32.18 ms while the first launch fell from 50.68 to 34.47 ms. In the boot code experiment, the first launch on a new daemon took 51.01 and 52.27 ms. Keep the first sample visible. The private daemon saves code only up to the first reply from the trusted mount helper. Loaders must forget guards from the previous process, verify the pages and fall back safely when executable mapping fails.

## Experiments to avoid repeating unchanged

- [Passing the exact state slice into the whole CPU loop](https://github.com/kazhiramatsu/blood-linux/actions/runs/52898391685/job/163766947787) gave 1927.93 → 1920.88 ms through cleanup with 15229.62 → 15231.10 M instructions. Clock lost six of seven and first connection lost six of eleven. Bound the individual transfers instead.
- [Clearing page records with three slice fills](https://github.com/kazhiramatsu/blood-linux/actions/runs/52898370315/job/163766875539) lost all seven file pairs at 112.09 → 114.03 ms with 3250.37 → 3250.94 M instructions. Loop, spawn, SHA-256 and both boot modes also lost.
- [Carrying ARM PC-relative addresses through ADD immediates](https://github.com/kazhiramatsu/blood-linux/actions/runs/52898825054/job/163768335948) won only three of eleven readiness pairs even though the two medians were 2979.75 → 2962.06 ms. Through cleanup took 15462.29 → 15466.42 M instructions. First connection and reconnect got slower. Keep the fixed access optimization limited to the preceding ADR or ADRP and to literals.

- [Sharing the existing miss path for ARM BR x17](https://github.com/kazhiramatsu/blood-linux/actions/runs/52896627992/job/163761241328) helped nine of eleven readiness pairs at 1850.92 → 1827.79 ms with 15247.10 → 15215.94 M instructions through cleanup. In the [25-pair repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/52897098962/job/163762751680) readiness won 14 at 2905.65 → 2884.51 ms. The median paired ratio was 0.9993 with the baseline first and 0.9973 in the reverse order. Reconnect won 17 of 25 servers, but first boot lost 20 of 31 at 23.40 → 23.84 ms and 106.31 → 106.34 M. Saved boot lost 41 of 61. File and restored shell also lost. Keep the indirect branch tests. Try delaying specialization until a branch is used repeatedly.
- [Treating unaligned ARM loads as short runs](https://github.com/kazhiramatsu/blood-linux/actions/runs/52896871284/job/163762020702) instead of switching to an indexed lookup slowed loop and clock in every pair. Loop took 372.63 → 376.16 ms with 17526.09 → 17549.02 M instructions. Database through cleanup lost six pairs at 1895.12 → 1897.65 ms with 15217.62 → 15250.89 M.

- [Combining the ARM x16 and x17 spills before a linkage branch](https://github.com/kazhiramatsu/blood-linux/actions/runs/52895426303/job/163757317244) helped both connection medians and TCP readiness. Spawn lost six of seven pairs, 34.64 → 35.66 ms and 782.32 → 784.29 M instructions. Clock, file, sort and both boot modes also slowed.

- [Folding every ARM displacement into a run](https://github.com/kazhiramatsu/blood-linux/actions/runs/52894367880/job/163753852717) helped loop, clock and sort. Spawn lost all seven pairs at 33.36 → 33.89 ms with 782.20 → 781.76 M instructions. File and SHA-256 also lost. Reconnect took 17.10 → 17.34 ms. [Restricting this to aligned ranges up to 256 bytes](https://github.com/kazhiramatsu/blood-linux/actions/runs/52896342785/job/163760308342) helped all seven loop and sort pairs but lost eight of eleven readiness pairs, 2879.02 → 2918.96 ms. Through cleanup the counts were 15448.46 → 15439.19 M.
- A predicted BR x17 destination helped [nine of eleven ARM starts](https://github.com/kazhiramatsu/blood-linux/actions/runs/52893515047/job/163751030805) to TCP readiness, 1767.84 → 1743.08 ms. The [25-pair repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/52894770952/job/163755171285) won eleven readiness pairs and lost fourteen. Time through cleanup rose from 3060.35 to 3165.04 ms while instructions fell from 15440.63 to 15436.59 M. First SQL, first login, reconnect and file also lost. Keep the test that changes the branch address, removes a page, replaces code, passes a tagged address and checks the exception on unaligned destinations.

- [Predicting all ARM RET x30 targets](https://github.com/kazhiramatsu/blood-linux/actions/runs/52893816639/job/163752044993) helped spawn by 4.56% and TCP readiness by 1.31%. Loop, clock, file, sort and SHA-256 medians rose. Clock lost seven of seven, 188.35 → 191.29 ms and 5965.25 → 5996.71 M instructions. Distinguish a stable linkage stub from a return shared by many callers.
- [Increasing the number of fixed ARM pages to 256](https://github.com/kazhiramatsu/blood-linux/actions/runs/52893986020/job/163752606011) lowered database instructions from 15459.71 to 15277.31 M but raised time through cleanup from 3148.59 to 3163.75 ms. All six workload medians rose. Loop and clock lost every pair.

- [An ARM WebAssembly optimization pass](https://github.com/kazhiramatsu/blood-linux/actions/runs/52892054078/job/163746191524) before kernel translation lost all 42 interpreter pairs. Loop took 4576.22 → 4798.16 ms and 69318.92 → 69222.45 M instructions. Saved boot took 9.82 → 10.72 ms. The experiment preserved the original CPU setup function for the harness to recognize its memory clearing.
- [Extending ARM fixed mappings to whole runs](https://github.com/kazhiramatsu/blood-linux/actions/runs/52892851168/job/163748826075) helped loop and clock but lost all seven sort pairs. PostgreSQL through cleanup was nearly unchanged at 1911.42 → 1909.86 ms and 15237.47 → 15235.65 M instructions. Both connection medians and restored shells were slower.
- [Forwarding a spilled integer between adjacent ARM instructions](https://github.com/kazhiramatsu/blood-linux/actions/runs/52893109870/job/163749672286) helped spawn and file but lost six loop pairs at 534.01 → 537.75 ms and 17535.53 → 17542.22 M instructions. TCP readiness won four of eleven.
- [Reversing the x86-64 branch on a verified page](https://github.com/kazhiramatsu/blood-linux/actions/runs/52890980823/job/163742759703) lost all seven SHA-256 pairs at 98.77 → 100.55 ms and 6626.58 → 6625.95 M instructions. A [separate fallback jump](https://github.com/kazhiramatsu/blood-linux/actions/runs/52891589256/job/163744749679) lost nine of eleven TCP readiness pairs. Post-bootstrap took 1430.47 → 1443.16 ms.

- ARM indexed access checks still need the high bits of the page number. [Removing the mix](https://github.com/kazhiramatsu/blood-linux/actions/runs/52891323507/job/163743753498) slowed loop by 10.62% at 17967.93 → 19360.06 M instructions and clock by 10.23%. [Shifting by 16](https://github.com/kazhiramatsu/blood-linux/actions/runs/52891978767/job/163745940310) saved 1.72% on TCP readiness, but loop rose from 558.09 to 654.70 ms and 18092.59 to 20347.26 M instructions.
- [Switching an ARM slot to indexed lookup after 256 changes](https://github.com/kazhiramatsu/blood-linux/actions/runs/52890835698/job/163742156373) lost all 11 databases through cleanup at 3021.31 → 3141.29 ms and 15504.19 → 15734.11 M. [Waiting for 16384](https://github.com/kazhiramatsu/blood-linux/actions/runs/52891475215/job/163744257405) lost every post-bootstrap pair. Keep 4096.
- A [TLB base in x13](https://github.com/kazhiramatsu/blood-linux/actions/runs/52889961568/job/163739301433) lost six spawn pairs. [Using x12](https://github.com/kazhiramatsu/blood-linux/actions/runs/52890697151/job/163741697788) reduced TCP readiness from 3029.66 to 2988.52 ms, but reconnect, file, both boots and restore slowed down.
- [Extending fixed-page checks to immediate ADD and SUB](https://github.com/kazhiramatsu/blood-linux/actions/runs/52892209868/job/163746703857) slowed all six workloads. [Checking up to four keys](https://github.com/kazhiramatsu/blood-linux/actions/runs/52892255294/job/163746855555) helped both connections, but file rose 1.68% and restore 2.56%.

- [Computing the ARM jump bucket in two instructions](https://github.com/kazhiramatsu/blood-linux/actions/runs/52886789579/job/163728841647) helped loop, clock, spawn and sort in seven pairs each. In the [repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/52889170438/job/163736696095), TCP readiness lost seven of eleven at 2986.08 → 3078.95 ms despite fewer instructions through cleanup (15527.34 → 15444.86 M). Spawn also lost 7.08%. Keep the existing bucket calculation.
- [A dedicated ARM table for fixed pages](https://github.com/kazhiramatsu/blood-linux/actions/runs/52888836523/job/163735599294) reduced TCP readiness from 2961.00 to 2853.80 ms. The [repeat with conflicting page keys and saved literals](https://github.com/kazhiramatsu/blood-linux/actions/runs/52889798681/job/163738762599) lost seven of eleven at 2899.41 → 2902.87 ms, with 15488.89 → 15477.56 M through cleanup. Reconnect slowed in both trials. [Sharing the direct byte cache](https://github.com/kazhiramatsu/blood-linux/actions/runs/52887513818/job/163731225743) lost all loop, clock and sort pairs.
- [Reading two constants on an ARM translation fault](https://github.com/kazhiramatsu/blood-linux/actions/runs/52890166963/job/163739995608) shortened the code, but only six of eleven cleanup pairs improved (3112.71 → 3100.53 ms and 15480.12 → 15477.48 M). Clock, spawn, sort, SHA-256 and boot with saved code lost time.

- [Retaining unrelated stack translations on small flushes](https://github.com/kazhiramatsu/blood-linux/actions/runs/52884697003/job/163721778909) lost six of seven on both clock and spawn. The database through cleanup took 3211.02 → 3217.64 ms and 15677.72 → 15682.19 M instructions.
- [Invalidating only matching TLB tags](https://github.com/kazhiramatsu/blood-linux/actions/runs/52885972278/job/163726095164) helped all seven spawn trials at 36.03 → 33.82 ms and 783.83 → 782.57 M. Loop, file, sort, SHA-256, TCP readiness and the restored shell slowed. Retest only with a cheaper check for both read and write permissions.
- An [integer interpreter with cached decoding](https://github.com/kazhiramatsu/blood-linux/actions/runs/52883501363/job/163717719455) passed 26,087 register and 42,769 memory cases. The one-pair pilot lost time and instructions on all six workloads. File took 819.89 → 1666.59 ms and 11229.71 → 25049.92 M. Keep the same guest interpreter on both sides of the KPI to measure the converter and V8.
- Saving translations for the entire guest session made [PostgreSQL through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52818858166/job/163499149305) slower, 4003 → 4421 ms and 23933 → 24416 M instructions. The retained cache stops before the user command.
- [Small mappings](https://github.com/kazhiramatsu/blood-linux/actions/runs/52820971998/job/163506343863) took 3858 → 4444 ms to TCP readiness and 16890 → 16964 M instructions through cleanup.
- [Twice as many jump entries](https://github.com/kazhiramatsu/blood-linux/actions/runs/52822278465/job/163510760660) gave 3884.05 → 3880.62 ms to TCP readiness and 16870.18 → 16847.06 M instructions through cleanup. A new connection took 38.58 → 38.98 ms. This did not justify the extra table space.
- [Masking all 16-byte accesses](https://github.com/kazhiramatsu/blood-linux/actions/runs/52822304510/job/163510846836) took 3780.01 → 3780.02 ms to TCP readiness, 16831.15 → 16814.57 M instructions through cleanup. Alpine starts took 40.94 → 41.31 ms and 157.01 → 158.06 M instructions.
- [Precomputing the x86-64 jump address](https://github.com/kazhiramatsu/blood-linux/actions/runs/52824179865/job/163517224597) reduced loop instructions from 23705 to 23272 M while increasing time from 510.76 to 524.25 ms. Spawn took 19.74 → 20.07 ms and 886.68 → 890 M instructions.
- [Reserving x14 for the ARM TLB base](https://github.com/kazhiramatsu/blood-linux/actions/runs/52828386173/job/163531518310) helped loop, clock and sort but cost more on PostgreSQL. Through cleanup took 3843.76 → 3969.06 ms, despite 17161.17 → 16898.54 M instructions. TCP readiness took 3637.41 → 3757.97 ms.
- [Grouping snapshot mappings across 512 pages](https://github.com/kazhiramatsu/blood-linux/actions/runs/52827748306/job/163529340228) helped only two of four sets. Overall 0.8545 → 0.8484 ms, instruction ratio 1.0013. Check the per-set shell ratio as well as the median.
- [Writing only significant digits of newc headers](https://github.com/kazhiramatsu/blood-linux/actions/runs/52828239770/job/163531018536) gave 67.87 → 68.19 ms and 278.77 → 278.73 M instructions for 51 imports with first starts.
- [Skipping two TLB probes](https://github.com/kazhiramatsu/blood-linux/actions/runs/52834890031/job/163553611677) gave 3578.44 → 3498.97 ms to readiness but a median paired ratio of 0.996. Five of six machine workloads slowed down. Reconnect took 17.45 → 17.64 ms. Count individual wins alongside both median ratios.
- [Changing the x86-64 shift to a rotate](https://github.com/kazhiramatsu/blood-linux/actions/runs/52830233160/job/163547991711) reduced loop instructions from 23396.9 to 23301.7 M but took 514.55 → 519.46 ms. Sort improved, 298.00 → 289.71 ms and 17586.76 → 17308.67 M instructions.
- [Thin LTO on the translated kernel](https://github.com/kazhiramatsu/blood-linux/actions/runs/52832715798/job/163546217377) lost all six interpreter cases. [Optimization level 2](https://github.com/kazhiramatsu/blood-linux/actions/runs/52834921594/job/163553711174) lost five. Profile the generated interpreter before making another global compiler change.
- Clearing a saturated TLB in memory order improved readiness, but slowed spawn twice. [First trial](https://github.com/kazhiramatsu/blood-linux/actions/runs/52837538160/job/163562562867) measured 3469.51 → 3394.51 ms to readiness and 37.09 → 38.16 ms for spawn at 801.13 → 800.08 M instructions. [Repeat after the jump-table change](https://github.com/kazhiramatsu/blood-linux/actions/runs/52838249122/job/163564960328) measured 3464.59 → 3437.46 ms to readiness and 37.38 → 38.50 ms for spawn at 803.84 → 803.14 M instructions. Five of six machine workloads slowed in the repeat.
- [Leaving the guard table empty at save time](https://github.com/kazhiramatsu/blood-linux/actions/runs/52840222511/job/163571690945) gave 0.9395 → 0.9444 ms over 800 shell restores with instruction ratio 0.9998. Keep clearing guards in the loader.
- [Cloning a COPY destination only on demand](https://github.com/kazhiramatsu/blood-linux/actions/runs/52839315029/job/163568623617) reduced instructions (235.59 → 234.53 M) but gave 101.73 → 102.11 ms for 32 MiB. Only 7 of 23 small builds improved.
- [Compiling the kernel for size](https://github.com/kazhiramatsu/blood-linux/actions/runs/52841026089/job/163574430945) lost all 42 interpreter pairs. Clock took 1693.10 → 1946.50 ms and 19730.40 → 20490.37 M instructions. File was the closest at 819.80 → 839.98 ms and 11229.41 → 11721.40 M.
- [Swapping x5 and x21 on x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52839909364/job/163574572286) looked promising on a host without counters. The repeat lost loop (515.43 → 525.61 ms and 23467.43 → 23635.32 M) and clock (175.33 → 179.80 ms and 7686.02 → 7744.90 M). Sort took 297.68 → 296.95 ms.
- [Clearing the page index with fill](https://github.com/kazhiramatsu/blood-linux/actions/runs/52840253375/job/163571792703) gave 3659.03 → 3657.22 ms through cleanup and 17511.14 → 17480.08 M with a readiness paired ratio of 1.0002. [Loading two dispatch fields together](https://github.com/kazhiramatsu/blood-linux/actions/runs/52840465230/job/163572525407) cost more through cleanup (3748.91 → 3777.20 ms and 17480.37 → 17483.68 M).
- [Removing two indexed checks at aligned stack offsets](https://github.com/kazhiramatsu/blood-linux/actions/runs/52842416726/job/163579151335) gave 3536.07 → 3536.14 ms and 17467.81 → 17404.03 M through cleanup. Sort lost at 357.21 → 362.33 ms and 14023.91 → 14130.97 M.
- [One guest umount command](https://github.com/kazhiramatsu/blood-linux/actions/runs/52842322625/job/163578837411) reduced the two-stage build from 364.34 to 360.64 M instructions, but both time medians were 65.37 ms.
- [Sharing a budget across forward conditional branches](https://github.com/kazhiramatsu/blood-linux/actions/runs/52842679693/job/163580037960) reduced instructions on several workloads but lost all six time medians. SHA-256 took 88.61 → 93.51 ms and 4362.75 → 4499.04 M. Readiness improved in just 4 of 11 pairs.
- [Holding the guest address and retry site in registers on a slot miss](https://github.com/kazhiramatsu/blood-linux/actions/runs/52843732504/job/163583645753) gave 3729.06 → 3720.36 ms and 17487.92 → 17401.64 M through cleanup. Readiness took 3406.82 → 3461.65 ms and reconnect took 16.83 → 17.17 ms. Spawn lost six of seven pairs.
- [Doubling the initialized slot pairs on restore](https://github.com/kazhiramatsu/blood-linux/actions/runs/52845694153/job/163590308734) reduced instructions over 60 restores from 1.89 to 1.85 M. Time over 800 restores went from 1.0111 to 1.0136 ms. Keep the simple loop.
- [Four parallel archive checks](https://github.com/kazhiramatsu/blood-linux/actions/runs/52851995071/job/163611689893) won all 11 unprepared launches (1025.96 → 1008.45 ms, 5087.94 M instructions for both) but lost all 15 prepared launches (197.12 → 219.97 ms, 1227.00 → 1226.92 M). The original blobs also need a CPU during a prepared launch.
- [Sharing the ARM stack cache with x29](https://github.com/kazhiramatsu/blood-linux/actions/runs/52851886828/job/163611316023) lost all loop and clock pairs. Cleanup took 3345.17 → 3374.37 ms and 16327.18 → 16331.14 M. [Computing the TLB base before the hash](https://github.com/kazhiramatsu/blood-linux/actions/runs/52852862426/job/163614634251) lost six of seven loop pairs, with no gain at readiness. Cleanup took 3461.65 → 3478.40 ms and 16335.20 → 16329.06 M.
- [Building the kernel for the native ARM CPU](https://github.com/kazhiramatsu/blood-linux/actions/runs/52852364101/job/163612933772) lost all seven interpreter pairs for loop and sort. Loop took 5814.10 → 5857.80 ms and 69319.80 → 70148.18 M instructions. File and SHA-256 won all seven. A native build would also prevent sharing a library across CPU models.
- Computing the ARM jump-table base independently looked useful [the first time](https://github.com/kazhiramatsu/blood-linux/actions/runs/52852912568/job/163614807749). Through cleanup took 3363.57 → 3262.37 ms, 16345.48 → 16303.45 M instructions. Reconnect rose by 1.43%. A [repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/52853662870/job/163617346037) took 3459.91 → 3461.02 ms, 16331.00 → 16320.63 M. Loop lost all seven pairs at 592.75 → 595.60 ms and spawn lost five at 36.85 → 37.60 ms.
- [Moving ARM cache fills into the shared miss handler](https://github.com/kazhiramatsu/blood-linux/actions/runs/52855365643/job/163623128834) sent frequent page changes through a longer path. Loop took 584.71 → 677.69 ms, 18915.74 → 21032.96 M. Clock, sort and spawn also lost. TCP readiness lost ten of eleven at 3044.43 → 3084.79 ms. Keep the primary page lookup close to the instruction.
- [Compiling the translated kernel with an ARM shell training profile](https://github.com/kazhiramatsu/blood-linux/actions/runs/52863603260/job/163651077539) increased interpreted loop time from 4590.99 to 4725.62 ms and instructions from 69318.91 to 70242.40 M. Loop, clock, file, sort and SHA-256 each lost all seven pairs.
- A separate integer interpreter that handed individual unsupported instructions to the kernel lost all 42 workload pairs on both [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52873389110/job/163684156279) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52873384777/job/163684142261). On ARM, loop went from 5806.16 to 6365.88 ms and 69320.09 to 76439.32 M instructions. [Caching decoded fields](https://github.com/kazhiramatsu/blood-linux/actions/runs/52876720928/job/163695240411) still lost all six in a one-pair screen. Keep testing guest budgets, handoffs, cross-page accesses and memory permissions against the processor if revisiting this.
- [Checking repeated ARM branch targets in a second table](https://github.com/kazhiramatsu/blood-linux/actions/runs/52874776725/job/163688779172) improved TCP readiness in seven of eleven pairs, from 3128.81 to 3043.24 ms. Through cleanup took 3372.98 → 3281.39 ms with 15921.89 → 15919.81 M instructions. Spawn lost seven of seven, 35.90 → 38.55 ms and 791.32 → 798.42 M. Check the cost of invalidation on each address-space change.
- [Halving the ARM jump table](https://github.com/kazhiramatsu/blood-linux/actions/runs/52877996666/job/163699484057) saved 1.48% on restored shells but lost all seven clock pairs. Database cleanup went from 2109.66 to 2144.02 ms and 15667.89 to 15855.52 M instructions. [Halving the TLB](https://github.com/kazhiramatsu/blood-linux/actions/runs/52879321643/job/163703879492) won 398 of 800 restores and lost eight of eleven readiness checks, 3127.15 → 3229.65 ms. Cleanup rose from 15920.24 to 16023.87 M instructions. Keep both tables at their original sizes.
- [Keeping block bodies separate from longer exits](https://github.com/kazhiramatsu/blood-linux/actions/runs/52879672039/job/163705034154) lost eight of eleven readiness pairs. Through cleanup took 3314.93 → 3369.17 ms with 15888.44 → 15933.38 M instructions. The experiment switched layouts after 2 MiB of generated code.
- An [extra 1 KiB cache for 32-bit indexed reads](https://github.com/kazhiramatsu/blood-linux/actions/runs/52879204527/job/163703487372) helped seven of eleven readiness pairs (3175.08 → 3115.25 ms) but loop took 580.73 → 587.84 ms and 18681.39 → 18848.65 M instructions. [Sharing slots with byte reads](https://github.com/kazhiramatsu/blood-linux/actions/runs/52879844509/job/163705598938) lost all seven loop pairs. Check the loss on frequently changing pages before widening this cache.
- [Patching the first call to a previously unseen page](https://github.com/kazhiramatsu/blood-linux/actions/runs/52882601984/job/163714745750) helped loop, clock and sort. TCP readiness improved from 2959.69 to 2891.63 ms. Time through cleanup went from 3189.35 to 3143.03 ms and instructions from 15686.36 to 15546.52 M. Saved code lost 56 of 61 boots at 17.60 → 18.60 ms and 78.70 → 79.32 M. File lost every pair. Spawn and reconnect medians rose too.

## ARM memory checks

To check revalidation work, a [temporary ARM counter build](https://github.com/kazhiramatsu/blood-linux/actions/runs/52898688054/job/163767895410) sampled every 1024 calls into the guest CPU during three `initdb` trials. The final samples covered 256000, 256000 and 257024 calls. The guest saw 134757, 134788 and 135343 batches of mapping changes. Of 144122, 144149 and 144866 flushes, only 1075, 1106 and 1099 needed a full reset of the TLB. A final sample can omit the last 1023 calls. Use the uninstrumented pairs to measure optimizations.

The [load and store translator](cpu/guest/block.blood) can remember a checked guest page and its displacement directly. The first experiment used the low bits of the instruction address mixed with its page number. Read and write entries were separate. Each experiment below used the `jit` suite, with 11 servers and seven pairs for each other workload. Check remapping, permission changes, zero addresses, crossings and reuse of saved code before adopting a layout.

| Trial | Through cleanup (ms) | Million user instructions | Other effects |
|---|---:|---:|---|
| [8 KiB](https://github.com/kazhiramatsu/blood-linux/actions/runs/52853580977/job/163617066475) | 3258.18 → 3219.43 | 16304.22 → 15982.17 | Loop, clock, sort and SHA-256 won every pair. Spawn lost every pair at 35.66 → 36.85 ms and 791.72 → 807.09 M. File and reconnect also slowed. |
| [2 KiB](https://github.com/kazhiramatsu/blood-linux/actions/runs/52854291560/job/163619456789) | 3367.12 → 3304.27 | 16332.05 → 15949.05 | TCP readiness won ten at 3117.06 → 3041.87 ms. Sort and SHA-256 won every pair. Clock lost every pair and spawn and file also slowed. |
| [4 KiB](https://github.com/kazhiramatsu/blood-linux/actions/runs/52856032426/job/163625396414) | 2071.33 → 2049.76 | 16100.35 → 15721.29 | TCP readiness won ten at 1895.65 → 1871.72 ms. Clock and spawn lost every pair. First connection and reconnect medians rose by less than one percent. |
| [Cyclic assignment](https://github.com/kazhiramatsu/blood-linux/actions/runs/52856824242/job/163628111080) | 3543.75 → 3519.06 | 16351.11 → 16018.73 | Loop, clock and spawn lost all seven pairs. Loop went from 589.04 to 604.17 ms. |
| [8 KiB with separate tags](https://github.com/kazhiramatsu/blood-linux/actions/runs/52856853518/job/163628212363) | 3367.53 → 3416.33 | 16334.85 → 15977.22 | TCP readiness lost eight pairs and spawn rose 2.72%. |
| [2 KiB for longer ranges alone](https://github.com/kazhiramatsu/blood-linux/actions/runs/52857580491/job/163630675142) | 3350.63 → 3360.86 | 16329.19 → 16352.21 | Five workloads slowed. First psql rose 3.90% and reconnect rose 2.67%. |
| [2 KiB for bytes outside runs](https://github.com/kazhiramatsu/blood-linux/actions/runs/52858358546/job/163633282231) | 3493.37 → 3378.23 | 16334.61 → 15949.53 | First SQL went from 3270.37 to 3154.08 ms. Reconnect won 41 of 55. Mount and SHA-256 slowed. |
| [2 KiB for all eligible bytes](https://github.com/kazhiramatsu/blood-linux/actions/runs/52859800712/job/163638116991) | 3455.20 → 3296.98 | 16318.86 → 15881.81 | Adopted in `0dc1f3e`. First SQL won nine at 3238.82 → 3081.79 ms. Loop and sort won all seven. Clock, spawn and SHA-256 rose by at most 0.39%. First psql rose 32.65 → 32.95 ms. |

A single byte cannot cross a page. The current implementation checks an inverted page number while reading the host displacement. A zeroed entry cannot match a guest address. The direct entries are private copies of translations, so every change of mapping clears them. In [the ARM test](https://github.com/kazhiramatsu/blood-linux/actions/runs/52860604359/job/163640855567), all 4,317 access checks and 1,290 program comparisons passed. Keep the remap, last-byte and saved-page-zero tests when changing this path.

## x86-64 translated code

An [x86-64 comparison with counters](https://github.com/kazhiramatsu/blood-linux/actions/runs/52897131133/job/163768518822) of `792ef9b` and `9981065` won all eleven pairs through database cleanup at 2822.66 → 2671.44 ms and 19883.65 → 19573.94 M instructions. All six workload medians improved, though SHA-256 won only three pairs. First SQL took 2647.78 → 2499.60 ms. This measures the full set of changes between those revisions. The default x86-64 job at `9981065` had no counters.

Bounding register transfers in `8bec518` reduced instructions across all six x86-64 workloads in [the first comparison](https://github.com/kazhiramatsu/blood-linux/actions/runs/52897961037/job/163766390389) and [the repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/52898865368/job/163768465659). The first job lost six of eleven database cleanup pairs and reconnect took 12.68 → 12.91 ms. The repeat won 14 of 25 through cleanup at 2669.69 → 2666.65 ms and 19548.24 → 19442.03 M. Reconnect grouped by server won 17 of 25. Clock, spawn and file each won six of seven. Loop, sort, SHA-256 and first boot had slower medians.

A table of [64 fixed mappings on x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52893587078/job/163751274499) helped loop, clock, spawn and sort. File lost all seven pairs at 123.39 → 123.56 ms and 4662.49 → 4666.33 M instructions. SHA-256 rose 1.46%. A trial with [16 mappings](https://github.com/kazhiramatsu/blood-linux/actions/runs/52894551080/job/163754447575) won ten of eleven readiness pairs, 2458.43 → 2429.34 ms. Through cleanup went from 19558.74 to 19553.27 M instructions. Spawn, file, sort, SHA-256, both boot modes and both connections were slower. The fixed mapping shortcut remains specific to ARM.

[Five repeats on Linux x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52845019829/job/163587981786) used software CPU-clock sampling. Loads accounted for 72.26% of samples inside translated user code for file, 18.64% for loop, 18.32% for clock and 16.46% for SHA-256. This excludes time in the kernel and translator. Use the `jit` suite on `ubuntu-24.04` to check changes to [memory operands](cpu/guest/x64_block.blood) against all six workloads and PostgreSQL.

[Keeping the host page and byte offset separate](https://github.com/kazhiramatsu/blood-linux/actions/runs/52845410206/job/163593195688) sped up file in seven pairs (140.09 → 131.49 ms, 4665.96 → 4664.09 M), but lost loop in seven pairs (523.64 → 538.60 ms, 23572.33 → 23518.16 M) and database cleanup in nine of eleven. Avoid this form without more evidence.

| Change | Comparison | Median ms | Million user instructions |
|---|---|---:|---:|
| `0ad4426` Use the guest address and host offset as x86 memory operands | [7 file runs](https://github.com/kazhiramatsu/blood-linux/actions/runs/52850156309/job/163605497706) | 140.81 → 123.62 | 4670.36 → 4664.62 |
| `d6aff12` Cache aligned stack pages by permission | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52850178239/job/163605573260) | 3237.72 → 2966.66 | 20842.79 → 20113.69 |
| `579a201` Check wider stack intervals while retaining the aligned case | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52852748991/job/163614231934) | 2912.46 → 2843.01 | 20116.23 → 20001.93 |
| `0779268` Use the original base across safe pairs and vector transfers | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52853669221/job/163618234963) | 2902.39 → 2887.07 | 19994.10 → 19857.82 |
| `3acce3b` Branch to code on a previously checked page | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52881791139/job/163716622811) | 2863.34 → 2752.95 | 19884.34 → 19713.99 |
| `693dc77` Install that page check after the first successful lookup | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52889634873/job/163738226499) | 2774.51 → 2688.43 | 19727.88 → 19542.85 |

For `3acce3b`, readiness won all 11 at 2661.45 → 2556.03 ms. File lost six of seven at 123.53 → 124.21 ms and 4667.09 → 4668.54 M instructions. [Rechecking with the newer branch tests](https://github.com/kazhiramatsu/blood-linux/actions/runs/52887612162/job/163731554392) gave 10 of 11 wins at 3740.53 → 3645.01 ms and a 0.30% loss on file. The repeat had no hardware counters.

For `693dc77`, readiness won all 11 at 2571.44 → 2491.04 ms and reconnect won 45 of 55 at 12.55 → 12.21 ms. A [repeat with 32 high return addresses](https://github.com/kazhiramatsu/blood-linux/actions/runs/52890322149/job/163740508503) gave 2532.82 → 2465.76 ms at readiness and 2727.84 → 2664.20 ms through cleanup at 19723.70 → 19556.67 M. All six workloads improved in each trial. Boot with saved code took 16.97 → 17.08 ms and 89.10 → 88.66 M. Reserve space for an entire 64-bit PC and for the wide writes in `x64.bytes` at the end of a patched branch.

The [combined offset and aligned stack run](https://github.com/kazhiramatsu/blood-linux/actions/runs/52851488669/job/163613499897) compared the x86 code at `98237c4` with the first two changes. File improved from 140.67 to 123.86 ms, loop from 517.05 to 496.07 and clock from 179.04 to 166.78, seven wins each. Sort won six pairs. Spawn lost five at 19.77 → 19.95 ms and SHA-256 won just three at 99.78 → 99.72 ms. TCP readiness took 3013.47 → 2729.42 ms and first SQL took 3039.38 → 2753.37 ms. Both improved in all eleven pairs. Through cleanup took 3226.46 → 2932.65 ms and 20607.53 → 20121.89 M instructions.

For `579a201`, sort and spawn won all seven pairs. Loop and SHA-256 medians each rose by 0.46%. TCP readiness won nine of eleven and reconnect won 44 of 55. [Checking both ends even on small aligned accesses](https://github.com/kazhiramatsu/blood-linux/actions/runs/52851692530/job/163610661964) improved cleanup in all 11 pairs (2992.62 → 2923.71 ms, 20104.64 → 19991.81 M), but loop and clock each lost six of seven.

For `0779268`, TCP readiness won seven of eleven, reconnect won 35 of 55 and sort won all seven. File, spawn and SHA-256 also improved. Loop took 499.10 → 499.11 ms and clock took 166.40 → 166.63 ms. An [earlier trial](https://github.com/kazhiramatsu/blood-linux/actions/runs/52851207769/job/163612045084) also improved TCP readiness in seven of eleven and reduced the instruction count through cleanup from 20853.94 to 20756.67 M.

- [A shared miss handler for direct entries](https://github.com/kazhiramatsu/blood-linux/actions/runs/52855881398/job/163627451700) reduced SHA-256 time. File went from 124.10 to 180.70 ms and 4665.53 to 5784.93 M instructions. All eleven databases slowed through cleanup, from 2862.90 to 3036.06 ms and 19877.46 to 20539.50 M.
- [Folding the indexed TLB address into the operand](https://github.com/kazhiramatsu/blood-linux/actions/runs/52857704527/job/163636243498) helped sort in all seven pairs. TCP readiness lost eight of eleven. Through cleanup took 2816.06 → 2818.69 ms even with 19863.08 → 19664.94 M instructions.
- [Adding the base to the host displacement for indexed loads](https://github.com/kazhiramatsu/blood-linux/actions/runs/52879727663/job/163705343293) improved file on x86-64 from 123.42 to 114.43 ms despite a rise from 4667.74 to 4763.85 M instructions. Clock, sort and SHA-256 were slower. Keep the full address for permission checks. Isolate unscaled reads before trying a different arrangement of the two additions.

## Boot and restore experiments

The `boots` diagnostic timestamps machine setup, RAM, the archive, the first guest call and the first complete shell reply. It totals time in the guest processor calls and counts exits back to the kernel, listing reasons that account for at least 1% of exits or of the gaps following them. It reports only aggregates. The trace adds clock reads. Use the preceding uninstrumented pairs for speed and subtract timestamps within a boot before taking medians. The medians need not add up.

- On [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52897335170/job/163763516601) with saved translations the median from closing the archive to entering the guest was 3206 µs. Translator entry to the shell reply took 6464.9 µs with 4088.2 µs inside guest calls and 2362.4 µs outside. Faults (event 2) accounted for 35,853 of 71,261 exits in 21 boots.
- On [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52897377951/job/163763652154) those medians were 5213, 11974.0, 7353.8 and 4620.2 µs. Faults accounted for 36,500 of 72,640 exits. Count and duration answer different questions. Keep the same shell startup and guest page permissions.
- In a [separate arm64 trace](https://github.com/kazhiramatsu/blood-linux/actions/runs/52898084378/job/163765946516) with saved translations the gaps after 36,170 faults averaged 541.9 µs per boot in total. The 852 calls to `execve` accounted for 561.5 µs per boot and 769 calls to `exit_group` for 315.0 µs. These are sums over 21 boots divided by 21. A gap ends on the next guest entry or the shell reply. It can include scheduling, host I/O and work for another process. Never attribute it exclusively to one system call. Check translation reuse across program changes before optimizing the fault handler.

[Preparing writable guest RAM on a second thread](https://github.com/kazhiramatsu/blood-linux/actions/runs/52892380068/job/163747269303) lost 674 of 800 arm64 restores. The median rose from 0.4869 to 0.5481 ms with 1.94 M user instructions on each side. Starting a thread for those 70 pages is too costly here.

For a boot experiment use `boots` and check the shell answer in both modes. For snapshot changes include all four batches from `snapshots`. The latter also measures the native shell on that runner. Avoid drawing conclusions about boot time from a restore.

The shared memory writer for [live captures](#how-long-the-source-pauses) also prepares ordinary shell snapshots. These controls compared `1aaefda` → `46dc98f`. Each row has four independent batches of 200 first answers per revision and 60 separate counter trials when available. Columns 1 to 4 give the ratio to native `sh` in the same batch. The last column counts individual paired times. The results show no consistent change in shell startup. The normal KPI job measures a separate set of launches and may still miss the 2.50 goal.

| Job | 1 | 2 | 3 | 4 | Median ms | Instruction ratio | Faster / tied / slower |
|---|---:|---:|---:|---:|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096352104/job/164419110574) | 2.398 → 2.472 | 2.455 → 2.449 | 2.470 → 2.483 | 2.461 → 2.457 | 0.8151 → 0.8259 | 1.0002 | 350 / 1 / 449 |
| [arm64 repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096352104/job/164421039110) | 2.463 → 2.468 | 2.456 → 2.406 | 2.421 → 2.417 | 2.475 → 2.443 | 0.8200 → 0.8126 | 1.0013 | 416 / 1 / 383 |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096356541/job/164419124688) | 2.230 → 2.235 | 2.216 → 2.119 | 2.151 → 2.169 | 2.215 → 2.164 | 1.2647 → 1.2538 | unavailable | 457 / 0 / 343 |
| [x86-64 repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096356541/job/164421034548) | 2.134 → 2.196 | 2.131 → 2.119 | 2.020 → 2.077 | 2.142 → 2.119 | 1.3200 → 1.3315 | unavailable | 344 / 0 / 456 |
| [x86-64 with counters](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096356541/job/164421864440) | 1.818 → 1.901 | 1.918 → 1.830 | 1.842 → 1.908 | 1.919 → 1.828 | 0.7178 → 0.7176 | 1.0004 | 413 / 0 / 387 |

The extra Linux timings are diagnostic. Each interval is computed within one process before taking medians. `program` to `head` checks the snapshot and its devices. `head` to `ram` maps guest RAM and stacks. `ram` to `cpu` prepares the translator regions. `cpu` to `code` loads saved translations. `code` to `private` prepares writable pages. `private` to `mapped` initializes the translator. `mapped` to `guest` resumes kernel work until the first guest program runs. A terminal echo may precede it. Keep the uninstrumented first answer as the comparison. In the [first check](https://github.com/kazhiramatsu/blood-linux/actions/runs/52887968030/job/163732737426), preparing pages took 178 µs and resuming to the guest took 155 µs.

- [Fifty instrumented arm64 restores](https://github.com/kazhiramatsu/blood-linux/actions/runs/52886539866/job/163728018441) spent a median 110 µs preparing writable pages. The training pass selected 129 pages in 76 spans before the first answer. Guest RAM accounted for 70 pages in 51 spans and translator state for 32 pages in five. Mapping RAM took 20 µs and mapping saved translations took 7 µs. These are individual stage medians. Use `snapshots` without instrumentation to verify the effect on the first answer.
- [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52859582700/job/163637383830) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52859896869/job/163638438631) each reported 174 page faults for a shell restore. With callees included, `madvise` accounted for 17.49% and 12.05% of samples respectively. [Omitting single-page spans](https://github.com/kazhiramatsu/blood-linux/actions/runs/52860111142/job/163639183319) lost 619 of 800 arm64 pairs, from 0.5316 to 0.5853 ms with 1.94 M user instructions for both.
- Discarding ordinary pages when clearing guest memory lost 43 of 61 [arm64 boots with saved code](https://github.com/kazhiramatsu/blood-linux/actions/runs/52858613976/job/163634133159). The answer took 18.43 → 18.59 ms with 79.28 → 79.71 M instructions. [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52858618890/job/163637660072) gave 16.36 → 16.33 ms and 88.37 → 88.52 M with just 29 wins. First boots also took longer in the two sets of 31.
- [An ordinary kernel build with the shared-memory converter](https://github.com/kazhiramatsu/blood-linux/actions/runs/52857042308/job/163628855122) gave mixed results. Clock went from 203.35 to 201.96 ms, file from 112.49 to 114.32 ms, and PostgreSQL through cleanup from 3382.02 to 3410.76 ms and 16318.75 to 16329.44 M instructions. Keep the two pins separate when reproducing these measurements.

## Saved translations and correctness

Keep the [two-process test](cpu/test/programs.sh) when changing code reuse. It checks a page alias, then loads and stores on a remapped guest page zero. Restoring pointers to earlier TLB entries [failed with signal 11](https://github.com/kazhiramatsu/blood-linux/actions/runs/52844257957/job/163585414202). Revision `9d374a4` discards those pointers and rebuilds the slots against the fresh TLB. The [regression passed](https://github.com/kazhiramatsu/blood-linux/actions/runs/52845515229/job/163589705513). On [one arm64 runner](https://github.com/kazhiramatsu/blood-linux/actions/runs/52844343103/job/163585699751), the median of 800 restores moved from 0.9186 to 0.9346 ms and instructions per 60 restores from 1.80 to 1.89 M. A faster loader must still discard the old guards and preserve the fresh address bindings.

- `a4a16f6` validates the entire length of the open translation file before mapping its code or tables. [The short-file test failed](https://github.com/kazhiramatsu/blood-linux/actions/runs/52846705697/job/163593770877) and [both truncated sizes passed after the fix](https://github.com/kazhiramatsu/blood-linux/actions/runs/52848124108/job/163598636723). The loader assumes a trusted local build directory. A size check cannot authenticate executable code.
- `66eb8cb` keeps ARM TBZ and TBNZ destinations within the signed displacement range. A one-instruction budget for 768 synthetic loads [timed out](https://github.com/kazhiramatsu/blood-linux/actions/runs/52847518002/job/163596554869). The [fixed test](https://github.com/kazhiramatsu/blood-linux/actions/runs/52848251504/job/163599088324) also takes a guest bit branch twice. All six machine medians rose slightly in [the cost check](https://github.com/kazhiramatsu/blood-linux/actions/runs/52848466346/job/163599840797). Sort moved the most at 361.49 → 367.14 ms and 14065.72 → 14167.21 M. Database cleanup took 3837.16 → 3833.52 ms and 17502.79 → 17505.17 M. Keep the bounded exits in further experiments.
- `c84e84e` only takes a direct cross-page branch while that particular mapping and content have been checked in this process. The page bits stay in fresh machine state. Reusing a record for new code permanently disables its old direct links until translation restarts. [Removing range invalidation](https://github.com/kazhiramatsu/blood-linux/actions/runs/52881787747/job/163712031070) produced 17 incorrect calls in `fixed_branches` while the older moved-code test passed. [The normal build](https://github.com/kazhiramatsu/blood-linux/actions/runs/52881280642/job/163710358698) reported zero. Keep the missing-page and new-process cases when changing links.
- `057d3ec` follows the complete list of slow exits when finishing a long translation. A CBZ to another page in the second pass used to append a miss handler that was never generated. The [new case timed out](https://github.com/kazhiramatsu/blood-linux/actions/runs/52882374623/job/163713985839) before the [fix](https://github.com/kazhiramatsu/blood-linux/actions/runs/52882963888/job/163715921685). Keep the regression case despite the increase in database cleanup time from 3113.21 to 3169.02 ms and 15688.57 to 15697.81 M instructions.

## Where the database spends time

Run the CPU profile on a single revision. The workflow invokes `./harness.sh profile database` and reports aggregate counts. Use `jit`, `initdb` or `connections` for the paired test of a change.

```sh
gh workflow run profile.yml --ref main -f suite=database -f runner=ubuntu-24.04-arm
```

The [sampler](harness/blood/profile.blood) uses the monotonic clock for both `perf` and guest output frames. It checks three windows on each of three fresh servers. Each reconnect window follows the normal login checks, including rejection of a wrong password. It contains 101 new psql processes. The table write and read checks still run. Each percentage is a share of user CPU samples across all processes active in that phase. Concurrent work can overlap. Time spent asleep or in the host kernel falls outside these counts.

An [arm64 sampling run](https://github.com/kazhiramatsu/blood-linux/actions/runs/52865722883/job/163658313502) put 510 of 608 bootstrap samples (83.88%) and 2,824 of 3,425 post-bootstrap samples (82.45%) in translated guest programs. Of 3,300 reconnect samples, 50.06% were in psql, 33.58% in translated programs, 11.00% in the guest kernel and 0.21% in networking. Start with guest memory checks and branch dispatch for post-bootstrap.

[Five fresh databases](https://github.com/kazhiramatsu/blood-linux/actions/runs/52829024812/job/163533689794) took a median 3729.2 ms to reach TCP readiness, with 321.4 ms to mount the image, 379.1 ms for bootstrap and 2410.8 ms for post-bootstrap. Medians of stages need not add up to the median total. The first unprepared image took 1310.7 ms to mount. Use the [initdb suite](harness/blood/container_profile.blood) to repeat this breakdown. It timestamps guest output frames and measures the gaps between the `running bootstrap`, `post-bootstrap` and `syncing data` messages. These intervals include output delivery. If PostgreSQL changes these messages, update the parser and the split-frame tests together.

[A closer look at three servers on arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52889302919/job/163737129591) found 716 of 6155 post-bootstrap user CPU samples at the first instruction of a block group, 302 at an indirect return, 279 at indexed address checks and 247 at a slot miss. The first instruction checks the remaining budget. Instruction fetch and branch costs may also be attributed there. Keep that check exact. Over 303 reconnects the host psql processes accounted for 42.60% of user CPU samples. Each comparison includes a fresh client, TCP, SCRAM authentication, SELECT and exit.

These are separate arm64 sampling jobs. The percentages have different denominators. Do not compare elapsed times across jobs.

- [Preparing the image](https://github.com/kazhiramatsu/blood-linux/actions/runs/52835955113/job/163557224712) accounted for repeated work even with the original layers already on disk. Across the preparation suite, SHA-256 took 47.34% of sampled cycles and the fast DEFLATE decoder took 30.05%. This suite runs echo from the PostgreSQL image. It does not include database initialization.
- [Four fresh servers](https://github.com/kazhiramatsu/blood-linux/actions/runs/52821673843/job/163508719492) spent 55.28% of sampled user cycles in translated guest programs, 8.30% in the guest kernel, 15.41% in the harness, 11.74% in pg_isready and 3.19% in the translator. Readiness probes run concurrently with the guest. Their cycle share does not measure the delay they add.
- [Inside translated code](https://github.com/kazhiramatsu/blood-linux/actions/runs/52823487756/job/163514897303), memory operations accounted for 17.92% of cycle samples, last-page slots for 12.72%, indexed checks for 11.25%, page walks for 8.63%, instruction budgets for 9.07%, jump lookup for 7.58%, fixed jumps for 5.71% and indirect jumps for 5.16%.
- [Three servers with finer instruction labels](https://github.com/kazhiramatsu/blood-linux/actions/runs/52841653987/job/163576565630) attributed 18.88% of cycle samples in translated code to block entries that count the guest instruction budget. Short indexed checks took 7.95%, short slot checks 6.76% and slot misses 5.14%. Samples can land after the instruction that incurred a stall. Measure an actual change against all six workloads and the database with `jit` before drawing conclusions.
- [After the four ARM stack changes](https://github.com/kazhiramatsu/blood-linux/actions/runs/52851399141/job/163609663867), the budget check accounted for 18.10% of cycle samples in translated code. Short indexed checks accounted for 8.00%, short slot checks 7.80% and slot misses 3.79%. The aligned and longer stack checks accounted for 1.25% and 0.62% respectively.
- [301 fresh clients](https://github.com/kazhiramatsu/blood-linux/actions/runs/52826296534/job/163524417768) started after the first successful authentication. Sampling was enabled only for the reconnect loop. The host psql client accounted for 56.99% of sampled cycles, translated guest programs 28.51%, the guest kernel 7.94%, translation 2.40% and guest networking 0.28%. Keep a new psql process, TCP, SCRAM and the identity query in each measurement.
