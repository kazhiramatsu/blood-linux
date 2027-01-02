# Container performance

The goal is to beat both comparison engines on every measured operation. Start with the latest [arm64 report](https://github.com/kazhiramatsu/blood-linux/blob/kpi/KPI.md) and [x86-64 report](https://github.com/kazhiramatsu/blood-linux/blob/kpi/x86-64/KPI.md). The [container guide](CONTAINERS.md) describes the supported runtime and Dockerfile features.

The published KPI history measures the default single-CPU machine. See [multi-CPU JIT measurements](#multi-cpu-jit) for the shared machine. [Multi-CPU tests](DEVELOPMENT.md#multi-cpu-tests) check concurrency and devices. For several processes, start with [one guest or two](#one-guest-or-two). See the separate results for [Alpine](#multi-cpu-container-comparisons), [PostgreSQL](#postgresql-with-two-cpus), [JIT and interpreter costs](#how-cpu-configuration-affects-initialization) and [shared RAM](#effect-of-the-shared-ram-changes).

For test databases, see [restarting a cloned volume](#initialized-postgresql-volumes) and [restoring a running server](#restoring-a-running-postgresql-server). The latter includes [pause time](#how-long-the-source-pauses) and [the first committed write](#private-disks-on-restore).

## Open goals and next experiments

The [eight jobs](https://github.com/kazhiramatsu/blood-linux/actions/runs/53123890116) at [`bce4f53`](https://github.com/kazhiramatsu/blood-linux/commit/bce4f53) include the following [single-CPU results](https://github.com/kazhiramatsu/blood-linux/tree/a55a6f6). Both Linux KPI jobs passed the ten upstream Docker CLI cases, the sample build, nine volume checks and ten live snapshot checks. The x86-64 runner lacked instruction counters. The [paired CPU profiles](#previous-and-new-defaults) had counters on both architectures. See the reports above for the latest published revision.

| Host and comparison | Result in that job | Follow-up |
|---|---|---|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53123890116/job/164505100732) vs go-linux | All 11 operations won. Reconnect and SELECT was closest at 0.5590. | Use `connections` for the cost of new clients. |
| arm64 vs Docker | Seven wins. The four losses below give both `native.worst` and `container.worst` a ratio of 2.4402. | Start with `initdb`, then verify both sockets with the normal KPI job. |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53123890116/job/164505684723) vs go-linux | All 11 operations won. OCI import was closest at 0.5598. Native arm64 Docker was unavailable. | Use `imports` for load and first use with `ubuntu-24.04`. |
| Both hosts vs unkernel and go-linux | All six machine workloads won against both on each host. The mean time ratios against unkernel with the JIT were 0.1657 on arm64 and 0.2417 on x86-64. The interpreter means missed the 0.60 target at 0.6302 and 0.8551. | Use `interpreter` for the translated kernel and `workloads` for the guest JIT. |
| Startup | Boot with saved code took 18.20 ms on arm64 and 14.95 ms on x86-64. Shell snapshot startup on arm64 was 2.56 times the native process time against a goal of 2.50. The x86-64 ratio was 2.48. | Use `snapshots` for the restored shell and `boots` for the first and repeated boot. |

| arm64 operation | blood-linux ms | Native Docker ms | Ratio | Reduction to tie |
|---|---:|---:|---:|---:|
| PostgreSQL TCP ready | 2866.23 | 1174.61 | 2.4402 | 59.0% |
| First SQL from launch | 2898.19 | 1194.47 | 2.4263 | 58.8% |
| First psql and SELECT | 31.15 | 20.27 | 1.5370 | 34.9% |
| psql reconnect and SELECT | 16.51 | 13.98 | 1.1813 | 15.3% |

The last column is the fraction of the measured blood-linux time needed to match Docker on the same runner. Winning requires a further reduction. These intervals overlap. Do not add the gaps.

1. For startup, use the [phase breakdown](#where-the-database-spends-time) to isolate post-bootstrap from archive loading. Measure one change to the translated memory checks or the jump path. Keep the single-page checks, guest faults and instruction budget exact. Exercise the CPU tests before merging. A faster mount can still lose at readiness.
2. For connections, use `connections` on an already running server to separate the cost of a new backend from startup. Examine user-mode translation and process creation before changing the socket implementation. Keep fresh psql processes, SCRAM, the wrong-password check and the same SQL.
3. For a small or inconsistent gain, repeat the interleaved pair. Record the losing cases and discarded change here. A green goal still leaves room to improve. Keep measuring through cleanup and retain the first cold trial.

## Multi-CPU JIT

The default shared machine translates guest instructions on every active CPU. The [machine guide](MACHINE.md#how-cpus-share-memory) describes the checks on native paths. Use `smp-jit` to switch dispatchers in one build and `smp-pairs` to compare revisions. The [layout profile](#one-guest-or-two) helps decide how many CPUs to give an application. Each ratio below compares medians within a single job.

For fresh two-CPU PostgreSQL containers, launch to the first authenticated query went from **83.23 to 7.99 seconds** on arm64 (10.41×) and **66.36 to 5.68 seconds** on x86-64 (11.67×) in [paired tests against the previous release](#previous-and-new-defaults). Both hosts improved in seven of seven pairs. See [how the same workload scales across CPUs](#fixed-work-on-one-two-and-four-cpus) and the separate comparisons with [go-linux and Docker](#postgresql-with-two-cpus).

See the [one-CPU checks](#one-cpu-after-enabling-the-shared-jit) for the effect on the default machine, the unchanged-path confirmation for guarded loops and a discarded optimization.

The [container comparison](#results-against-both-engines) covers eight Alpine and four PostgreSQL intervals per interface. On arm64, direct commands won all 12 against go-linux (worst 0.8314, reconnect). On x86-64, direct commands won all 12 against go-linux (worst 0.7745, first login). Native Docker still won all 12 through the Docker CLI on arm64 (worst 4.0433, TCP ready). The x86-64 runner had no native arm64 Docker comparison.

### Interpreter and JIT in the same build

The [arm64 at `6ba3f76`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138917282/job/164551983619) and [x86-64 at `d94c6c9`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138981894/job/164552400096) jobs used [the guarded-loop shared machine](https://github.com/kazhiramatsu/blood-linux/commit/a3cee54) with both dispatchers. These runs compared all eight workloads on two and four CPUs, including the longer fixed-work probe with four children doing 16,777,216 total updates on either CPU count. Both modes use the same [guest program](harness/programs/enter.c). Startup ends after a topology check. All other intervals include launching the guest processes in an already running machine and waiting for their results.

On arm64, 16 of 16 checks finished sooner. The highest ratio was 0.8660 (4 CPUs, page sweep). On x86-64, 16 of 16 checks finished sooner. The highest ratio was 0.7548 (4 CPUs, page sweep). The speedup for 262,144 checked arithmetic iterations per worker was 8.18× on arm64 and 8.51× on x86-64 with two CPUs. On the longer fixed-work probe at two CPUs the JIT speedup was 35.54× on arm64 and 27.47× on x86-64. Four workers perform twice as much work as two in the shorter per-worker probes. For the effect of CPU placement alone, see [fixed work](#fixed-work-on-one-two-and-four-cpus).

Read each cell as **interpreter / JIT**. Host M counts millions of host instructions. The time ratio divides JIT time by interpreter time. Both are medians from seven alternating pairs after a warmup. Faster counts the pairs that the JIT won.

| Task | arm64 ms | Host M | Time ratio | Faster | x86-64 ms | Host M | Time ratio | Faster |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 CPUs, startup | 348.80 / 205.91 | 2603.23 / 801.68 | 0.5903 | 7/7 | 306.31 / 197.78 | 2407.41 / 801.78 | 0.6457 | 7/7 |
| 2 CPUs, pinned arithmetic | 36.72 / 4.49 | 999.08 / 30.52 | 0.1222 | 7/7 | 34.65 / 4.07 | 956.78 / 33.14 | 0.1176 | 7/7 |
| 2 CPUs, atomics and migration | 6.92 / 3.58 | 58.41 / 13.70 | 0.5171 | 7/7 | 5.36 / 2.67 | 49.38 / 12.49 | 0.4977 | 7/7 |
| 2 CPUs, messages | 11.69 / 4.58 | 181.55 / 29.13 | 0.3916 | 7/7 | 9.85 / 2.89 | 159.24 / 17.92 | 0.2931 | 7/7 |
| 2 CPUs, LSE counters | 6.13 / 3.31 | 50.67 / 11.95 | 0.5408 | 7/7 | 4.35 / 2.27 | 44.39 / 11.48 | 0.5204 | 7/7 |
| 2 CPUs, messages with barriers | 11.26 / 5.49 | 182.29 / 47.13 | 0.4872 | 7/7 | 10.48 / 3.06 | 163.75 / 21.58 | 0.2922 | 7/7 |
| 2 CPUs, page sweep | 146.37 / 94.52 | 2155.18 / 703.98 | 0.6458 | 7/7 | 108.06 / 66.52 | 1983.84 / 623.80 | 0.6156 | 7/7 |
| 2 CPUs, fixed work | 1013.71 / 28.52 | 31307.12 / 502.80 | 0.0281 | 7/7 | 885.13 / 32.22 | 30053.52 / 668.08 | 0.0364 | 7/7 |
| 4 CPUs, startup | 372.80 / 231.70 | 2739.22 / 940.51 | 0.6215 | 7/7 | 331.69 / 223.43 | 2534.18 / 930.63 | 0.6736 | 7/7 |
| 4 CPUs, pinned arithmetic | 40.00 / 7.09 | 1969.20 / 54.03 | 0.1772 | 7/7 | 56.33 / 7.62 | 1946.32 / 72.21 | 0.1353 | 7/7 |
| 4 CPUs, atomics and migration | 10.18 / 6.35 | 103.85 / 25.22 | 0.6241 | 7/7 | 9.52 / 6.39 | 106.17 / 32.76 | 0.6711 | 7/7 |
| 4 CPUs, messages | 13.32 / 6.35 | 332.96 / 55.12 | 0.4771 | 7/7 | 14.03 / 5.60 | 298.14 / 40.79 | 0.3993 | 7/7 |
| 4 CPUs, LSE counters | 8.17 / 4.53 | 85.58 / 15.62 | 0.5550 | 7/7 | 6.63 / 3.26 | 80.08 / 14.45 | 0.4917 | 7/7 |
| 4 CPUs, messages with barriers | 12.91 / 7.40 | 340.22 / 86.52 | 0.5728 | 7/7 | 13.08 / 5.64 | 308.05 / 46.61 | 0.4311 | 7/7 |
| 4 CPUs, page sweep | 330.60 / 286.30 | 4400.85 / 1510.34 | 0.8660 | 7/7 | 282.02 / 212.87 | 4173.43 / 1477.85 | 0.7548 | 7/7 |
| 4 CPUs, fixed work | 526.02 / 22.59 | 31290.34 / 507.74 | 0.0430 | 7/7 | 786.88 / 34.32 | 30041.51 / 671.45 | 0.0436 | 7/7 |

### Fixed work on one, two and four CPUs

The [arm64 at `6ba3f76`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138917282/job/164551983619) and [x86-64 at `d94c6c9`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138981894/job/164552400096) jobs used the same warm four-CPU JIT guest throughout each test. The [four children](harness/programs/enter.c) wait on one futex barrier, update private arrays 16,777,216 times in total, verify each pass and check their CPU assignments. Only task placement changes. All four share CPU 0, two share each of CPUs 0 and 1, or each has its own CPU. Linux can still use all four CPUs for other work. The one-CPU placement here is distinct from booting `--cpus 1`.

The arm64 runner reported four logical CPUs on four cores in its affinity mask. The x86-64 runner reported four logical CPUs on two cores. After one warmup per placement, [the harness](harness/blood/container_profile.blood) runs all six orders twice. Each interval includes process creation, waiting for the slowest child and checking all four exits. The medians exclude boot. The time ratio is right divided by left. Speedup is the inverse. Faster counts the rounds in which the right side won.

| Host | CPUs used by children | Time, ms | Host instructions, M | Time ratio | Speedup | Faster |
|---|---|---:|---:|---:|---:|---:|
| arm64 | 1 → 2 | 35.46 / 29.01 | 501.93 / 503.77 | 0.8182 | 1.22× | 12/12 |
| arm64 | 1 → 4 | 35.46 / 21.94 | 501.93 / 506.74 | 0.6189 | 1.62× | 12/12 |
| arm64 | 2 → 4 | 29.01 / 21.94 | 503.77 / 506.74 | 0.7564 | 1.32× | 12/12 |
| x86-64 | 1 → 2 | 38.19 / 32.13 | 666.26 / 668.25 | 0.8414 | 1.19× | 11/12 |
| x86-64 | 1 → 4 | 38.19 / 33.28 | 666.26 / 670.18 | 0.8714 | 1.15× | 12/12 |
| x86-64 | 2 → 4 | 32.13 / 33.28 | 668.25 / 670.18 | 1.0357 | 0.97× | 2/12 |

On arm64, spreading the work from two to four CPUs improved all 12 rounds. On x86-64, that step took 3.57% longer at the median and improved only two of 12 rounds on two physical cores with simultaneous multithreading. Using two CPUs beat one in 11 of 12 rounds on x86-64 and 12 of 12 on arm64. Compare within each row. The runners can have different physical core counts, host scheduling and simultaneous multithreading.

A [separate launcher check](https://github.com/kazhiramatsu/blood-linux/actions/runs/53119949922) at `b1fca66` exercised an upgrade, JIT selection and both README examples on Linux arm64, Linux x86-64 and macOS on Apple silicon. It checked the two Actions tables on Linux. All 14 JIT comparisons and all three placements improved on each Linux host. On [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53119949922/job/164492730247), spreading work from two CPUs to four had a ratio of 0.8737 with eight wins in 12 trials. That job lacked instruction counters. Placement results are specific to each runner.

#### Host threads during the fixed workload

The [arm64 at `be365a6`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53118071886/job/164486800561) and [x86-64 at `c65cb49`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53118124889/job/164487085580) diagnostics used the same four guest processes. They took the differences in host CPU time and run queue delay from `/proc/<pid>/task/*/schedstat` for all VM threads around each request. They recorded the elapsed time and instruction counts inside that interval. Here are the medians with 16 passes per child. CPU time and queue delay are sums across threads. Occupancy is the median of the CPU time divided by elapsed time in each trial. It counts logical CPUs, including time spent in the guest kernel.

| Host | Placement | Elapsed ms | Host M | CPU ms | Queued ms | Occupancy |
|---|---:|---:|---:|---:|---:|---:|
| arm64 | 1 | 48.65 | 718.08 | 52.15 | 0.19 | 1.07 |
| arm64 | 2 | 35.44 | 719.74 | 61.20 | 0.35 | 1.75 |
| arm64 | 4 | 25.11 | 722.93 | 72.65 | 0.26 | 2.90 |
| x86-64 | 1 | 46.61 | 848.80 | 48.89 | 0.05 | 1.05 |
| x86-64 | 2 | 36.27 | 850.78 | 62.69 | 0.10 | 1.73 |
| x86-64 | 4 | 36.73 | 851.82 | 113.45 | 0.48 | 3.08 |

Each pass adds 262,144 checked updates per child. The following ratios and win counts use the same balanced order at three sizes. A time ratio below one means faster with more CPUs.

| Host | Passes per child | 1 → 2 | 1 → 4 | 2 → 4 |
|---|---:|---:|---:|---:|
| arm64 | 1 | 0.8859 (11/12) | 0.8256 (11/12) | 0.9320 (10/12) |
| arm64 | 16 | 0.7284 (12/12) | 0.5160 (12/12) | 0.7084 (12/12) |
| arm64 | 128 | 0.6893 (12/12) | 0.4813 (12/12) | 0.6982 (12/12) |
| x86-64 | 1 | 1.1458 (4/12) | 0.9246 (11/12) | 0.8070 (9/12) |
| x86-64 | 16 | 0.7783 (11/12) | 0.7881 (12/12) | 1.0126 (3/12) |
| x86-64 | 128 | 0.7728 (11/12) | 0.7831 (11/12) | 1.0133 (4/12) |

All nine comparisons improved on arm64. On x86-64, the shortest workload missed at 1 → 2 and the longer workloads missed at 2 → 4. The worst ratio was 1.1458 for one pass. In the 16-pass x86-64 trial the VM used about three logical CPUs at once with four workers. Time waiting in the host run queue was small. Host instructions rose by 0.12% from two to four, while CPU time grew by 81%. The arm64 host reported four cores and the x86-64 host reported two cores, each with two hardware threads.

#### Sharing a physical core on x86-64

A separate test on [x86-64 at `d8726c8`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53119193662/job/164491098644) kept the four children on **two guest CPUs** in a four-CPU guest. Only the host affinity of the VM changed. The runner reported logical CPUs 0 and 2 on one core, 0 and 1 on separate cores and 0–3 as the full allowed set. The test used `taskset --all-tasks --cpu-list --pid` before each timed request, with the same warmup and 12 balanced rounds. The table shows 16 passes per child.

| Host | Allowed logical CPUs | Elapsed ms | Host M | CPU ms | Queued ms | Occupancy |
|---|---|---:|---:|---:|---:|---:|
| x86-64 | Same core | 64.34 | 851.85 | 112.98 | 3.06 | 1.76 |
| x86-64 | Separate cores | 38.52 | 850.69 | 64.76 | 1.76 | 1.69 |
| x86-64 | All four threads | 38.47 | 851.25 | 66.85 | 0.10 | 1.74 |

| Host | Passes | Same → separate | Same → all | Separate → all |
|---|---:|---:|---:|---:|
| x86-64 | 1 | 0.8225 (12/12) | 0.8689 (12/12) | 1.0564 (5/12) |
| x86-64 | 16 | 0.5986 (12/12) | 0.5979 (12/12) | 0.9989 (6/12) |
| x86-64 | 128 | 0.5888 (12/12) | 0.5889 (12/12) | 1.0002 (6/12) |

With 16 passes, using separate cores cut elapsed time by 40.1% and won all 12 rounds against a shared core. Host instructions differed by less than 0.2%. This shows that sharing a core can limit throughput on this host. Leaving placement to the scheduler gave a similar median to two separate cores for the two longer tests, winning only six rounds in each. The unrestricted mask lost at one and 128 passes against the separate mask. Its worst ratio was 1.0564.

Keep the host scheduler in charge. To test the remaining two-to-four CPU gap, repeat `smp-jit` on an x86-64 runner with at least four distinct cores. On Linux, `smp-jit` and `smp-pairs` now report logical CPUs and distinct socket/core pairs from `lscpu -p=CPU,CORE,SOCKET` within the allowed list from `/proc/self/status`. Missing topology is marked unavailable. Compare placements inside that job. Use the same-core and separate-core masks only as controls when the runner exposes both.

### Previous and new defaults

The [arm64 at `6ba3f76`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138917282/job/164551983619) and [x86-64 at `d94c6c9`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138981894/job/164552400096) jobs both compared the interpreter-only release [`2d787ea`](https://github.com/kazhiramatsu/blood-linux/commit/2d787ea) with [the guarded-loop shared JIT](https://github.com/kazhiramatsu/blood-linux/commit/a3cee54). Each trial branch supplies the workflow. Use [`2d787ea`](https://github.com/kazhiramatsu/blood-linux/commit/2d787ea) as the baseline for `smp-pairs` and `smp-db-pairs`. The old shared machine always interpreted user code. Each build runs with its default settings. Cells show **previous / new** medians. The time ratio divides new by previous.

BusyBox checks an echo and two simultaneous sums of 0 through 399. The harness checks both answers against 79,800. Faster counts replies in seven alternating pairs after a warmup. Exit ratios use the reported exit medians. All eight intervals improved on each host. Two-CPU echo through exit on arm64 (0.6426) and four-CPU echo through exit on x86-64 (0.7305) had the highest ratios.

| Task | arm64 ms | Exit ms | Reply / exit ratio | Faster | x86-64 ms | Exit ms | Reply / exit ratio | Faster |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 CPUs, echo | 328.02 / 208.58 | 332.89 / 213.91 | 0.6359 / 0.6426 | 7/7 | 278.37 / 199.08 | 281.69 / 202.59 | 0.7152 / 0.7192 | 7/7 |
| 2 CPUs, sums | 651.17 / 224.41 | 656.90 / 229.85 | 0.3446 / 0.3499 | 7/7 | 569.70 / 213.69 | 572.94 / 217.38 | 0.3751 / 0.3794 | 7/7 |
| 4 CPUs, echo | 376.14 / 234.32 | 384.10 / 242.41 | 0.6230 / 0.6311 | 7/7 | 308.79 / 223.88 | 313.31 / 228.88 | 0.7250 / 0.7305 | 7/7 |
| 4 CPUs, sums | 668.46 / 256.47 | 677.01 / 265.32 | 0.3837 / 0.3919 | 7/7 | 578.29 / 245.52 | 583.83 / 250.72 | 0.4246 / 0.4294 | 7/7 |

Host instruction counts through exit for the two-CPU sums were 8,867.25 / 962.22 M on arm64 and 8,270.32 / 976.62 M on x86-64.

<details>
<summary>CPU probes on both revisions</summary>

Both builds run the same guest archive. All 16 checks improved on each host. The highest ratios were 0.8710 for the four-CPU page sweep on arm64 and 0.7992 for the two-CPU page sweep on x86-64. The separate pass within each job comparing both dispatchers in the candidate build also finished sooner in all 16 checks on both hosts.

| Task | arm64 ms | Host M | Time ratio | Faster | x86-64 ms | Host M | Time ratio | Faster |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2 CPUs, startup | 350.21 / 206.66 | 2606.39 / 802.41 | 0.5901 | 7/7 | 276.24 / 195.80 | 2410.44 / 801.44 | 0.7088 | 7/7 |
| 2 CPUs, pinned arithmetic | 37.18 / 4.51 | 1003.53 / 30.36 | 0.1213 | 7/7 | 31.17 / 4.31 | 957.17 / 33.56 | 0.1382 | 7/7 |
| 2 CPUs, atomics and migration | 6.68 / 3.82 | 56.94 / 13.63 | 0.5715 | 7/7 | 5.52 / 2.70 | 52.72 / 12.85 | 0.4892 | 7/7 |
| 2 CPUs, messages | 11.46 / 4.36 | 180.19 / 26.69 | 0.3806 | 7/7 | 9.42 / 3.05 | 158.61 / 17.56 | 0.3238 | 7/7 |
| 2 CPUs, LSE counters | 5.98 / 3.28 | 50.21 / 11.93 | 0.5486 | 7/7 | 4.31 / 2.38 | 44.76 / 11.52 | 0.5518 | 7/7 |
| 2 CPUs, messages with barriers | 11.09 / 5.29 | 182.35 / 41.40 | 0.4768 | 7/7 | 10.49 / 4.07 | 163.99 / 33.38 | 0.3885 | 7/7 |
| 2 CPUs, page sweep | 140.27 / 93.08 | 2127.19 / 707.74 | 0.6636 | 7/7 | 105.31 / 84.16 | 1981.66 / 615.01 | 0.7992 | 7/7 |
| 2 CPUs, fixed work | 1017.26 / 28.35 | 31442.39 / 502.40 | 0.0279 | 7/7 | 875.77 / 32.81 | 30064.32 / 667.87 | 0.0375 | 7/7 |
| 4 CPUs, startup | 375.25 / 233.75 | 2744.08 / 940.13 | 0.6229 | 7/7 | 302.07 / 223.18 | 2534.53 / 930.80 | 0.7388 | 7/7 |
| 4 CPUs, pinned arithmetic | 41.01 / 7.43 | 1978.60 / 54.67 | 0.1812 | 7/7 | 55.46 / 7.86 | 1944.73 / 72.60 | 0.1417 | 7/7 |
| 4 CPUs, atomics and migration | 10.54 / 6.34 | 111.16 / 24.04 | 0.6018 | 7/7 | 9.50 / 5.02 | 108.13 / 24.94 | 0.5284 | 7/7 |
| 4 CPUs, messages | 13.02 / 6.39 | 331.28 / 52.61 | 0.4904 | 7/7 | 13.13 / 5.97 | 295.88 / 44.83 | 0.4550 | 7/7 |
| 4 CPUs, LSE counters | 8.69 / 5.57 | 87.07 / 17.14 | 0.6411 | 7/7 | 6.48 / 2.94 | 80.90 / 15.10 | 0.4532 | 7/7 |
| 4 CPUs, messages with barriers | 13.84 / 7.99 | 344.83 / 93.51 | 0.5776 | 7/7 | 13.55 / 5.64 | 310.87 / 47.81 | 0.4162 | 7/7 |
| 4 CPUs, page sweep | 318.54 / 277.46 | 4413.55 / 1520.27 | 0.8710 | 7/7 | 279.44 / 211.41 | 4169.19 / 1476.91 | 0.7566 | 7/7 |
| 4 CPUs, fixed work | 528.51 / 22.22 | 31425.55 / 507.09 | 0.0421 | 7/7 | 780.41 / 33.63 | 30061.10 / 671.55 | 0.0431 | 7/7 |

</details>

The [PostgreSQL profile](harness/blood/container_profile.blood) alternates seven pairs of fresh two-CPU servers with 1 GiB and the pinned PostgreSQL 16 Alpine image. It includes the first cold pair. The launch intervals overlap. The first login starts after TCP readiness. Reconnect includes five extra clients per server. The row below reconnect compares one median per server.

| Task | arm64 ms | Time ratio | Faster | x86-64 ms | Time ratio | Faster |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Mount | 1087.84 / 896.86 | 0.8244 | 7/7 | 1039.53 / 920.86 | 0.8858 | 7/7 |
| Bootstrap | 15966.58 / 659.42 | 0.0413 | 7/7 | 12950.38 / 491.25 | 0.0379 | 7/7 |
| Post-bootstrap | 52753.90 / 5422.22 | 0.1028 | 7/7 | 41731.42 / 3437.59 | 0.0824 | 7/7 |
| TCP ready | 82487.81 / 7856.72 | 0.0952 | 7/7 | 65802.85 / 5620.34 | 0.0854 | 7/7 |
| Launch to first SQL | 83232.66 / 7994.11 | 0.0960 | 7/7 | 66363.19 / 5684.60 | 0.0857 | 7/7 |
| First login | 726.16 / 134.05 | 0.1846 | 7/7 | 531.05 / 64.26 | 0.1210 | 7/7 |
| Reconnect | 139.83 / 34.78 | 0.2488 | 35/35 | 120.26 / 22.93 | 0.1907 | 35/35 |
| Reconnect by server | 142.04 / 34.73 | 0.2445 | 7/7 | 120.26 / 22.42 | 0.1865 | 7/7 |
| Through cleanup | 85378.72 / 8512.12 | 0.0997 | 7/7 | 68115.77 / 6025.00 | 0.0885 | 7/7 |

The host instruction counts through all checks and cleanup were 1,068,532.08 / 43,708.04 M on arm64 (0.0409) and 997,668.84 / 44,993.76 M on x86-64 (0.0451). Paired launch-order medians for first SQL were 0.0976 (baseline first) and 0.0925 (candidate first) on arm64, and 0.0859 and 0.0857 on x86-64. All nine intervals improved on both hosts. Mount had the highest ratio, 0.8244 on arm64 and 0.8858 on x86-64. See also the [comparison with go-linux and Docker](#postgresql-with-two-cpus).

### One CPU after enabling the shared JIT

The default single-CPU machine already used the JIT. The shared implementation changed the translator it uses. To check the cost, we built [`2d787ea`](https://github.com/kazhiramatsu/blood-linux/commit/2d787ea) and [`bce4f53`](https://github.com/kazhiramatsu/blood-linux/commit/bce4f53) together in the [arm64 at `2140f12`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53122125183/job/164499566484) and [x86-64 at `7e695b6`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53122161073/job/164499763702) jobs. Each ran `jit`, `boots` and `direct`. For the six CPU workloads, each pair took the best of three rounds per build and checked the output of every round.

The first check showed slower startup. On arm64, first boot took 22.88 → 23.26 ms (105.43 → 106.05 M host instructions). On x86-64, first boot took 24.30 → 25.44 ms (156.88 → 157.72 M). The largest x86-64 difference was direct exec at 0.7742 → 0.8162 ms, with 68 wins in 155 requests. The instruction count for a whole batch rose from 338.76 to 339.81 M.

The [arm64 at `8f119ad`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53124849580/job/164508083343) and [x86-64 at `77ed2a8`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53124891160/job/164508289698) jobs repeated the check and tested a separate entry point per machine. The trial made the machine type a constant in the dispatcher, page lookup and page table walk. Both versions used the same checks for guest memory permissions and the same native instructions inside translated blocks.

In the repeat, first boot was faster on both hosts. On x86-64, that comparison took 25.40 → 24.64 ms (156.90 → 157.70 M). Direct exec still lost, 0.7951 → 0.8020 ms (338.74 → 339.93 M per batch). In both checks, `bce4f53` used more instructions on each host for the first boot, boot with saved code, direct start and direct exec. Timing varied even when the instruction counts agreed closely.

**Discarded the separate entry points.** Against `bce4f53`, first boot used 0.09% fewer instructions on arm64 and 0.02% fewer on x86-64. The trial improved two of the six CPU workloads on arm64 and three on x86-64. On x86-64, the trial lost all seven loop pairs and 101 of 155 exec pairs. It also lost the first login to a shared database on both hosts.

The [arm64 at `9d3e798`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53124973233/job/164508461002) and [x86-64 at `619f49a`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53125014798/job/164508590649) jobs compared the same trial with `bce4f53` on the shared machine. Both passed the multi-CPU integration tests. The time to first SQL changed by −0.57% on arm64 and +0.01% on x86-64, winning three and four of seven pairs respectively. First login was the largest arm64 loss (1.1291) and took 5.68% longer on x86-64. Two-CPU page sweeps were slower on both, with the highest x86-64 ratio (1.2835) despite 1.55% fewer host instructions in that test.

<details>
<summary>All one-CPU controls and the shared trial</summary>

Each column comes from a separate series of alternating pairs on one runner. **Check** and **Repeat** divide `bce4f53` time by `2d787ea` time. **Trial** divides the specialized build by `bce4f53`. **Overall** compares that build directly with `2d787ea`. The last three series ran in the same job on each host. Use each ratio on its own. Ratios of medians at or above one are **bold**, including ties at the displayed precision. Where two ratios appear, read them as reply / exit. Exit ratios use the published exit medians.

The three initial import rows each represent one observation. They are separate from the 13 repeated pairs with fresh stores. Direct exec pools five batches of 31 requests. Each database starts empty and accepts five reconnects. Instruction counts in the logs cover the entire machine run for the CPU tests, the complete batch for exec and all checks through cleanup for PostgreSQL.

The summary counts each interval, including exit when available. The last column excludes rows with only one pair. The shared trial compares the two- and four-CPU prototype directly to the shared machine in `bce4f53`.

| Host | Comparison | Wins | Worst time ratio | Worst repeated ratio |
|---|---|---:|---|---|
| arm64 | Check | 9/33 | First boot (1.0164) | First boot (1.0164) |
| arm64 | Repeat | 10/33 | TCP ready (1.0180) | TCP ready (1.0180) |
| arm64 | Trial | 17/33 | spawn (1.0125) | spawn (1.0125) |
| arm64 | Overall | 13/33 | Initial start (1.0395) | spawn (1.0340) |
| x86-64 | Check | 9/33 | Direct exec (1.0542) | Direct exec (1.0542) |
| x86-64 | Repeat | 16/33 | First local start through exit (1.0305) | First local start through exit (1.0305) |
| x86-64 | Trial | 20/33 | Initial start (1.2279) | Direct exec (1.0743) |
| x86-64 | Overall | 14/33 | First local start through exit (1.0217) | First local start through exit (1.0217) |
| arm64 | Shared trial | 23/31 | First login (1.1291) | First login (1.1291) |
| x86-64 | Shared trial | 20/31 | 2 CPUs, page sweep (1.2835) | 2 CPUs, page sweep (1.2835) |

#### arm64 with one CPU

| Interval | Pairs | Check | Repeat | Trial | Overall |
|---|---:|---:|---:|---:|---:|
| loop | 7 | **1.0025** | **1.0037** | **1.0061** | **1.0039** |
| clock | 7 | **1.0031** | 0.9993 | **1.0008** | 0.9963 |
| spawn | 7 | **1.0075** | **1.0037** | **1.0125** | **1.0340** |
| file | 7 | **1.0034** | **1.0061** | **1.0027** | 0.9874 |
| sort | 7 | **1.0007** | **1.0017** | 0.9986 | 0.9975 |
| sha256 | 7 | 0.9961 | **1.0007** | 0.9983 | **1.0015** |
| PostgreSQL through cleanup | 11 | **1.0018** | **1.0126** | **1.0095** | 0.9978 |
| Mount | 11 | **1.0036** | **1.0114** | 0.9980 | **1.0136** |
| Bootstrap | 11 | **1.0046** | **1.0060** | **1.0025** | 0.9976 |
| Post-bootstrap | 11 | **1.0037** | **1.0111** | **1.0053** | **1.0194** |
| TCP ready | 11 | **1.0002** | **1.0180** | **1.0089** | **1.0182** |
| First SQL from launch | 11 | **1.0005** | **1.0178** | **1.0088** | **1.0187** |
| First login | 11 | 0.9990 | **1.0065** | 0.9940 | **1.0004** |
| Reconnect | 55 | **1.0081** | **1.0110** | 0.9831 | 0.9788 |
| Reconnect by server | 11 | **1.0014** | **1.0140** | 0.9818 | 0.9675 |
| First boot | 31 | **1.0164** / **1.0129** | 0.9975 / **1.0013** | 0.9913 / 0.9933 | **1.0053** / **1.0031** |
| Boot with saved code | 61 | **1.0003** / **1.0047** | **1.0060** / 0.9951 | **1.0060** / **1.0069** | **1.0173** / **1.0091** |
| Initial load | 1 | 0.9531 | 0.9802 | 0.9918 | 0.9505 |
| Initial start | 1 | 0.9340 / 0.9343 | 0.9599 / 0.9664 | 0.9988 / **1.0006** | **1.0395** / **1.0339** |
| Initial load and start | 1 | 0.9435 / 0.9434 | 0.9701 / 0.9732 | 0.9953 / 0.9964 | 0.9943 / 0.9927 |
| Repeated load | 13 | **1.0001** | **1.0110** | 0.9899 | 0.9946 |
| First local start | 13 | **1.0040** / **1.0058** | 0.9980 / **1.0056** | 0.9985 / **1.0036** | **1.0299** / **1.0261** |
| Load and first start | 13 | **1.0016** / **1.0058** | **1.0020** / **1.0038** | **1.0078** / **1.0065** | **1.0294** / **1.0251** |
| Direct start | 21 | **1.0010** / **1.0013** | **1.0055** / 0.9933 | 0.9893 / 0.9984 | 0.9760 / 0.9826 |
| Direct exec | 155 | 0.9961 | **1.0146** | **1.0041** | **1.0119** |
| Direct build | 9 | 0.9924 | **1.0165** | 0.9719 | **1.0144** |

#### x86-64 with one CPU

| Interval | Pairs | Check | Repeat | Trial | Overall |
|---|---:|---:|---:|---:|---:|
| loop | 7 | **1.0170** | **1.0003** | **1.0153** | 0.9994 |
| clock | 7 | **1.0098** | 0.9887 | 0.9963 | 0.9923 |
| spawn | 7 | 0.9989 | **1.0042** | **1.0031** | **1.0074** |
| file | 7 | **1.0055** | **1.0022** | 0.9956 | **1.0020** |
| sort | 7 | **1.0020** | **1.0010** | 0.9993 | 0.9995 |
| sha256 | 7 | **1.0227** | 0.9953 | **1.0094** | **1.0180** |
| PostgreSQL through cleanup | 11 | **1.0043** | 0.9995 | 0.9956 | **1.0013** |
| Mount | 11 | **1.0039** | 0.9950 | **1.0109** | **1.0038** |
| Bootstrap | 11 | 0.9989 | **1.0027** | **1.0006** | 0.9982 |
| Post-bootstrap | 11 | **1.0044** | **1.0056** | 0.9990 | 0.9972 |
| TCP ready | 11 | **1.0050** | 0.9989 | 0.9940 | **1.0018** |
| First SQL from launch | 11 | **1.0049** | 0.9989 | 0.9941 | **1.0019** |
| First login | 11 | **1.0040** | **1.0075** | 0.9962 | **1.0054** |
| Reconnect | 55 | **1.0004** | 0.9942 | 0.9983 | **1.0021** |
| Reconnect by server | 11 | 0.9995 | **1.0056** | 0.9987 | **1.0011** |
| First boot | 31 | **1.0468** / **1.0500** | 0.9702 / 0.9714 | 0.9840 / 0.9850 | 0.9872 / 0.9827 |
| Boot with saved code | 61 | **1.0107** / **1.0090** | **1.0278** / **1.0177** | **1.0016** / **1.0180** | **1.0215** / **1.0211** |
| Initial load | 1 | 0.7954 | 0.9446 | 0.9525 | 0.9169 |
| Initial start | 1 | 0.9892 / 0.9697 | 0.9690 / 0.9688 | **1.2279** / **1.2275** | 0.8351 / 0.8412 |
| Initial load and start | 1 | 0.8868 / 0.8797 | 0.9569 / 0.9570 | **1.0911** / **1.0933** | 0.8715 / 0.8744 |
| Repeated load | 13 | **1.0041** | **1.0033** | **1.0159** | 0.9931 |
| First local start | 13 | **1.0151** / **1.0140** | **1.0248** / **1.0305** | 0.9696 / 0.9654 | **1.0199** / **1.0217** |
| Load and first start | 13 | **1.0090** / **1.0049** | **1.0036** / **1.0125** | 0.9838 / 0.9860 | **1.0100** / **1.0089** |
| Direct start | 21 | **1.0345** / **1.0386** | 0.9191 / 0.9053 | 0.9939 / 0.9914 | 0.9942 / **1.0037** |
| Direct exec | 155 | **1.0542** | **1.0087** | **1.0743** | **1.0003** |
| Direct build | 9 | 0.9398 | **1.0070** | 0.9776 | **1.0115** |

#### Two and four CPUs

Time is the ratio of trial to `bce4f53`. Host M gives millions of host instructions for **`bce4f53` / trial**. The first four time cells on each host show reply / exit, with instruction counts through exit. The database cases use two CPUs and a fresh PostgreSQL 16 Alpine server per pair member. Its counters cover all checks through cleanup.

| Interval | Pairs | arm64 time | Host M | x86-64 time | Host M |
|---|---:|---:|---:|---:|---:|
| 2 CPUs, echo | 7 | **1.0024** / 0.9987 | 802.04 / 803.06 | 0.9949 / 0.9944 | 801.12 / 800.53 |
| 2 CPUs, sums | 7 | 0.9950 / 0.9964 | 961.32 / 963.29 | 0.9921 / 0.9929 | 981.79 / 978.04 |
| 4 CPUs, echo | 7 | 0.9931 / 0.9949 | 939.54 / 939.36 | 0.9858 / 0.9884 | 929.81 / 928.40 |
| 4 CPUs, sums | 7 | 0.9243 / 0.9263 | 1115.37 / 1119.34 | 0.9988 / **1.0013** | 1143.97 / 1141.75 |
| 2 CPUs, startup | 7 | 0.9969 | 804.83 / 803.14 | 0.9925 | 802.58 / 801.84 |
| 2 CPUs, pinned arithmetic | 7 | **1.0462** | 34.97 / 35.34 | 0.8223 | 39.47 / 38.47 |
| 2 CPUs, atomics and migration | 7 | 0.9663 | 13.71 / 13.34 | 0.9798 | 12.93 / 12.66 |
| 2 CPUs, messages | 7 | 0.9435 | 30.23 / 26.75 | **1.1720** | 16.48 / 20.65 |
| 2 CPUs, LSE counters | 7 | 0.9936 | 12.25 / 11.69 | 0.9416 | 11.26 / 11.13 |
| 2 CPUs, messages with barriers | 7 | 0.9557 | 46.00 / 40.01 | **1.2543** | 21.40 / 32.33 |
| 2 CPUs, page sweep | 7 | **1.0604** | 693.88 / 698.96 | **1.2835** | 622.99 / 613.36 |
| 4 CPUs, startup | 7 | **1.0922** | 941.29 / 942.82 | **1.0053** | 931.33 / 929.07 |
| 4 CPUs, pinned arithmetic | 7 | 0.9662 | 67.80 / 67.27 | 0.9830 | 84.12 / 83.49 |
| 4 CPUs, atomics and migration | 7 | 0.9588 | 21.86 / 19.33 | **1.0084** | 18.32 / 18.94 |
| 4 CPUs, messages | 7 | 0.9848 | 54.30 / 50.86 | 0.9996 | 38.12 / 37.23 |
| 4 CPUs, LSE counters | 7 | 0.9484 | 15.57 / 15.69 | 0.9863 | 14.67 / 14.70 |
| 4 CPUs, messages with barriers | 7 | 0.9124 | 103.29 / 90.08 | **1.1365** | 42.29 / 42.06 |
| 4 CPUs, page sweep | 7 | 0.9501 | 1482.84 / 1509.74 | **1.0089** | 1466.27 / 1476.69 |
| PostgreSQL through cleanup | 7 | 0.9960 | 43764.51 / 43673.03 | 0.9999 | 45078.50 / 45105.24 |
| Mount | 7 | **1.0059** | — | 0.9848 | — |
| Bootstrap | 7 | **1.0087** | — | **1.0182** | — |
| Post-bootstrap | 7 | 0.9891 | — | 0.9996 | — |
| TCP ready | 7 | 0.9909 | — | 0.9985 | — |
| First SQL from launch | 7 | 0.9943 | — | **1.0001** | — |
| First login | 7 | **1.1291** | — | **1.0568** | — |
| Reconnect | 35 | **1.0070** | — | 0.9827 | — |
| Reconnect by server | 7 | 0.9876 | — | 0.9525 | — |

</details>

#### Checking exec and boot with longer controls

The [arm64 at `1cda2a5`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53127124917/job/164515149653) and [x86-64 at `25a386a`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53127361802/job/164516953571) jobs built [the previous release](https://github.com/kazhiramatsu/blood-linux/commit/2d787ea) and [the shared JIT release with the host topology report](https://github.com/kazhiramatsu/blood-linux/commit/63504bb) on the same runner per host. The latter has the CPU and machine code of `bce4f53`. Each job ran `sessions` and `boots` four ways. After one warmup pair, `sessions` measures 41 Alpine containers per side. Each machine runs one untimed command and 31 checked `/bin/echo ready` commands. Time covers one exec connection through exit. Instructions cover a batch including startup and warmup.

Each entry is a ratio of medians. The last column swaps which build runs first, so a value below one there favors the old build. **Bold** means the new release lost or tied. The two middle columns measure the variation when comparing a build with itself. Boot times cover reply / exit.

| Host and interval | Pairs | New / old | New / new | Old / old | Old / new |
|---|---:|---:|---:|---:|---:|
| arm64, direct exec | 1271 | 0.9971 | 1.0053 | 0.9962 | **0.9877** |
| arm64, first boot | 31 | 0.9966 / 0.9954 | 1.0116 / 1.0033 | 1.0085 / 1.0021 | **0.9899** / **0.9971** |
| arm64, boot with saved code | 61 | **1.0013** / **1.0045** | 1.0047 / 1.0102 | 1.0046 / 0.9913 | **0.9956** / **0.9969** |
| x86-64, direct exec | 1271 | 0.9990 | 0.9900 | 1.0224 | 1.0031 |
| x86-64, first boot | 31 | **1.0170** / **1.0158** | 1.0232 / 1.0245 | 1.0020 / 0.9981 | 1.0114 / 1.0068 |
| x86-64, boot with saved code | 61 | **1.0110** / **1.0043** | 0.9891 / 0.9770 | 0.9594 / 0.9670 | **0.9982** / 1.0016 |

On x86-64, the initial 5.42% exec loss did not recur. The new median was 0.10% and 0.31% faster in the two orders. The identical old builds differed by 2.24%. On arm64, the outcome changed with the order. Exec used 0.21–0.22% more host instructions per batch on arm64 and 0.26–0.27% more on x86-64. The 1,271 requests share 41 VM lifetimes, so treat batches as the independent unit.

First boot changed direction on each host. Boot with saved code through reply lost both ways on both hosts. The largest new / old loss across orders was 1.25% for arm64 exec and 1.70% for x86-64 first boot. Even the identical x86-64 builds varied more than these gaps. Before changing either path, repeat the comparison with identical builds as controls and check the extra work during first boot separately from the cost of loading saved code.

The guarded-loop candidate (`a3cee54`) leaves the single-CPU translator path unchanged. Checking `a3cee54` against `b5488b2` across `jit`, `boots` and `direct` in the [arm64 at `c4bd1ac`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138912120/job/164551968199) and [x86-64 at `4f61999`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138978072/job/164552605768) jobs won 17 of 33 intervals on each host. Host instruction ratios stayed within 0.15% (`0.9990` to `1.0015`) across every CPU workload, boot mode, direct operation and database run. On arm64, the worst repeated time ratio was `spawn` at 1.0265 (0.9991 instructions, 2/7 faster), while TCP ready was 0.9997, first SQL 0.9994 and direct exec 0.9852 (80/155 faster). On x86-64, the worst repeated time ratio was direct exec at 1.0189 (0.9997 instructions, 82/155 faster, paired median 0.9897), while TCP ready was 1.0000 and first SQL 0.9999.

### First shared JIT

The [arm64 job](https://github.com/kazhiramatsu/blood-linux/actions/runs/53107539751/job/164453959129) at `44d92a0` and [x86-64 job](https://github.com/kazhiramatsu/blood-linux/actions/runs/53107633294/job/164454840731) at `a077e17` each built [the previous machine](https://github.com/kazhiramatsu/blood-linux/commit/2d787ea) and the machine in [the first JIT change](https://github.com/kazhiramatsu/blood-linux/commit/9819aaf). The trial revisions supply the comparison workflow. Each job alternated seven pairs after warming both builds. Every trial started a fresh BusyBox guest and checked an echo or two simultaneous sums of 0 through 399. Each sum had to equal 79,800.

The columns show **previous / first JIT**. Time ends at the reply. Instructions include exit. The largest time ratio was 0.6779 on arm64 and 0.7535 on x86-64.

| Host and task | Time, ms | Host instructions, M | Time ratio | Faster pairs |
|---|---:|---:|---:|---:|
| arm64, 2 CPUs, echo | 315.00 / 202.45 | 2600.96 / 826.72 | 0.6427 | 7/7 |
| arm64, 2 CPUs, sums | 609.35 / 222.95 | 8861.65 / 1031.30 | 0.3659 | 7/7 |
| arm64, 4 CPUs, echo | 341.17 / 231.30 | 2741.76 / 966.83 | 0.6779 | 7/7 |
| arm64, 4 CPUs, sums | 642.01 / 251.40 | 9045.67 / 1177.71 | 0.3916 | 7/7 |
| x86-64, 2 CPUs, echo | 279.09 / 201.37 | 2408.68 / 827.21 | 0.7215 | 7/7 |
| x86-64, 2 CPUs, sums | 551.09 / 228.31 | 8278.33 / 1041.71 | 0.4143 | 7/7 |
| x86-64, 4 CPUs, echo | 305.42 / 230.14 | 2533.91 / 956.60 | 0.7535 | 7/7 |
| x86-64, 4 CPUs, sums | 579.42 / 255.11 | 8437.04 / 1206.54 | 0.4403 | 7/7 |

A separate probe at `696ae57` switched the dispatcher in one shared build. The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53107178089/job/164452861792) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53107178089/job/164452861945) jobs ran 262,144 checked arithmetic iterations per child. With two CPUs the JIT took 0.1057 and 0.1013 times the interpreter time respectively. The four-CPU atomic counter and migration probe regressed to 1.0896 and 1.3598. Each exclusive access returned to the shared emulator. Two-CPU atomics on x86-64 also missed at 1.0039.

<details>
<summary>Container comparisons with the first JIT, before native shared atomics</summary>

The [arm64 at `362b2d0`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53107964840/job/164455285954) and [x86-64 at `362b2d0`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53107964840/job/164455286241) jobs used the first translator with the [Alpine](#multi-cpu-container-comparisons) and [database](#postgresql-with-two-cpus) protocols below. Ratios compare blood-linux with the named engine inside each job. Alpine cells give reply / exit. The direct interface won all eight Alpine intervals on both hosts. The Docker CLI missed all eight on arm64. Native arm64 Docker was unavailable on x86-64.

| Host and comparison | 2 CPUs, echo | 2 CPUs, sums | 4 CPUs, echo | 4 CPUs, sums | Worst |
|---|---:|---:|---:|---:|---:|
| arm64 vs go-linux | 0.2622 / 0.2676 | 0.2633 / 0.2689 | 0.2410 / 0.2461 | 0.2607 / 0.2665 | 0.2689 |
| arm64 vs Docker | 2.7676 / 2.1303 | 2.9703 / 2.2160 | 3.1226 / 2.3884 | 3.3103 / 2.4468 | 3.3103 |
| x86-64 vs go-linux | 0.3232 / 0.3264 | 0.3032 / 0.3064 | 0.2990 / 0.3021 | 0.2915 / 0.2946 | 0.3264 |

On arm64 all four PostgreSQL intervals missed against both engines. On x86-64 only reconnect won against go-linux. The worst ratio for each interface and host came from the database.

| Host and comparison | TCP ready | Launch to SQL | First login | Reconnect | Worst |
|---|---:|---:|---:|---:|---:|
| arm64 vs go-linux | 1.2480 | 1.2536 | 1.3643 | 1.1955 | 1.3643 |
| arm64 vs Docker | 10.7998 | 10.7536 | 8.4578 | 3.2599 | 10.7998 |
| x86-64 vs go-linux | 1.0603 | 1.0631 | 1.3666 | 0.6770 | 1.3666 |

</details>

### Measured changes to shared execution

Each change below has its own comparison. Each job built both machines, alternated seven pairs of trials and checked the results. The first column names the baseline and links to each retained source change. The Actions links include the candidate revision, which also supplies that trial's workflow. Each cell shows **time ratio / host instruction ratio** for the candidate relative to its baseline. The PostgreSQL column covers a fresh two-CPU server through cleanup. A dash means the job measured only the CPU probes. Ratios from different jobs cannot be multiplied to predict the final result.

- Single-register exclusives let pinned workers increment the same counter without an emulator call for each load and store. The next change used native acquire and release operations to pass a payload between CPUs. Every pair improved on each host for the targeted probe.
- The 24 MiB sweep targets page walks. Each worker faults in 6,144 private pages, updates one word per page on 64 passes and verifies the results. The walk checks permissions, physical bounds and writable aliases of translated code. It reduced host instructions by 19–24% on this input. The shell and database trials show why this gain cannot be applied to every workload.
- Revalidating only the translated lines of a code page reduced database time in all seven pairs on each host. Four-CPU migration slowed on both hosts. Check that probe separately when changing code reuse.
- Each worker in the LSE probe uses `LDADDAL` and `CASAL` 1,024 times. The parent checks both final counters and the sum of the previous values. The barrier probe repeats the message test with relaxed access and explicit `DMB` instructions. Both probes improved in every pair at both CPU counts on both hosts.
- For stores that cross a page boundary, the dispatcher checks whether either physical frame holds translated code. It avoids retiring all translations on a read or a checked store to two data frames. Launch to first SQL improved in all seven pairs on each host. The x86-64 first login lost by 1.63%. The two-CPU arithmetic time ratio was 1.2445 on 1.0011 times the host instructions. Its median of per-pair time ratios was 1.0376.
- **Discarded** the experiment that let the emulator run the rest of the slice when a block exceeded the remaining budget. It had to discard cached mappings after each such handoff. The first SQL took longer in all seven pairs on both hosts. The [budget test](cpu/test/test.c) checks the remaining count at a linked block boundary, including a budget that ends just before a syscall.
- Returning `FAULT_EVENT` and `SYSCALL_EVENT` directly on the shared slow path (`73cdc18`) avoids falling into `prepare_step()` on unmapped/non-executable code pages, `SVC`, and faulting first accesses of coalesced memory runs (`size >= 4096`). Previously each coalesced copy-on-write write fault set `STALE = 1`, invalidating all 4,096 code pages and unlinking every cross-page branch before single-stepping into the Wasm emulator. In paired seven-server PostgreSQL runs against `41fecb4`, launch to first SQL dropped 14.2% on arm64 and 12.5% on x86-64 (7/7 faster on both), through-cleanup host instructions dropped 9.8% / 9.2%, and arm64 first login dropped 27.2% (7/7 faster). In the separate `smp-pairs` run on arm64, two-CPU BusyBox sums regressed to 1.1113 (1/7 faster, 1.0028 instructions) while four-CPU sums and both x86-64 two-CPU shell checks improved.
- **Discarded** relaxing the `closed` load in `admitted()` and the initial CAS read in `machine/ram.c` (`00f8a57` vs `1b6c60a`). Although arm64 four-CPU shell sums improved to 0.8609 (7/7 faster) and arm64 PostgreSQL through cleanup shaved 0.56% (0.9944, 0.9926 instructions), x86-64 `reconnect by database` regressed across two independent runs (1.0303 with 1/7 faster in `53235622008` and 1.0142 with 0/7 faster in `53237294401`; both x86-64 runners lacked counters) and x86-64 through cleanup stayed slightly slower (1.0011 and 1.0009).
- Replacing `ldar` with a plain `ldr` for the shared JIT epoch poll on arm64 ([`b085fca`](https://github.com/kazhiramatsu/blood-linux/commit/b085fca) from `1b6c60a`, `aa1aa61` candidate; x86-64 unchanged) preserves acquire semantics because `wasm2blood_guest_shared()` reloads `EPOCH` with `__ATOMIC_ACQUIRE` before retrying. On arm64, two-CPU fixed work dropped 7.8% (0.9219, 7/7 faster on identical host instructions), four-CPU release and acquire dropped 12.1% (0.8794, 5/7), and first PostgreSQL login dropped 22.1% (0.7792, paired 0.9387, 6/7) while through cleanup was nearly flat (1.0032, paired 0.9933, 4/7, 1.0012 instructions).
- Polling shared JIT interrupts, exclusive-RAM requests and epochs only on backward (`to <= pc`), cross-page (`to >> 12 != pc >> 12`) and indirect (`BR`/`BLR`/`RET`) edges ([`e445718`](https://github.com/kazhiramatsu/blood-linux/commit/e445718) from `b085fca`, `2afa249` candidate) removes `poll()` from strictly forward in-page edges without changing block `STARTS_AT` entries for `take_care()`. Six multi-threaded loop interruption modes (unconditional, guarded, backward `cbnz` and `b.ne`, indirect `br`, and cross-page) are tested against `closed`, `IRQ` and `EPOCH` in [cpu/test/test.c](cpu/test/test.c). PostgreSQL through cleanup dropped 9.12% on arm64 (0.9088, 7/7, 0.8967 instructions / −4.08 B) and 3.43% on x86-64 (0.9657, 7/7, 0.9176 instructions / −3.37 B), and reconnect by database improved on both hosts (0.9531 7/7 on arm64, 0.9785 6/7 on x86-64). Arm64 first connection median swung up to 1.1213 (paired 0.9472, 4/7) due to per-CPU translation cache state, and mount edged up slightly on both hosts (1.0120 and 1.0052).
- Running shared RAM atomic RMW and CAS directly in C at fixed widths ([`3b0387f`](https://github.com/kazhiramatsu/blood-linux/commit/3b0387f) from `e445718`, `697bceb` candidate) replaces the `wasm2blood_update_ram()` Blood closure callback with `wasm2blood_rmw_{1,2,4,8}` and `wasm2blood_cas_{1,2,4,8}` while keeping aligned 8-byte lanes, `seq_cst` ordering and ASan/UBSan/TSan coverage in [cpu/shared/stress.c](cpu/shared/stress.c). Host instructions through PostgreSQL cleanup fell 2.88% on arm64 (0.9712, −1.02 B) and 2.83% on x86-64 (0.9717, −1.06 B). On x86-64 every PostgreSQL stage improved across both runs (`53270638517` with counters and `53249328213` without), including mount (−3.6% / −4.5%) and first connection (−19.2% / −4.2%), and BusyBox boot and workers dropped 8.6–13.4% (`53249332504`, no counters). On arm64 mount improved 2.4% (7/7) and the two-CPU 24 MiB page sweep improved 8.1% (0.9188, 7/7, 0.9135 instructions), while through cleanup was flat (1.0005, 3/7) and four-CPU boot regressed to 1.0739 (2/7) despite 4.9% fewer instructions.

| Change and baseline | Trial | Probe | 2 CPUs | 4 CPUs | PostgreSQL, 2 CPUs |
|---|---|---|---:|---:|---:|
| [Single-register exclusives](https://github.com/kazhiramatsu/blood-linux/commit/df627ee) from `362b2d0` | [arm64 at `2633304`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53108752325/job/164457716089) | atomics and migration | 0.5718 / 0.2389 | 0.4944 / 0.1161 | — |
| [Single-register exclusives](https://github.com/kazhiramatsu/blood-linux/commit/df627ee) from `362b2d0` | [x86-64 at `9c57edd`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53108796689/job/164458182119) | atomics and migration | 0.5796 / 0.2523 | 0.5842 / 0.1883 | — |
| [Acquire and release](https://github.com/kazhiramatsu/blood-linux/commit/31f9fdf) from `2633304` | [arm64 at `a2ec5e3`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53109580040/job/164460297699) | release and acquire | 0.4562 / 0.1806 | 0.5421 / 0.1724 | 0.9819 / 0.9604 |
| [Acquire and release](https://github.com/kazhiramatsu/blood-linux/commit/31f9fdf) from `2633304` | [x86-64 at `cd3b64e`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53109617652/job/164460410244) | release and acquire | 0.2814 / 0.1179 | 0.4828 / 0.1459 | 0.9877 / 0.9679 |
| [Shared page walks](https://github.com/kazhiramatsu/blood-linux/commit/9b3f4a8) from `85149c3` | [arm64 at `a0cac1b`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53111695672/job/164466875175) | 24 MiB page sweep | 0.8285 / 0.7642 | 0.9717 / 0.8068 | — |
| [Shared page walks](https://github.com/kazhiramatsu/blood-linux/commit/9b3f4a8) from `85149c3` | [x86-64 at `e2501a7`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53111766889/job/164470715100) | 24 MiB page sweep | 0.8642 / 0.7557 | 0.9766 / 0.7860 | — |
| [Shared page walks](https://github.com/kazhiramatsu/blood-linux/commit/9b3f4a8) from `85149c3` | [arm64 at `77c5c17`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53110459665/job/164462999946) | Shell sums | 1.0049 / 0.9955 | 0.9999 / 1.0010 | 1.0024 / 0.9957 |
| [Shared page walks](https://github.com/kazhiramatsu/blood-linux/commit/9b3f4a8) from `85149c3` | [x86-64 at `fb21aa0`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53110503157/job/164464780396) | Shell sums | 0.9910 / 0.9970 | 0.9983 / 0.9999 | 0.9954 / 0.9964 |
| [Code validation](https://github.com/kazhiramatsu/blood-linux/commit/228f9f7) from `77c5c17` | [arm64 at `1b3ad13`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53111047954/job/164464842464) | Shell sums | 0.9947 / 0.9764 | 1.0012 / 0.9812 | 0.9303 / 0.8294 |
| [Code validation](https://github.com/kazhiramatsu/blood-linux/commit/228f9f7) from `77c5c17` | [x86-64 at `3f9eac2`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53111102308/job/164465421708) | Shell sums | 0.9869 / 0.9763 | 0.9946 / 0.9820 | 0.9073 / 0.8247 |
| [LSE](https://github.com/kazhiramatsu/blood-linux/commit/a1382b0) from `1b3ad13` | [arm64 at `4d58d1c`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53112626240/job/164469739340) | LSE add and compare | 0.6602 / 0.3120 | 0.5796 / 0.1535 | 1.0230 / 1.0026 |
| [LSE](https://github.com/kazhiramatsu/blood-linux/commit/a1382b0) from `1b3ad13` | [x86-64 at `4d58d1c`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53112626240/job/164469738989) | LSE add and compare | 0.5866 / 0.3239 | 0.5590 / 0.1530 | 0.9901 / 1.0004 |
| [Data memory barriers](https://github.com/kazhiramatsu/blood-linux/commit/7c4231d) from `4d58d1c` | [arm64 at `6d62290`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53112843304/job/164470408326) | data memory barriers | 0.3853 / 0.1732 | 0.3729 / 0.1605 | 0.9616 / 0.9009 |
| [Data memory barriers](https://github.com/kazhiramatsu/blood-linux/commit/7c4231d) from `4d58d1c` | [x86-64 at `6d62290`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53112843304/job/164470408457) | data memory barriers | 0.2300 / 0.0956 | 0.2905 / 0.0923 | 0.9367 / 0.9141 |
| [Split data accesses](https://github.com/kazhiramatsu/blood-linux/commit/ab69130) from `6d62290` | [arm64 at `ca7f4b0`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53114135530/job/164474436689) | Shell sums | 1.0033 / 0.9997 | 1.0052 / 0.9935 | 0.9622 / 0.9346 |
| [Split data accesses](https://github.com/kazhiramatsu/blood-linux/commit/ab69130) from `6d62290` | [x86-64 at `5e25395`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53114334600/job/164475500925) | Shell sums | 0.9989 / 0.9885 | 0.9997 / 0.9961 | 0.9510 / 0.9314 |
| Partial blocks (discarded) from `ca7f4b0` | [arm64 at `f365ea1`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53114763970/job/164476416021) | Shell sums | 0.9941 / 1.0049 | 1.1016 / 1.0051 | 1.0439 / 1.0326 |
| Partial blocks (discarded) from `ca7f4b0` | [x86-64 at `f365ea1`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53114763970/job/164476415758) | Shell sums | 0.9935 / 0.9957 | 0.9996 / 1.0077 | 1.0357 / 1.0274 |
| [Direct slow-path faults](https://github.com/kazhiramatsu/blood-linux/commit/73cdc18) from `41fecb4` | [arm64 `smp-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53157547049/job/164610479912) / [`smp-db-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53157535244/job/164610440559) | Shell sums & DB | 1.1113 / 1.0028 | 0.9982 / 1.0001 | 0.8628 / 0.9018 |
| [Direct slow-path faults](https://github.com/kazhiramatsu/blood-linux/commit/73cdc18) from `41fecb4` | [x86-64 `smp-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53157550144/job/164610487928) / [`smp-db-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53157538307/job/164610450625) | Shell sums & DB | 0.9904 / 0.9887 | 1.0049 / 0.9976 | 0.8773 / 0.9081 |
| Relaxed closed / CAS load (discarded) from `1b6c60a` | [arm64 `smp-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53235624537/job/164858819926) / [`smp-db-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53235619670/job/164858803327) | Shell sums & DB | 1.0844 / 0.9882 | 0.8609 / 0.9821 | 0.9944 / 0.9926 |
| Relaxed closed / CAS load (discarded) from `1b6c60a` | [x86-64 `smp-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53235627153/job/164858828481) / [`smp-db-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53235622008/job/164858811766) / [repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/53237294401/job/164864177654) | Shell sums & DB | 0.9945 / 0.9943 | 1.0114 / 0.9981 | 1.0011 / — (repeat 1.0009 / —) |
| [Plain arm64 epoch load](https://github.com/kazhiramatsu/blood-linux/commit/b085fca) from `1b6c60a` | [arm64 `smp-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53244351199/job/164886736934) / [`smp-db-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53244348148/job/164886728501) | Fixed work & DB | 0.9219 / 1.0001 | 0.9597 / 0.9991 | 1.0032 / 1.0012 |
| [Backward and indirect polls](https://github.com/kazhiramatsu/blood-linux/commit/e445718) from `b085fca` | [arm64 `smp-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53246462010/job/164893549820) / [`smp-db-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53246456865/job/164893534705) | Shell sums & DB | 0.9895 / 0.9622 | 1.0041 / 0.9779 | 0.9088 / 0.8967 |
| [Backward and indirect polls](https://github.com/kazhiramatsu/blood-linux/commit/e445718) from `b085fca` | [x86-64 `smp-pairs` repeat](https://github.com/kazhiramatsu/blood-linux/actions/runs/53247732753/job/164897623517) / [`smp-db-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53246459576/job/164893543444) | Shell sums & DB | 0.9891 / — | 0.9713 / — | 0.9657 / 0.9176 |
| [Direct C RMW and CAS](https://github.com/kazhiramatsu/blood-linux/commit/3b0387f) from `e445718` | [arm64 `smp-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53249330283/job/164902719815) / [`smp-db-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53249325959/job/164902706052) | Shell sums & DB | 0.9929 / 0.9486 | 0.9801 / 0.9564 | 1.0005 / 0.9712 |
| [Direct C RMW and CAS](https://github.com/kazhiramatsu/blood-linux/commit/3b0387f) from `e445718` | [x86-64 `smp-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53249332504/job/164902727079) / [`smp-db-pairs`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53270638517/job/164970220376) | Shell sums & DB | 0.8950 / — | 0.9143 / — | 0.9880 / 0.9717 |

<details>
<summary>Other measurements that tied or regressed in each trial</summary>

These are time ratios of medians rounded to four decimal places. A value of 1.0000 counts as a tie here. Echo and sums start a fresh BusyBox machine. Their intervals end at the reply unless marked exit. Exit ratios use the logged medians rounded to hundredths of a millisecond. Startup ends at the topology check. Arithmetic, migration, messages, LSE, barriers and the page sweep use a running machine. The remaining names refer to PostgreSQL. Reconnect pools the connections, while reconnect by database compares the per-server medians.

| Trial | arm64 | x86-64 |
|---|---|---|
| Single-register exclusives (atomics and migration) | 4 CPU echo exit 1.0022 | 4 CPU echo 1.0004, 4 CPU arithmetic 1.0002 |
| Acquire and release (release and acquire) | 2 CPU echo 1.0010, 2 CPU sums 1.0019, 4 CPU echo 1.0040, 4 CPU sums 1.0012, 2 CPU arithmetic 1.0384, 2 CPU migration 1.0255, 4 CPU startup 1.0022, reconnect by database 1.0164, 2 CPU echo exit 1.0027, 2 CPU sums exit 1.0018, 4 CPU echo exit 1.0022 | 2 CPU sums 1.0014, 4 CPU echo 1.0000, 4 CPU sums 1.0054, 2 CPU startup 1.0022, mount 1.0216, reconnect by database 1.0156, 2 CPU sums exit 1.0022, 4 CPU sums exit 1.0050 |
| Shared page walks (24 MiB page sweep) | All faster | All faster |
| Shared page walks (shell sums) | 2 CPU sums 1.0049, 2 CPU startup 1.0031, 2 CPU arithmetic 1.0555, 2 CPU migration 1.0205, 2 CPU messages 1.0514, 4 CPU startup 1.0003, 4 CPU migration 1.0457, through cleanup 1.0024, mount 1.0014, initdb post-bootstrap 1.0036, first login 1.0025, 2 CPU sums exit 1.0022, 4 CPU echo exit 1.0010 | 2 CPU echo 1.0036, 4 CPU echo 1.0028, 2 CPU messages 1.0588, 4 CPU startup 1.0026, 4 CPU arithmetic 1.0212, 4 CPU messages 1.0894, mount 1.0008, initdb post-bootstrap 1.0038, first login 1.0124, 2 CPU echo exit 1.0043, 4 CPU echo exit 1.0032 |
| Code validation (shell sums) | 4 CPU sums 1.0012, 2 CPU arithmetic 1.0178, 4 CPU migration 1.1908, 4 CPU messages 1.0941 | 4 CPU echo 1.0058, 4 CPU migration 1.4139, 4 CPU messages 1.0114, 4 CPU echo exit 1.0051 |
| LSE (LSE add and compare) | 2 CPU echo 1.0003, 2 CPU sums 1.0029, 4 CPU echo 1.0939, 2 CPU startup 1.1015, 2 CPU arithmetic 1.0006, 2 CPU migration 1.0258, 4 CPU arithmetic 1.0183, 4 CPU migration 1.0628, 4 CPU messages 1.0064, through cleanup 1.0230, mount 1.0242, initdb bootstrap 1.0101, initdb post-bootstrap 1.0103, TCP ready 1.0200, launch to SQL 1.0252, first login 1.2860, 4 CPU echo exit 1.0912 | 2 CPU echo 1.0062, 2 CPU sums 1.0125, 4 CPU sums 1.0031, 2 CPU migration 1.0006, 4 CPU startup 1.0070, 4 CPU arithmetic 1.0012, 4 CPU migration 1.3526, 4 CPU messages 1.0840, mount 1.0061, initdb bootstrap 1.0071, 2 CPU echo exit 1.0105, 2 CPU sums exit 1.0137, 4 CPU sums exit 1.0047 |
| Data memory barriers (data memory barriers) | 2 CPU startup 1.0039, 2 CPU arithmetic 1.0407, 2 CPU LSE 1.0242, 4 CPU startup 1.0029, 4 CPU arithmetic 1.0056, 4 CPU migration 1.1036, 4 CPU messages 1.0505, 4 CPU LSE 1.0155, reconnect 1.0002 | 2 CPU echo 1.0019, 2 CPU sums 1.0147, 4 CPU echo 1.0014, 4 CPU sums 1.0035, 2 CPU arithmetic 1.2585, 2 CPU migration 1.0195, 4 CPU arithmetic 1.3016, 4 CPU messages 1.1611, 2 CPU sums exit 1.0129, 4 CPU echo exit 1.0007, 4 CPU sums exit 1.0023 |
| Split data accesses (shell sums) | 2 CPU sums 1.0033, 4 CPU echo 1.0003, 4 CPU sums 1.0052, 2 CPU startup 1.0027, 2 CPU arithmetic 1.0007, 2 CPU migration 1.0163, 2 CPU messages 1.0109, 2 CPU 24 MiB page sweep 1.0168, 4 CPU startup 1.0017, 4 CPU arithmetic 1.0195, 4 CPU migration 1.0137, 4 CPU messages 1.0492, 4 CPU LSE 1.0300, 4 CPU 24 MiB page sweep 1.0140, 2 CPU sums exit 1.0048, 4 CPU echo exit 1.0002, 4 CPU sums exit 1.0056 | 2 CPU arithmetic 1.2445, 4 CPU messages 1.0087, 4 CPU LSE 1.0556, 4 CPU barriers 1.0421, 4 CPU 24 MiB page sweep 1.0084, first login 1.0163, 4 CPU sums exit 1.0016 |
| Partial blocks (discarded) | 2 CPU echo 1.0048, 4 CPU echo 1.0080, 4 CPU sums 1.1016, 2 CPU arithmetic 1.0688, 2 CPU LSE 1.0332, 2 CPU barriers 1.0858, 4 CPU startup 1.0954, 4 CPU arithmetic 1.0477, 4 CPU migration 1.1130, 4 CPU barriers 1.0156, through cleanup 1.0439, initdb bootstrap 1.1119, initdb post-bootstrap 1.0567, TCP ready 1.0511, launch to SQL 1.0458, reconnect 1.0021, reconnect by database 1.0152, 2 CPU echo exit 1.0054, 4 CPU echo exit 1.0045, 4 CPU sums exit 1.0949 | 2 CPU echo 1.0116, 4 CPU echo 1.0218, 2 CPU startup 1.0071, 2 CPU migration 1.0148, 2 CPU 24 MiB page sweep 1.0358, through cleanup 1.0357, initdb bootstrap 1.1100, initdb post-bootstrap 1.0377, TCP ready 1.0357, launch to SQL 1.0373, first login 1.1128, reconnect 1.0091, reconnect by database 1.0169, 2 CPU echo exit 1.0108, 4 CPU echo exit 1.0166 |
| Direct slow-path faults (`73cdc18`) | 2 CPU echo exit 1.0024, 2 CPU sums 1.1113, 2 CPU sums exit 1.1121, 2 CPU startup 1.0016, 2 CPU arithmetic 1.0168, 2 CPU migration 1.0209, 2 CPU LSE 1.0385, 2 CPU barriers 1.0147, 2 CPU fixed work 1.0128, 4 CPU migration 1.0799, 4 CPU LSE 1.0324, 4 CPU 24 MiB page sweep 1.0174, 4 CPU fixed work 1.0180, mount 1.0152 | 4 CPU sums 1.0049, 4 CPU sums exit 1.0100, 2 CPU arithmetic 1.1635, 2 CPU migration 1.0156, 2 CPU LSE 1.0040, 4 CPU migration 1.0434, 4 CPU release and acquire 1.2008, 4 CPU barriers 1.0519, 4 CPU 24 MiB page sweep 1.0031, 4 CPU fixed work 1.0324 |
| Relaxed closed / CAS load (discarded, `00f8a57`) | 2 CPU sums 1.0844, 2 CPU sums exit 1.0821, 2 CPU startup 1.0858, 2 CPU arithmetic 1.0139, 4 CPU migration 1.0515, 4 CPU fixed work 1.0116 (all DB intervals faster) | 2 CPU echo 1.0024, 2 CPU echo exit 1.0040, 4 CPU echo 1.0068, 4 CPU echo exit 1.0121, 4 CPU sums 1.0114, 4 CPU sums exit 1.0046, 2 CPU startup 1.1199, 2 CPU migration 1.0253, 2 CPU release and acquire 1.1036, 2 CPU barriers 1.0285, 4 CPU startup 1.0022, 4 CPU migration 1.1028, 4 CPU LSE 1.0462, 4 CPU 24 MiB page sweep 1.0075; DB run 1: through cleanup 1.0011, initdb bootstrap 1.0107, reconnect 1.0303, reconnect by database 1.0303; DB repeat: through cleanup 1.0009, first login 1.0721, reconnect 1.0059, reconnect by database 1.0142 |
| Plain arm64 epoch load (`b085fca`) | 4 CPU echo 1.0001, 4 CPU echo exit 1.0020, 2 CPU sums exit 1.0018, 4 CPU sums 1.0004, 2 CPU barriers 1.0224, 2 CPU 24 MiB page sweep 1.0195, 4 CPU startup 1.0006, 4 CPU 24 MiB page sweep 1.0016, through cleanup 1.0032, initdb post-bootstrap 1.0060, TCP ready 1.0001, launch to SQL 1.0024, reconnect 1.0002 | — (arm64-only change) |
| Backward and indirect polls (`e445718`) | 2 CPU echo 1.0080, 2 CPU echo exit 1.0036, 4 CPU sums 1.0041, 4 CPU sums exit 1.0058, 2 CPU startup 1.0041, 2 CPU barriers 1.0865, 4 CPU startup 1.0063, 4 CPU release and acquire 1.1276, mount 1.0120, first login 1.1213 | `smp-pairs` repeat: 2 CPU arithmetic 1.2786, 2 CPU fixed work 1.0228, 4 CPU migration 1.0271, 4 CPU barriers 1.0095, 4 CPU 24 MiB page sweep 1.0083, 4 CPU fixed work 1.0126 (initial counterless `smp-pairs` `53246464536` also missed 2 CPU echo 1.0055, 2 CPU sums 1.0198, 4 CPU sums 1.0066); DB: mount 1.0052 |
| Direct C RMW and CAS (`3b0387f`) | 4 CPU echo 1.0739, 4 CPU echo exit 1.0790, 2 CPU arithmetic 1.0127, 2 CPU release and acquire 1.0341, 2 CPU barriers 1.0108, 2 CPU fixed work 1.0031, 4 CPU migration 1.1843, 4 CPU LSE 1.0353, 4 CPU barriers 1.0311, through cleanup 1.0005, first login 1.0062, reconnect 1.0069 | 2 CPU arithmetic 1.2085, 2 CPU migration 1.2051, 2 CPU release and acquire 1.0172, 2 CPU barriers 1.0156, 4 CPU release and acquire 1.2946, 4 CPU LSE 1.0232, 4 CPU barriers 1.3234 (all DB intervals faster in both `53270638517` and `53249328213`) |

</details>

An [instrumented arm64 run](https://github.com/kazhiramatsu/blood-linux/actions/runs/53111483189/job/164466206704) and [x86-64 run](https://github.com/kazhiramatsu/blood-linux/actions/runs/53111483189/job/164466206970) at `1dc6233` counted the instructions passed back to the emulator during `smp-postgres`. In the first launch on a new volume, data barriers accounted for 912,930 of 1,026,143 single steps on arm64 and 912,840 of 1,025,194 on x86-64. These counts stop at the last batch of 512 entries per CPU. They motivated native `DMB`. The paired barrier jobs above include the effect on time.

At `6d62290`, the same two barrier jobs collected CPU samples in three fresh databases after the timing runs. During post-bootstrap, code validation accounted for 9.81% of the arm64 samples and 10.57% of the x86-64 samples. Translation accounted for 5.77% and 7.11%. Symbols were unresolved in 57.46% and 57.29%. Those samples cannot all be attributed to generated code. A [diagnostic x86-64 job](https://github.com/kazhiramatsu/blood-linux/actions/runs/53113904596/job/164473707407) at `eec2712` counted 77,292 requests to revalidate code on the first server. Of these, 27,796 followed loads and 49,338 followed stores. It also counted 24,171 writes that crossed pages.

A [repeat with three loop lengths on x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53114297596/job/164475265125) at `e4a8212` compared the barrier change with `4d58d1c`. With 262,144 iterations per child, the two- and four-CPU arithmetic time ratios were 0.9853 and 0.9887. The previous regression did not reproduce at this length. At 1,024 iterations both lost (1.0270 and 1.0243). At 2,097,152 iterations two CPUs took 0.9885 and four took 1.0902. The four-CPU long case lost six of seven pairs. The two message tests using barriers still won every pair (0.2555 and 0.2655). Further measurements should separate the fixed cost of process setup from loop execution and record how long each of the four workers is runnable but off CPU.

Other misses in that repeat were the two- and four-CPU echo (1.0088 and 1.0174), four-CPU sums (1.0003), two-CPU startup (1.0035), two- and four-CPU migration (1.0061 and 1.1642), four-CPU acquire/release messages (1.0446) and two- and four-CPU LSE counters (1.0168 and 1.0288).

An [x86-64 repeat of the split-access change](https://github.com/kazhiramatsu/blood-linux/actions/runs/53116507089/job/164482063977) at `515616d` compared with `6d62290`. The job changed the calculation and its expected result together and ran 21 alternating pairs at each length. Each pair ran identical guest code on the two revisions. Times and host instructions show **before / after**.

| Iterations per child | CPUs | Time, ms | Host instructions, M | Ratio of medians | Median paired ratio | Faster |
|---:|---:|---:|---:|---:|---:|---:|
| 1,024 | 2 | 2.45 / 2.40 | 12.14 / 12.17 | 0.9772 | 1.0087 | 10/21 |
| 1,024 | 4 | 5.40 / 5.39 | 30.80 / 31.10 | 0.9982 | 0.9988 | 11/21 |
| 262,144 | 2 | 4.29 / 4.21 | 41.18 / 40.74 | 0.9808 | 1.0028 | 10/21 |
| 262,144 | 4 | 8.15 / 8.12 | 88.89 / 88.75 | 0.9967 | 1.0159 | 9/21 |
| 2,097,152 | 2 | 17.67 / 12.34 | 235.14 / 235.20 | 0.6984 | 0.9892 | 11/21 |
| 2,097,152 | 4 | 23.75 / 23.20 | 478.12 / 477.30 | 0.9768 | 0.9796 | 13/21 |

The two-CPU slowdown at the normal loop length did not repeat. The large apparent gain at the longest length won only 11 of 21 pairs on two CPUs. Treat both as inconclusive. The four-CPU startup check lost at all three lengths (1.0901, 1.0048, 1.0026 in increasing order). The two-CPU startup check lost at the longest length (1.0082). Startup ends before the calculation runs.

The shared sampler now records a temporary address range for each guest JIT. This identifies generated code even when the host has no symbols for it. A [test on arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53115595547/job/164479012559) and [on x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53115595547/job/164479012460) at `cbde429` verified attribution with the partial-block experiment still enabled. The [current breakdown](#where-the-shared-machine-spends-time) uses single stepping at those boundaries.

### Conditional exits in the shared JIT

We kept the [loop-specific change](https://github.com/kazhiramatsu/blood-linux/commit/a3cee54). On the long, fixed workload it reduced both elapsed time and host instructions with two and four CPUs on both hosts. The short arithmetic and synchronization results depended more on the runner. The [first-login measurements](#the-first-postgresql-connection) separate database work from the CPU tests.

#### Extending a block past a forward branch

The shared JIT normally starts another block at a conditional branch. Every block entry checks the remaining budget, pending interrupts, shared RAM requests and the code epoch. For a small loop with a conditional exit at its head and a jump back at its end, the CPU can do all those checks twice per iteration. Keeping the untaken path in the same block removes one set of checks. The taken path refunds the unused instruction budget before its jump. The back edge always checks the budget and polls again.

The first experiment extended up to four forward branches per block on the same page, stopping at an existing fallthrough entry or the 64-instruction limit. The [standalone CPU program](harness/programs/enter.c) verifies the results. The separate PostgreSQL run checks authentication, the first SQL statement, five reconnects, wrong-password rejection, reads and writes and shutdown. Each run alternates the two revisions in a single job. The figures below use **previous JIT / trial JIT**. Host M means millions of host instructions. The wins and highest time ratio include both reply and exit for the shell tests.

- The **check** compared `bce4f53` with the broader rule in the [arm64 at `fc91fd8`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53128737007/job/164520184768) and [x86-64 at `fe63ae0`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53129152938/job/164523137094) jobs. Each ran seven pairs per workload.
- The **repeat** compared the same rule with `b5488b2` in the [arm64 at `9c51527`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53130993072/job/164527245305) and [x86-64 at `9c51527`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53130993072/job/164527245574) jobs. It used 24 pairs per CPU workload and 18 pairs of new databases per host. It added a longer test with four workers doing 16,777,216 updates in total, pinned to two or four CPUs. Each server uses two CPUs, 1 GiB and a fresh PostgreSQL 16 Alpine directory. The two CPU counts in the longer test use different machines. See [fixed work in one guest](#fixed-work-on-one-two-and-four-cpus) for the separate placement test.

| Test | Host | First SQL, ms | Faster | Through cleanup, ms | Host M | Wins | Highest time ratio |
|---|---|---:|---:|---:|---:|---:|---|
| Check | arm64 | 8107.95 / 8052.08 | 5/7 | 8621.17 / 8566.31 | 43791.34 / 42393.12 | 18/31 | First login (1.2225) |
| Check | x86-64 | 5626.17 / 5699.41 | 2/7 | 5941.94 / 6014.53 | 45118.55 / 44338.69 | 16/31 | 4 CPUs, messages with barriers (1.0930) |
| Repeat | arm64 | 8453.99 / 8452.45 | 10/18 | 8980.55 / 9005.25 | 43804.08 / 42466.55 | 22/33 | First login (1.1586) |
| Repeat | x86-64 | 5751.96 / 5808.97 | 6/18 | 6125.26 / 6192.77 | 45074.13 / 44394.34 | 17/33 | Post-bootstrap (1.0130) |

The initial **20.40%** reduction was for the short pinned calculation at two CPUs on x86-64. Time fell from 4.3242 to 3.4421 ms and host instructions from 38.86 to 32.64 M. The trial won six of seven pairs. Launch to first SQL took 1.30% longer and won two of seven. In the repeat, the corresponding time ratios were 0.8146 (18 of 24 faster) and 1.0099 (6 of 18 faster). Both comparisons used the JIT on each side. Most of the x86-64 SQL delay was already visible at TCP readiness (5,564.14 / 5,625.20 ms in the check and 5,687.77 / 5,744.54 ms in the repeat). The first psql itself took 62.03 / 62.57 ms and 64.58 / 65.31 ms respectively.

| Host | Guest CPUs | Time, ms | Host M | Time ratio | Instruction ratio | Faster |
|---|---:|---:|---:|---:|---:|---:|
| arm64 | 2 | 36.05 / 29.29 | 718.02 / 504.97 | 0.8125 | 0.7033 | 24/24 |
| arm64 | 4 | 27.11 / 23.10 | 724.00 / 509.23 | 0.8524 | 0.7033 | 24/24 |
| x86-64 | 2 | 36.79 / 31.91 | 849.90 / 670.17 | 0.8672 | 0.7885 | 17/24 |
| x86-64 | 4 | 39.15 / 33.63 | 853.91 / 673.30 | 0.8590 | 0.7885 | 24/24 |

On arm64 the first authenticated client took longer in both trials. The time ratio was 1.2225 in the check and 1.1586 in the repeat. In the latter job the first login took 121.45 / 140.71 ms with 7 of 18 faster. The 90 fresh reconnects on those same databases took 36.96 / 36.56 ms. Using one reconnect median per server gave 37.48 / 36.85 ms with 13 of 18 faster. Launch to SQL includes the much longer database initialization. Its median is calculated independently of the TCP and login medians.

<details>
<summary>All forward branch results on two and four CPUs</summary>

Cells show time ratios with host instruction ratios in parentheses when measured. **Bold** times include ties. The first four rows show reply / exit, with instruction counts through exit. Database counters cover the full run. For reconnects, the pooled results include five sessions per server. The last row compares the per-server medians.

| Workload | arm64 check | arm64 repeat | x86-64 check | x86-64 repeat |
|---|---:|---:|---:|---:|
| 2 CPUs, echo | **1.0047** / **1.0069** (0.9955) | 0.9953 / 0.9971 (0.9952) | 0.9968 / 0.9999 (0.9948) | **1.0006** / 0.9977 (0.9959) |
| 2 CPUs, sums | **1.0002** / 0.9984 (0.9914) | **1.0007** / **1.0020** (0.9915) | 0.9937 / 0.9933 (0.9888) | **1.0050** / **1.0057** (0.9882) |
| 4 CPUs, echo | **1.0059** / **1.0064** (0.9977) | 0.9172 / 0.9204 (0.9960) | 0.9975 / **1.0017** (0.9950) | **1.0014** / **1.0019** (0.9939) |
| 4 CPUs, sums | 0.9975 / 0.9992 (0.9937) | 0.9917 / 0.9890 (0.9898) | **1.0032** / 0.9972 (0.9926) | **1.0068** / **1.0064** (0.9919) |
| 2 CPUs, startup | 0.9970 (0.9974) | **1.1174** (0.9971) | 0.9954 (0.9934) | **1.0005** (0.9945) |
| 2 CPUs, pinned arithmetic | 0.9662 (0.8127) | 0.9162 (0.8006) | 0.7960 (0.8400) | 0.8146 (0.8606) |
| 2 CPUs, atomics and migration | 0.9588 (0.9891) | **1.0087** (1.0057) | **1.0098** (1.0117) | 0.9931 (1.0090) |
| 2 CPUs, messages | 0.9076 (0.9473) | 0.9908 (1.0075) | 0.9536 (0.9746) | 0.9639 (0.9732) |
| 2 CPUs, LSE counters | **1.0408** (1.0206) | 0.9874 (0.9966) | 0.9687 (1.0010) | 0.9842 (1.0103) |
| 2 CPUs, messages with barriers | 0.9368 (1.0126) | **1.0055** (0.9800) | **1.0784** (1.2021) | 0.9995 (1.0089) |
| 2 CPUs, page sweep | **1.0082** (1.0112) | 0.9915 (0.9981) | 0.9567 (1.0153) | **1.0042** (1.0031) |
| 2 CPUs, fixed work | — | 0.8125 (0.7033) | — | 0.8672 (0.7885) |
| 4 CPUs, startup | **1.0031** (0.9969) | 0.9151 (0.9955) | 0.9996 (0.9959) | **1.0008** (0.9952) |
| 4 CPUs, pinned arithmetic | 0.9571 (0.7992) | 0.9581 (0.8075) | 0.9501 (0.9274) | 0.9680 (0.8659) |
| 4 CPUs, atomics and migration | 0.8604 (0.7619) | **1.0926** (1.2588) | **1.0413** (1.0131) | 0.9427 (0.9460) |
| 4 CPUs, messages | **1.0043** (0.9411) | 0.9727 (0.9893) | 0.8081 (0.8472) | 0.9075 (0.9147) |
| 4 CPUs, LSE counters | **1.0035** (0.9947) | **1.0310** (1.0315) | 0.9699 (0.9856) | 0.9786 (1.0067) |
| 4 CPUs, messages with barriers | **1.0334** (0.9830) | **1.0039** (1.0198) | **1.0930** (1.2658) | 0.9922 (0.9964) |
| 4 CPUs, page sweep | **1.0178** (0.9993) | 0.9993 (1.0081) | **1.0066** (1.0020) | 0.9948 (0.9947) |
| 4 CPUs, fixed work | — | 0.8524 (0.7033) | — | 0.8590 (0.7885) |
| PostgreSQL through cleanup | 0.9936 (0.9681) | **1.0028** (0.9695) | **1.0122** (0.9827) | **1.0110** (0.9849) |
| Mount | 0.9984 | 0.9888 | **1.0045** | 0.9899 |
| Bootstrap | 0.9784 | 0.9706 | 0.9913 | **1.0055** |
| Post-bootstrap | 0.9980 | 0.9958 | **1.0115** | **1.0130** |
| TCP ready | 0.9887 | **1.0000** | **1.0110** | **1.0100** |
| First SQL from launch | 0.9931 | 0.9998 | **1.0130** | **1.0099** |
| First login | **1.2225** | **1.1586** | **1.0087** | **1.0113** |
| Reconnect | 0.9852 | 0.9893 | **1.0009** | 0.9893 |
| Reconnect by server | 0.9859 | 0.9832 | **1.0046** | 0.9842 |

The following database times are from the repeat. The time ratio divides the two medians. The last column gives the median of the individual paired ratios.

| Phase | Host | Time, ms | Time ratio | Faster | Median pair |
|---|---|---:|---:|---:|---:|
| Post-bootstrap | arm64 | 5854.58 / 5830.25 | 0.9958 | 8/18 | 1.0116 |
| First SQL from launch | arm64 | 8453.99 / 8452.45 | 0.9998 | 10/18 | 0.9980 |
| First login | arm64 | 121.45 / 140.71 | 1.1586 | 7/18 | 1.1041 |
| Reconnect | arm64 | 36.95 / 36.56 | 0.9893 | 43/90 | 1.0094 |
| Reconnect by server | arm64 | 37.48 / 36.85 | 0.9832 | 13/18 | 0.9950 |
| Post-bootstrap | x86-64 | 3526.78 / 3572.47 | 1.0130 | 5/18 | 1.0130 |
| First SQL from launch | x86-64 | 5751.96 / 5808.97 | 1.0099 | 6/18 | 1.0088 |
| First login | x86-64 | 64.58 / 65.31 | 1.0113 | 8/18 | 1.0158 |
| Reconnect | x86-64 | 24.17 / 23.91 | 0.9893 | 49/90 | 0.9975 |
| Reconnect by server | x86-64 | 24.21 / 23.83 | 0.9842 | 10/18 | 0.9955 |

</details>

#### Guarded loops

A narrower [test for a loop exit](cpu/guest/block.blood) looks for an unconditional jump just before the exit destination. That jump must return to the translated prefix. The [x86-64 translator](cpu/guest/x64_block.blood) uses the same test. The compiler for the standalone arithmetic probe produced two such loop exits. The bodies, including the jump back, contain three and six instructions. The rule applies to any program with this layout. The [CPU tests](cpu/test/test.c) exercise faults, direct entry into the loop body, interrupt delivery, patched exits and loops with 63, 64 and 65 instructions ending at the edge of a page.

Each comparison below uses 24 CPU pairs and 18 new PostgreSQL pairs, with **control / guarded** medians.

- **Previous** uses the existing JIT in `608926c` on arm64 and `b5488b2` on x86-64. They have the same machine sources. The [arm64 at `25dfce3`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53131957871/job/164530294171) and [x86-64 at `fed2a55`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53133750523/job/164535864673) jobs tested the same change. The x86-64 comparison is the second series in that job.
- **Broad** uses the general forward-exit experiment at `9c51527` as the control in the [arm64 at `fed2a55`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53133750523/job/164535865007) and [x86-64 at `fed2a55`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53133750523/job/164535864673) jobs. This is the first series on x86-64. Use this direct comparison to choose between the layouts.

| Control | Host | First SQL, ms | Faster | Through cleanup, ms | Host M | Wins | Highest time ratio |
|---|---|---:|---:|---:|---:|---:|---|
| Previous | arm64 | 8120.87 / 8146.32 | 10/18 | 8637.25 / 8654.44 | 43729.69 / 43704.53 | 13/33 | 2 CPUs, LSE counters (1.0281) |
| Previous | x86-64 | 5590.73 / 5605.35 | 8/18 | 5915.90 / 5926.27 | 45047.53 / 45033.14 | 17/33 | 4 CPUs, atomics and migration (1.2027) |
| Broad | arm64 | 7703.55 / 7704.02 | 8/18 | 8170.06 / 8164.23 | 42401.52 / 43605.59 | 14/33 | First login (1.0449) |
| Broad | x86-64 | 5757.90 / 5641.87 | 16/18 | 6094.90 / 6008.09 | 44387.66 / 45032.18 | 27/33 | 2 CPUs, messages (1.1952) |

| Control | Host | Guest CPUs | Time, ms | Host M | Time ratio | Instruction ratio | Faster |
|---|---|---:|---:|---:|---:|---:|---:|
| Previous | arm64 | 2 | 34.81 / 27.83 | 718.21 / 502.47 | 0.7994 | 0.6996 | 24/24 |
| Previous | arm64 | 4 | 25.85 / 21.91 | 723.53 / 507.91 | 0.8476 | 0.7020 | 24/24 |
| Previous | x86-64 | 2 | 36.15 / 30.77 | 849.98 / 667.79 | 0.8511 | 0.7857 | 19/24 |
| Previous | x86-64 | 4 | 37.01 / 32.30 | 853.78 / 671.24 | 0.8728 | 0.7862 | 23/24 |
| Broad | arm64 | 2 | 28.72 / 28.19 | 504.93 / 503.12 | 0.9816 | 0.9964 | 16/24 |
| Broad | arm64 | 4 | 22.85 / 22.22 | 510.18 / 507.59 | 0.9726 | 0.9949 | 17/24 |
| Broad | x86-64 | 2 | 31.43 / 31.27 | 669.75 / 667.66 | 0.9946 | 0.9969 | 12/24 |
| Broad | x86-64 | 4 | 32.60 / 32.73 | 672.85 / 671.11 | 1.0038 | 0.9974 | 10/24 |

Compared with the previous JIT, the short x86-64 two-CPU arithmetic probe took 3.5835 / 3.9329 ms (12/24 faster) with 38.79 / 32.83 M host instructions. Four-CPU atomics and migration took 4.1516 / 4.9931 ms (5/24 faster) with 17.80 / 25.95 M instructions. The ratio of medians was 1.2027 and the median of paired ratios was 1.0414.

To resolve those x86-64 regressions and the small SQL uptick, we repeated the comparison against `b5488b2` with **61 CPU pairs and 31 fresh two-CPU PostgreSQL pairs** in the [arm64 at `5eff293`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53139674615/job/164554345149) (4 logical CPUs on 4 cores) and [x86-64 at `2a0bb1a`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53139750101/job/164567211960) (4 logical CPUs on 2 cores) jobs. Both runners supplied hardware instruction counters. No pair tied on either host.

- **Short arithmetic resolved on x86-64.** Two-CPU pinned arithmetic improved from 4.1284 to 3.7997 ms (ratio 0.9204, paired median 0.9323, 43/61 faster) with 38.63 / 32.81 M host instructions (0.8493). Four-CPU pinned arithmetic improved at 0.9641 (42/61 faster, 0.8632 instructions). On arm64 the corresponding ratios were 0.9326 (48/61 faster, 0.8028 instructions) and 0.9790 (33/61 faster, 0.8018 instructions).
- **Fixed work held across 61 pairs.** On arm64, two CPUs went from 34.36 to 27.76 ms (0.8080, 61/61 faster, 0.6997 instructions) and four CPUs from 25.16 to 21.55 ms (0.8568, 60/61 faster, 0.7014 instructions). On x86-64, two CPUs went from 36.66 to 31.40 ms (0.8565, 51/61 faster, 0.7854 instructions) and four CPUs from 36.64 to 31.72 ms (0.8657, 59/61 faster, 0.7859 instructions).
- **Synchronization losses persisted on x86-64.** Four-CPU atomics and migration remained slower at 4.3185 / 4.5792 ms (ratio 1.0604, paired median 1.0227, 22/61 faster, 18.94 / 19.80 M instructions, 1.0452). Two-CPU release and acquire became the worst x86-64 CPU ratio at 3.1398 / 3.3826 ms (ratio 1.0773, paired median 1.0420, 24/61 faster, 19.00 / 21.29 M instructions, 1.1205). On arm64, the worst CPU ratio was four-CPU release and acquire at 1.0278 (paired median 0.9959, 32/61 faster, 0.9825 instructions) and four-CPU barriers lost at 1.0205 (22/61 faster, 1.0538 instructions).
- **Fresh two-CPU PostgreSQL startup improved on arm64 and was nearly flat on x86-64, while first login medians remained noisy on both hosts.** Overall wins across all 33 intervals (including shell exits) were 17/33 on arm64 and 18/33 on x86-64.

| Host (61 CPU / 31 DB pairs) | Through cleanup | Post-bootstrap | TCP ready | First SQL | First login | Reconnect / by server |
|---|---|---|---|---|---|---|
| arm64 (`5eff293`) | 0.9879 (24/31, 0.9980 M) | 0.9797 (23/31) | 0.9897 (23/31) | 0.9864 (23/31) | **1.0724** (18/31, paired 0.9874) | **1.0019** (76/155) / **1.0048** (11/31) |
| x86-64 (`2a0bb1a`) | 0.9991 (18/31, 0.9977 M) | 0.9963 (18/31) | 0.9988 (17/31) | 0.9993 (17/31) | **1.0874** (14/31, paired 1.0041) | **1.0028** (80/155) / 0.9993 (16/31) |

Paired launch-order medians (baseline first / candidate first) on arm64 were 0.9908 / 0.9836 for TCP ready, 0.9909 / 0.9797 for first SQL, 1.0179 / 0.9748 for first login and 1.0091 / 1.0075 for reconnect by server. On x86-64 they were 0.9958 / 1.0001 for TCP ready, 0.9960 / 1.0002 for first SQL, 1.0041 / 1.0087 for first login and 1.0013 / 0.9950 for reconnect by server. Note that arm64 first login won 18 of 31 pairs (paired median 0.9874) yet its ratio of medians was 1.0724 (117.60 / 126.11 ms) because of the bimodal per-CPU cache behavior documented below.

The direct comparison favored guarded loops over the broader rule in 16 of 18 x86-64 launches through SQL. It took 2.02% less time despite 1.45% more host instructions through cleanup. On arm64 both layouts were close for SQL (ratio 1.0001). The guarded version won 9 of 18 first logins and lost 9, with a time ratio of 1.0449. Against the previous JIT it had won 12 of 18 first logins, 140.20 / 114.84 ms. These data do not establish a reliable first-login improvement.

<details>
<summary>All results for guarded loops against both controls</summary>

Cells show time ratios with host instruction ratios in parentheses when measured. **Bold** times include ties. The first four rows show reply / exit, with instruction counts through exit. Database counters cover the full run. For reconnects, the pooled results include five sessions per server. The last row compares the per-server medians.

| Workload | arm64 previous | arm64 broad | x86-64 previous | x86-64 broad |
|---|---:|---:|---:|---:|
| 2 CPUs, echo | **1.0040** / 0.9996 (0.9988) | **1.0021** / **1.0006** (1.0027) | 0.9984 / 0.9969 (1.0012) | 0.9900 / 0.9906 (1.0053) |
| 2 CPUs, sums | 0.9983 / **1.0015** (0.9990) | **1.0101** / **1.0089** (1.0091) | **1.0018** / **1.0058** (1.0006) | 0.9996 / 0.9992 (1.0070) |
| 4 CPUs, echo | **1.0069** / **1.0066** (0.9996) | 0.9998 / 0.9977 (1.0023) | 0.9948 / 0.9937 (1.0002) | 0.9990 / 0.9990 (1.0043) |
| 4 CPUs, sums | **1.0027** / **1.0012** (0.9998) | **1.0007** / **1.0016** (1.0087) | 0.9997 / 0.9998 (0.9979) | 0.9989 / 0.9957 (1.0092) |
| 2 CPUs, startup | 0.9934 (0.9989) | 0.9981 (1.0032) | **1.0016** (1.0001) | **1.0034** (1.0039) |
| 2 CPUs, pinned arithmetic | 0.9631 (0.8070) | 0.9827 (0.9766) | **1.0975** (0.8462) | 0.9846 (0.9974) |
| 2 CPUs, atomics and migration | 0.9873 (0.9874) | **1.0229** (1.0200) | **1.0020** (0.9950) | 0.9775 (1.0021) |
| 2 CPUs, messages | **1.0103** (1.0269) | 0.9857 (1.0035) | **1.0222** (1.0875) | **1.1952** (1.1961) |
| 2 CPUs, LSE counters | **1.0281** (1.0192) | **1.0237** (1.0100) | 0.9967 (1.0042) | **1.0061** (0.9835) |
| 2 CPUs, messages with barriers | **1.0190** (0.9707) | **1.0087** (1.0387) | 0.8706 (0.7652) | 0.9575 (1.0977) |
| 2 CPUs, page sweep | **1.0075** (0.9938) | 0.9885 (0.9981) | 0.9409 (0.9952) | 0.9871 (0.9992) |
| 2 CPUs, fixed work | 0.7994 (0.6996) | 0.9816 (0.9964) | 0.8511 (0.7857) | 0.9946 (0.9969) |
| 4 CPUs, startup | 0.9937 (0.9992) | **1.0005** (1.0025) | **1.0007** (0.9997) | 0.9981 (1.0043) |
| 4 CPUs, pinned arithmetic | 0.9426 (0.8029) | **1.0161** (1.0080) | 0.9599 (0.8707) | 0.9976 (1.0052) |
| 4 CPUs, atomics and migration | **1.0188** (1.0380) | **1.0182** (1.0434) | **1.2027** (1.4583) | 0.8851 (0.8023) |
| 4 CPUs, messages | 0.9759 (1.0069) | 0.9496 (1.0280) | 0.9302 (0.9330) | **1.0423** (1.0572) |
| 4 CPUs, LSE counters | **1.0177** (0.9888) | 0.9624 (0.9905) | **1.0154** (0.9872) | 0.9890 (0.9874) |
| 4 CPUs, messages with barriers | 0.9667 (1.0118) | 0.9691 (0.9969) | **1.0231** (0.9908) | **1.0450** (1.0059) |
| 4 CPUs, page sweep | **1.0074** (0.9977) | 0.9783 (1.0000) | 0.9958 (0.9992) | 0.9972 (0.9970) |
| 4 CPUs, fixed work | 0.8476 (0.7020) | 0.9726 (0.9949) | 0.8728 (0.7862) | **1.0038** (0.9974) |
| PostgreSQL through cleanup | **1.0020** (0.9994) | 0.9993 (1.0284) | **1.0018** (0.9997) | 0.9858 (1.0145) |
| Mount | **1.0123** | **1.0294** | **1.0156** | 0.9924 |
| Bootstrap | **1.0032** | **1.0134** | **1.0027** | 0.9972 |
| Post-bootstrap | **1.0004** | 0.9963 | **1.0024** | 0.9776 |
| TCP ready | **1.0071** | **1.0003** | **1.0040** | 0.9814 |
| First SQL from launch | **1.0031** | **1.0001** | **1.0026** | 0.9798 |
| First login | 0.8191 | **1.0449** | 0.9335 | 0.8958 |
| Reconnect | 0.9803 | **1.0201** | 0.9996 | 0.9885 |
| Reconnect by server | **1.0043** | **1.0264** | 0.9919 | 0.9747 |

The following database times use control / guarded order. The time ratio divides the two medians. The last column gives the median of the individual paired ratios.

| Control | Phase | Host | Time, ms | Time ratio | Faster | Median pair |
|---|---|---|---:|---:|---:|---:|
| Previous | Post-bootstrap | arm64 | 5510.21 / 5512.34 | 1.0004 | 9/18 | 1.0050 |
| Previous | First SQL from launch | arm64 | 8120.87 / 8146.32 | 1.0031 | 10/18 | 0.9983 |
| Previous | First login | arm64 | 140.20 / 114.84 | 0.8191 | 12/18 | 0.8355 |
| Previous | Reconnect | arm64 | 35.66 / 34.96 | 0.9803 | 48/90 | 0.9976 |
| Previous | Reconnect by server | arm64 | 35.66 / 35.81 | 1.0043 | 10/18 | 0.9846 |
| Previous | Post-bootstrap | x86-64 | 3391.40 / 3399.58 | 1.0024 | 7/18 | 1.0054 |
| Previous | First SQL from launch | x86-64 | 5590.73 / 5605.35 | 1.0026 | 8/18 | 1.0011 |
| Previous | First login | x86-64 | 67.72 / 63.22 | 0.9335 | 7/18 | 1.0177 |
| Previous | Reconnect | x86-64 | 21.61 / 21.60 | 0.9996 | 42/90 | 1.0093 |
| Previous | Reconnect by server | x86-64 | 21.58 / 21.41 | 0.9919 | 9/18 | 1.0014 |
| Broad | Post-bootstrap | arm64 | 5159.79 / 5140.77 | 0.9963 | 11/18 | 0.9963 |
| Broad | First SQL from launch | arm64 | 7703.55 / 7704.02 | 1.0001 | 8/18 | 1.0046 |
| Broad | First login | arm64 | 117.44 / 122.70 | 1.0449 | 9/18 | 1.0182 |
| Broad | Reconnect | arm64 | 33.73 / 34.40 | 1.0201 | 42/90 | 1.0103 |
| Broad | Reconnect by server | arm64 | 33.57 / 34.46 | 1.0264 | 6/18 | 1.0336 |
| Broad | Post-bootstrap | x86-64 | 3493.97 / 3415.59 | 0.9776 | 17/18 | 0.9804 |
| Broad | First SQL from launch | x86-64 | 5757.90 / 5641.87 | 0.9798 | 16/18 | 0.9881 |
| Broad | First login | x86-64 | 72.45 / 64.90 | 0.8958 | 12/18 | 0.9780 |
| Broad | Reconnect | x86-64 | 23.56 / 23.28 | 0.9885 | 59/90 | 0.9752 |
| Broad | Reconnect by server | x86-64 | 23.82 / 23.21 | 0.9747 | 15/18 | 0.9764 |

</details>

### The first PostgreSQL connection

On a fresh PostgreSQL 16 Alpine server, the first authenticated `psql` after `pg_isready` consistently takes longer than a fresh reconnect to the same server. Three diagnostic suites isolated where that time goes while keeping cold servers, real TCP, SCRAM authentication and fresh client processes.

#### Socket boundaries on 144 servers

The [20-pair comparison](https://github.com/kazhiramatsu/blood-linux/actions/runs/53135206013) at `c1d63bd` and the [16-pair affinity test](https://github.com/kazhiramatsu/blood-linux/actions/runs/53135208939) at `c7476ae` instrumented socket direction changes on two-CPU, 1 GiB servers without inspecting payloads. Across all 144 servers, the first client and its third server response (slice 6, from the final client authentication message to the start of the next server reply) took longer than on the second client. Within each server, translated guest instructions in slice 6 were **9.86× to 10.18× higher** on the first client.

The medians below are for the previous-JIT side of `c1d63bd` (first / second client, upper median for even samples). Slice 8 covers the SQL query to its first reply.

| Job | Whole `psql`, ms | Slice 6, ms | Slice 6 guest instructions, M | Slice 8, ms |
|---|---:|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53135206013/job/164540418417) | 135.64 / 38.12 | 107.89 / 10.42 | 13.258 / 1.302 | 9.37 / 8.07 |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53135206013/job/164540418199) | 68.96 / 25.45 | 44.05 / 6.12 | 13.258 / 1.302 | 10.46 / 4.42 |

Pinning the guest backend to CPU 0 in `c7476ae` made first login **26.5% slower** on [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53135208939/job/164540428288) and **8.22% faster** on [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53135208939/job/164540428021) without host instruction counters there. Fewer translations alone did not predict faster login, so pinning was discarded.

#### Switching databases on one running server

[Diagnostic `ee17b82`](https://github.com/kazhiramatsu/blood-linux/commit/ee17b82) started 16 fresh two-CPU servers per host on `a3cee54`. On each server it ran six independent `psql` processes in order A1, A2, B1, B2, A3, B3, alternating `postgres` (OID 5) and `template1` (OID 1) as A on even and odd servers. A read-only check between clients recorded nonempty `pg_internal.init` files (bitmask: 1 global, 2 `base/5`, 4 `base/1`).

On **all 16 servers on both hosts** ([arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53139248721/job/164553000486) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53139248721/job/164553000698)), A1 was slower than A2, B1 was slower than A2, and B1 was slower than B2. Every server followed mask sequence `0 3 3 7 7 7 7` (8 servers) or `0 5 5 7 7 7 7` (8 servers) on both hosts, consistent with PostgreSQL 16 per-database relation cache initialization (`relcache.c`). Switching to an uncached database reproduces the delay even when the server and JIT are already warm.

| Client | arm64 whole / slice 6, ms | arm64 slice 6 M / flushes | x86-64 whole / slice 6, ms | x86-64 slice 6 M / flushes |
|---|---:|---:|---:|---:|
| A1 | 115.20 / 89.41 | 13.261 / 2,315 | 57.11 / 34.48 | 13.260 / 2,316 |
| A2 | 31.72 / 8.48 | 1.305 / 363 | 19.75 / 4.65 | 1.304 / 363 |
| B1 | 97.88 / 74.94 | 11.990 / 1,992 | 45.08 / 29.76 | 11.990 / 1,991 |
| B2 | 30.48 / 8.12 | 1.300 / 361 | 19.36 / 4.37 | 1.300 / 361 |
| A3 | 30.74 / 8.32 | 1.300 / 361 | 18.91 / 4.42 | 1.300 / 361 |
| B3 | 30.43 / 8.20 | 1.300 / 363 | 18.84 / 4.39 | 1.300 / 363 |

The presence of `pg_internal.init` establishes per-database startup work, not the share of time spent writing the file itself versus catalog construction, guest execution, translation and scheduling.

#### Shared JIT counters and per-CPU cache state

[Diagnostic `6f79554`](https://github.com/kazhiramatsu/blood-linux/commit/6f79554) measured 24 fresh two-CPU servers per host ([arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53139498881/job/164553790016) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53139498881/job/164553789737)) and recorded per-slice VM CPU time, translations, flushes, native entries, page validations (`wasm2blood_cpu_matches`), 64-byte lines checked, interpreter steps and dispatch calls for clients 0, 1 and 5.

| Host and client | Whole, ms | Slice 6 wall / VM CPU, ms | Guest M | VM ns / inst | Translations | Flushes | Matches | Lines checked | Interp / dispatches |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| arm64, client 0 | 114.04 | 85.17 / 85.97 | 13.257 | 6.48 | 1,915 | 2,314 | 46,169 | 990,769 | 1,300 / 3,865 |
| arm64, client 1 | 35.90 | 10.07 / 9.84 | 1.302 | 7.55 | 208 | 362 | 2,353 | 75,607 | 121 / 609 |
| arm64, client 5 | 34.19 | 9.58 / 9.39 | 1.297 | 7.24 | 61 | 362 | 2,326 | 75,242 | 137 / 622 |
| x86-64, client 0 | 65.10 | 44.02 / 44.35 | 13.258 | 3.35 | 749 | 2,315 | 46,241 | 1,182,147 | 1,269 / 3,859 |
| x86-64, client 1 | 26.10 | 6.57 / 6.35 | 1.302 | 4.88 | 314 | 362 | 2,347 | 78,842 | 126 / 616 |
| x86-64, client 5 | 22.31 | 5.32 / 5.28 | 1.297 | 4.03 | 55 | 362 | 2,325 | 77,782 | 134 / 617 |

In slice 6 of client 0, all 24 servers on each host executed the same 13.26 M guest instructions on a single worker CPU with 2,313–2,317 flushes and ~46,200 page revalidations, but split into two distinct groups depending on whether that worker already held densely populated `postgres` translations from `initdb`:

- **arm64** (slice 6 range `78.94–121.28 ms`, correlation with lines checked `r = +0.928`, with translations `r = -0.754`): the 9 servers with `lines > 1.3M` (median `1,534,475` lines, `372` new translations) had median slice 6 wall time **113.28 ms** (**8.58 ns/inst**), whereas the 15 servers with `lines <= 1.3M` (median `875,075` lines, `2,534` new translations) took **82.24 ms** (**6.23 ns/inst**). This bimodal 31 ms split explains both why pinning to CPU 0 slowed arm64 first login by 26.5% and why median first-login ratios swing across 18- and 31-pair trials even when most individual pairs win.
- **x86-64** (slice 6 range `39.34–47.21 ms`, correlation with translations `r = +0.655`, with lines checked `r = -0.236`): the direction reversed. The 10 servers with `lines > 1.3M` (median `1,637,404` lines, `342` translations) took **43.75 ms** (**3.33 ns/inst**), faster than the 14 servers with `lines <= 1.3M` (median `958,432` lines, `2,437` translations) at **45.69 ms** (**3.48 ns/inst**), matching the 8.22% gain when pinning to CPU 0.

Because the shared machine omits the single-CPU page guards (`mprotect`), every full flush revalidates touched code pages through `wasm2blood_cpu_matches`, and a worker that translated more of `postgres` during `initdb` checks more 64-byte lines per page while also executing from a larger prior code arena. On `a3cee54`, the separate four-window CPU samples attributed **6.93%** of `first-login` user CPU samples on arm64 and **8.65%** on x86-64 directly to `code validation` (and **7.21%** / **8.83%** during `post-bootstrap`).

#### Flush causes and direct slow-path faults

Diagnostic `fe8134e` ([arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53155364291/job/164603667514) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53155364291/job/164603667211), four fresh servers per host) split every flush and round increment by caller (`kw_flush_tlb_all`, `kw_set_pgd`, small/large `kw_flush_tlb_range`, inlined root changes, epoch changes and `STALE = 1`). In client 0 slice 6 on both hosts, **534–557 of 535–558** full code-page invalidations (`s[ROUND] += 1`) came from `STALE = 1` in `prepare_step()`, not from `kw_set_pgd` (0), `epoch` (0) or `kw_flush_tlb_all` (0–1). The same held on reconnects: **27–47 of 27–47** in slice 6 and **23–31 of 23–31** in slice 8.

The cause was missing slow-path parity in [cpu.blood](cpu/guest/cpu.blood): when a coalesced access run (`size >= 4096`) faulted on a read-only (copy-on-write after `fork()`) or unmapped page, the shared slow path skipped the direct `FAULT_EVENT` check used on one CPU and fell into `prepare_step(..., split_store = 0)`, setting `STALE = 1` and single-stepping into the Wasm emulator just to deliver the fault. Unmapped or non-executable code pages (~100 per client) and `SVC` on the slow path also bounced through the emulator.

[Direct slow-path faults](https://github.com/kazhiramatsu/blood-linux/commit/73cdc18) returns `FAULT_EVENT` and `SYSCALL_EVENT` directly on the shared slow path while preserving single-stepping for permitted loads at the start of a write run, unaligned or high PCs and writable aliases of code pages. Measured against [`41fecb4`](https://github.com/kazhiramatsu/blood-linux/commit/41fecb4) in seven alternating two-CPU PostgreSQL pairs (`smp-db-pairs`, [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53157535244/job/164610440559) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53157538307/job/164610450625)):

| Phase (7 pairs, `41fecb4` → `73cdc18`) | arm64 ms | arm64 ratio (wins) | x86-64 ms | x86-64 ratio (wins) |
|---|---:|---:|---:|---:|
| Mount | 893.38 → 906.98 | **1.0152** (1/7) | 920.82 → 908.67 | 0.9868 (4/7) |
| Bootstrap | 666.05 → 657.59 | 0.9873 (5/7) | 492.19 → 489.27 | 0.9941 (3/7) |
| Post-bootstrap | 5439.29 → 4448.36 | 0.8178 (7/7) | 3418.34 → 2750.06 | 0.8045 (7/7) |
| TCP ready | 7912.65 → 6812.67 | 0.8610 (7/7) | 5570.90 → 4868.49 | 0.8739 (7/7) |
| First SQL from launch | 8026.71 → 6888.70 | 0.8582 (7/7) | 5634.74 → 4929.71 | 0.8749 (7/7) |
| First login | 145.71 → 106.10 | 0.7281 (7/7) | 61.98 → 61.22 | 0.9877 (4/7, paired 0.8687) |
| Reconnect (35 clients) | 34.71 → 31.47 | 0.9067 (29/35) | 22.91 → 20.73 | 0.9047 (32/35) |
| Reconnect by server | 34.71 → 31.75 | 0.9146 (7/7) | 22.44 → 20.70 | 0.9224 (7/7) |
| Through cleanup | 8533.50 → 7362.95 | 0.8628 (7/7) | 5970.25 → 5237.84 | 0.8773 (7/7) |

Host instructions through cleanup fell from 43,774.21 to 39,476.12 M on arm64 (0.9018) and from 45,063.83 to 40,921.46 M on x86-64 (0.9081). Paired launch-order medians (baseline first / candidate first) were 0.8790 / 0.8449 (arm64) and 0.8810 / 0.8795 (x86-64) for TCP ready, 0.8758 / 0.8391 and 0.8829 / 0.8785 for first SQL, 0.7416 / 0.5585 and 1.0495 / 0.8687 for first login, and 0.9318 / 0.9033 and 0.9274 / 0.9139 for reconnect by server. In the updated [four-window CPU samples](#where-the-shared-machine-spends-time), `code validation` fell to 2.07% / 2.16% in `post-bootstrap`, 1.58% / 0.84% in `first-login` and 2.28% / 2.07% in `reconnect`. On x86-64 `first-login`, `translator` rose to 23.85% of remaining samples when a backend landed on the sparser worker CPU.

## One guest or two

For independent work, try running two single-CPU guests in parallel. They each get a JIT, a private kernel and their own RAM. Keep work that uses one shared mapping, process tree or writable volume in the same guest. A single CPU can switch between those tasks. Two virtual CPUs also let Linux schedule them at the same time.

The [layout profile](harness/blood/layout.blood) starts two clients together. An extra control on two CPUs starts the second client only after the first exits. This keeps the kernel, CPU count and workload fixed while varying the overlap. Each asks an already running guest to add the integers from 0 through 199 in a shell. Both must return 19,900. Startup ends after reading the online CPU list of every guest. The time for both jobs includes the two clients, the session transport, the shell processes and both exits. It cannot isolate the time for one context switch. The profile also times each trial from the first launch through both results so the total has its own median.

Run `smp-layout` in [Profile](.github/workflows/profile.yml). The [arm64 at `c4bd1ac`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138912120/job/164551968199) and [x86-64 at `4f61999`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138978072/job/164552605768) jobs each used five trials in alternating order after a warmup on `a3cee54`. All times are medians in milliseconds. The first four rows use one CPU per guest. The final four use two CPUs in one guest.

| Guest layout | arm64 startup | Both jobs | Total | x86-64 startup | Both jobs | Total |
|---|---:|---:|---:|---:|---:|---:|
| One guest, JIT | 25.03 | 6.50 | 31.60 | 36.72 | 7.48 | 43.74 |
| Two guests, JIT | 26.91 | 4.97 | 31.96 | 42.40 | 6.87 | 49.35 |
| One guest, interpreter | 39.27 | 35.34 | 74.69 | 41.70 | 54.33 | 96.15 |
| Two guests, interpreter | 41.93 | 20.23 | 62.66 | 54.67 | 37.89 | 92.63 |
| Two CPUs, JIT, concurrent | 206.53 | 13.23 | 220.26 | 197.66 | 17.67 | 215.26 |
| Two CPUs, JIT, sequential | 203.37 | 15.52 | 219.01 | 196.66 | 13.31 | 211.36 |
| Two CPUs, interpreter, concurrent | 318.87 | 152.68 | 472.44 | 308.12 | 148.37 | 456.63 |
| Two CPUs, interpreter, sequential | 344.68 | 263.20 | 608.60 | 307.38 | 231.29 | 538.84 |

One guest with one CPU and the JIT had the lowest total time on both hosts. Within a two-CPU guest, the JIT reduced the time for the concurrent clients by a factor of 11.54 on arm64 and 8.40 on x86-64. With the JIT on, the ratio of sequential to concurrent client time was 1.17 on arm64 and 0.75 on x86-64 (sequential finished sooner than concurrent on the x86-64 runner for this short shell task).

### When the tasks wait for each other

The [pipe test](harness/programs/enter.c) sends 512 requests, one at a time. Each answer must match its sequence number. The one-task control issues the same four pipe operations per round. The other cases fork a second process and set its CPU affinity. The timer includes the client request, process setup, system calls, waiting and exit. Dividing by the number of messages would give time per exchange, including those overheads.

| Guest | One task | Two on CPU 0 | One on each CPU |
|---|---:|---:|---:|
| arm64, one guest, JIT | 0.95 ms | 1.85 ms | — |
| arm64, one guest, interpreter | 1.07 ms | 2.36 ms | — |
| arm64, two CPUs, JIT | 4.27 ms | 15.00 ms | 40.23 ms |
| arm64, two CPUs, interpreter | 6.64 ms | 18.42 ms | 40.39 ms |
| x86-64, one guest, JIT | 0.82 ms | 1.54 ms | — |
| x86-64, one guest, interpreter | 0.93 ms | 1.90 ms | — |
| x86-64, two CPUs, JIT | 3.08 ms | 13.54 ms | 44.81 ms |
| x86-64, two CPUs, interpreter | 5.50 ms | 17.10 ms | 48.53 ms |

With the JIT on, the ratio of cross-CPU time to same-CPU time was 2.68 on arm64 and 3.31 on x86-64, including setup. Each request depends on the previous reply. Try batching small requests before assigning each endpoint a CPU. Use the independent computations above to measure parallel throughput separately.

### Minimum guest memory

An image also needs enough working memory to start its first process. The [initial check](https://github.com/kazhiramatsu/blood-linux/actions/runs/52994706279/job/164085802055) and [boundary cases](https://github.com/kazhiramatsu/blood-linux/actions/runs/52998243084/job/164097641723) ran Alpine 3.22 with explicit RAM sizes. Ten CPUs answered at 128 MiB. Twelve timed out at 140 MiB and answered at 148 MiB. Sixteen timed out at 180 MiB and answered at 184 MiB with about 7 MiB available. The [launcher](harness/blood/runtime.blood) rejects undersized configurations before loading the image. The [Alpine check](https://github.com/kazhiramatsu/blood-linux/actions/runs/53003732173/job/164116092399) started a fresh guest at every documented minimum from 10 to 16 CPUs. Recheck those cases when changing the pinned kernel.

### Multi-CPU container comparisons

Run `smp-containers` in [Profile](.github/workflows/profile.yml). The [driver](harness/blood/smp_containers.blood) uses the same local arm64 Alpine image and 256 MiB for each engine. With both 2 and 4 CPUs it checks an echo and two simultaneous shell sums. Both sums must equal 79,800. Each measurement starts a fresh container. The harness times both the checked reply and successful exit from the same start. After one discarded warmup it alternates the launch order seven times. It reports ratios of medians and counts faster, tied and slower trials for both intervals. The highest of the eight ratios in each complete series is the one to beat.

- **Direct commands** compare `blood-linux run` with the [go-linux driver](harness/programs/golinux/image/main.go) using [`CPU.Count`](https://github.com/goccy/go-linux/blob/v0.4.1/README.md) and its basic block JIT. Each engine must expose the requested online CPU list. Counters include the process tree through exit when available.
- **Docker CLI** runs on Linux arm64. The same installed Docker client targets the private blood-linux socket and the native daemon. The harness checks the quota recorded by each endpoint and the online CPUs in the blood-linux guest. Docker's [`--cpus`](https://docs.docker.com/engine/containers/resource_constraints/#cpu) limits CPU time on the host. It can leave other CPUs visible inside a container. The profile skips counts above the daemon's capacity. Client counters alone would omit the servers, so this series reports time only.

The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53270645655/job/164970242918) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53272306524/job/164975615530) `smp-containers` jobs measured [direct fixed-width C RMW and CAS](https://github.com/kazhiramatsu/blood-linux/commit/3b0387f) (`697bceb` candidate). Both runners provided hardware instruction counters. Cells give **reply / exit** as ratios to the named engine. A ratio under one means blood-linux finished sooner. The x86-64 runner had no native arm64 Docker comparison.

| Host and comparison | 2 CPUs, echo | 2 CPUs, sums | 4 CPUs, echo | 4 CPUs, sums | Worst |
|---|---:|---:|---:|---:|---:|
| arm64 vs go-linux | 0.2507 / 0.2566 | 0.2449 / 0.2501 | 0.2460 / 0.2523 | 0.2401 / 0.2461 | 0.2566 |
| arm64 vs Docker | 2.7580 / 2.0495 | 2.8606 / 2.1389 | 3.1697 / 2.3290 | 3.2150 / 2.4285 | 3.2150 |
| x86-64 vs go-linux | 0.2588 / 0.2614 | 0.2589 / 0.2623 | 0.2593 / 0.2626 | 0.2552 / 0.2582 | 0.2626 |

<details>
<summary>Alpine medians and host instructions</summary>

Read each cell as **blood-linux / peer**. Instructions cover exit when counters are available. The Docker CLI series measures wall time only.

| Host | Comparison | CPUs | Task | Reply ms | Exit ms | Host instructions, M |
|---|---|---:|---|---:|---:|---:|
| arm64 | go-linux | 2 | echo | 205.37 / 819.17 | 212.86 / 829.53 | 954.90 / 3708.99 |
| arm64 | go-linux | 2 | sums | 214.10 / 874.11 | 221.95 / 887.52 | 1083.31 / 4146.36 |
| arm64 | go-linux | 4 | echo | 233.38 / 948.85 | 243.70 / 965.99 | 1094.55 / 4833.30 |
| arm64 | go-linux | 4 | sums | 244.31 / 1017.47 | 255.09 / 1036.63 | 1216.54 / 5291.57 |
| arm64 | Docker | 2 | echo | 223.97 / 81.21 | 234.34 / 114.34 | — |
| arm64 | Docker | 2 | sums | 235.46 / 82.31 | 246.79 / 115.38 | — |
| arm64 | Docker | 4 | echo | 251.20 / 79.25 | 264.46 / 113.55 | — |
| arm64 | Docker | 4 | sums | 264.09 / 82.14 | 276.44 / 113.83 | — |
| x86-64 | go-linux | 2 | echo | 199.98 / 772.80 | 204.18 / 781.12 | 941.65 / 5322.43 |
| x86-64 | go-linux | 2 | sums | 208.48 / 805.25 | 213.74 / 815.00 | 1087.54 / 6205.02 |
| x86-64 | go-linux | 4 | echo | 224.93 / 867.58 | 231.56 / 881.72 | 1072.31 / 6809.61 |
| x86-64 | go-linux | 4 | sums | 235.59 / 923.19 | 241.66 / 935.93 | 1234.00 / 7460.00 |

</details>

Both hosts won all eight intervals against go-linux (7 of 7 pairs each). On arm64, native Docker still won all eight (0 of 7 wins per interval). The largest gap was the four-CPU sums reply, 264.09 versus 82.14 ms (3.2150, needing a 68.9% reduction to tie). Even the two-CPU echo took 223.97 versus 81.21 ms (2.7580). See the [combined score](#results-against-both-engines) for the database intervals.

For the next trial, use `smp-pairs` with [`3b0387f`](https://github.com/kazhiramatsu/blood-linux/commit/3b0387f) as baseline. Split startup at the first user instruction and at the first session reply. An earlier response must still have all requested CPUs in the first task's affinity mask. Keep the two- and four-CPU echo and sums checks through exit. Verify the Docker CLI effect separately with `smp-containers` and request a fresh x86-64 runner if hardware instruction counters are absent.

### PostgreSQL with two CPUs

Use `smp-databases` for the [fresh database comparison](harness/blood/smp_postgres.blood). The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53270640904/job/164970227105) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53270643237/job/164970235162) jobs measured [`3b0387f`](https://github.com/kazhiramatsu/blood-linux/commit/3b0387f) (`697bceb` candidate) with two CPUs and 1 GiB. They used the pinned PostgreSQL 16 Alpine image and a fresh data directory five times per engine and interface. Each trial checks the first authenticated SQL result, five reconnects, password rejection and shutdown. The harness checks CPU counts and Docker quotas outside the timed intervals. Direct commands compare with go-linux. Docker CLI clients contact both the blood-linux and native Docker sockets on arm64.

Cells show **blood-linux / peer**. Launch to TCP and launch to first SQL are in seconds. First login starts after TCP readiness. That login and 25 fresh psql reconnects are in milliseconds.

| Host and comparison | TCP ready, s | First SQL, s | Login, ms | Reconnect, ms |
|---|---:|---:|---:|---:|
| arm64 vs go-linux | 3.452 / 5.269 | 3.488 / 5.329 | 36.32 / 60.08 | 16.16 / 19.44 |
| arm64 vs Docker | 3.470 / 0.858 | 3.507 / 0.872 | 37.15 / 13.84 | 16.28 / 9.02 |
| x86-64 vs go-linux | 6.922 / 13.191 | 7.015 / 13.311 | 92.27 / 119.14 | 28.25 / 57.54 |

The following ratios use the same medians.

| Host and comparison | TCP ready | Launch to SQL | First login | Reconnect | Worst |
|---|---:|---:|---:|---:|---:|
| arm64 vs go-linux | 0.6550 | 0.6545 | 0.6046 | 0.8314 | 0.8314 |
| arm64 vs Docker | 4.0433 | 4.0206 | 2.6854 | 1.8051 | 4.0433 |
| x86-64 vs go-linux | 0.5248 | 0.5270 | 0.7745 | 0.4909 | 0.7745 |

#### Results against both engines

The worst ratio includes all eight Alpine intervals and four PostgreSQL intervals for that host and interface. Native arm64 Docker cannot be compared on the x86-64 runner.

| Host and comparison | Alpine (8) | PostgreSQL (4) | Worst of 12 |
|---|---|---|---|
| arm64 vs go-linux | All won | All won | 0.8314 (reconnect) |
| arm64 vs Docker | All missed (echo and sums, reply and exit at both CPU counts) | All missed (TCP, first SQL, first login and reconnect) | 4.0433 (TCP ready) |
| x86-64 vs go-linux | All won | All won | 0.7745 (first login) |

With [`3b0387f`](https://github.com/kazhiramatsu/blood-linux/commit/3b0387f), built-in commands won **all 12 intervals against go-linux on both hosts**: arm64 widened its margin across every PostgreSQL interval (TCP ready 0.6550, first login 0.6046, worst of 12: 0.8314 reconnect), and x86-64 cut TCP ready to 0.5248 and reconnect to 0.4909 (worst of 12: 0.7745 first login). With the Docker CLI on arm64, native Docker still won all 12 intervals: TCP ready (3.470 versus 0.858 s, 4.0433) and first SQL (4.0206) need a 75.1–75.3% reduction to tie, first login (37.15 versus 13.84 ms, 2.6854) needs 62.8%, and reconnect (16.28 versus 9.02 ms, 1.8051) needs 44.6%. The intervals overlap.

For startup and connections against native Docker, target the remaining hotspots in the [updated four-window samples](#where-the-shared-machine-spends-time): `Kernel RAM helpers` (13.2–20.8% on arm64 and 15.7–24.9% on x86-64, where out-of-line `ld*_in`/`st*_in` Blood wrappers alone take 3.3–6.2% on arm64 and 3.9–5.7% on x86-64 checking `within()` before `machine/ram.c` checks bounds again, and scalar loads/stores remain `seq_cst` because `SHARED_COMMIT` shares one lowering for ordinary and atomic Wasm accesses), `Translated guest` (30.1–61.5% on arm64 and 29.8–60.7% on x86-64, including block budget checks, page checks and indirect branch dispatch), and per-CPU translation cache duplication (`Translator` at 8.49% on arm64 and 12.56% on x86-64 during `first-login`). Next reproducible step: eliminate the redundant `within()` check and wrapper overhead on `ld*_in`/`st*_in` (or separate ordinary vs atomic scalar loads/stores in `wasm2blood`) and measure with `smp-db-pairs` and `smp-pairs` against `3b0387f` on both hosts, keeping TCP, SCRAM and a fresh psql per connection. Check both interfaces again with `smp-databases` and `smp-containers`. A single-CPU result or an initialized volume cannot close a fresh two-CPU goal.

### How CPU configuration affects initialization

Use `smp-initdb` to compare four configurations of blood-linux on one runner. The [arm64 at `c4bd1ac`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138912120/job/164551968199) and [x86-64 at `4f61999`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138978072/job/164552605768) jobs gave each configuration eight fresh databases and 40 psql reconnects. The [driver](harness/blood/smp_postgres.blood) balances the launch order. Each configuration starts twice in each position. Every server uses the same PostgreSQL 16 Alpine image, 1 GiB and SQL settings. PostgreSQL’s `jit=off` applies only to SQL execution. The JIT in this table translates guest instructions.

The driver checks the online CPUs, rejects a wrong password and verifies a row over a Unix socket after a TCP client writes it. Host instructions cover launch through all checks and cleanup. The overlapping intervals have separate [upper medians](harness/blood/measure.blood). The [harness](harness/blood/container_profile.blood) uses entrypoint output to identify the two initdb phases.

| Host and configuration | Mount | Bootstrap | Post-bootstrap | First SQL | Login | Reconnect | Through cleanup | Host instructions |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| arm64, 1 CPU, JIT | 200.8 ms | 0.31 s | 1.90 s | 2.92 s | 31.0 ms | 16.6 ms | 3.13 s | 15,436 M |
| arm64, 1 CPU, interpreter | 223.6 ms | 2.02 s | 7.65 s | 11.73 s | 90.3 ms | 29.5 ms | 12.19 s | 129,972 M |
| arm64, 2 CPUs, JIT | 895.0 ms | 0.64 s | 5.34 s | 7.87 s | 111.0 ms | 33.9 ms | 8.37 s | 43,660 M |
| arm64, 2 CPUs, interpreter | 1066.8 ms | 15.89 s | 52.20 s | 82.10 s | 730.3 ms | 130.8 ms | 84.22 s | 1,062,670 M |
| x86-64, 1 CPU, JIT | 302.7 ms | 0.26 s | 1.46 s | 2.52 s | 22.4 ms | 12.2 ms | 2.70 s | 19,498 M |
| x86-64, 1 CPU, interpreter | 329.4 ms | 2.14 s | 7.72 s | 11.88 s | 98.8 ms | 30.0 ms | 12.29 s | 144,184 M |
| x86-64, 2 CPUs, JIT | 914.8 ms | 0.49 s | 3.52 s | 5.74 s | 65.1 ms | 22.2 ms | 6.07 s | 45,064 M |
| x86-64, 2 CPUs, interpreter | 1063.1 ms | 13.11 s | 42.51 s | 67.33 s | 554.9 ms | 113.8 ms | 69.09 s | 998,135 M |

On the same two-CPU machine, translating guest instructions cut launch-to-SQL time by a factor of 10.43 on arm64 and 11.73 on x86-64. With translation enabled, the two-CPU build took longer than the one-CPU build by a factor of 2.69 on arm64 and 2.28 on x86-64. Changing the CPU count here also changes the kernel and its shared-memory protocol. Keep a single CPU for short-lived servers that do most of their startup work serially.

#### Where the shared machine spends time

Use `smp-db-samples` on Linux (and `database` for the matching one-CPU windows). The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53270650837/job/164970258612) and [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53270653422/job/164970268011) jobs sampled [`3b0387f`](https://github.com/kazhiramatsu/blood-linux/commit/3b0387f) (`697bceb` candidate) user CPU time at 997 Hz across four separate windows: `bootstrap`, `post-bootstrap`, the three `first-login` clients and 303 later `reconnect` clients. The [sampler](harness/blood/profile.blood) identifies guest code by command, process ID and the executable address range recorded privately by each VM. It deletes the range files with the recording. Only aggregate counts and class names leave the runner.

| Host and phase (2 CPUs) | Samples | Translated guest | Translator | Code validation | Guest kernel | psql | Unresolved |
|---|---:|---:|---:|---:|---:|---:|---:|
| arm64, bootstrap | 1,818 | 60.01% | 4.73% | 2.59% | 8.47% | — | 1.49% |
| arm64, post-bootstrap | 12,839 | 61.52% | 3.53% | 2.94% | 9.13% | — | 1.18% |
| arm64, first-login | 259 | 40.54% | 8.49% | 2.70% | 12.36% | 7.34% | 2.32% |
| arm64, reconnect | 8,883 | 30.08% | 2.75% | 2.62% | 11.47% | 23.96% | 1.58% |
| x86-64, bootstrap | 1,945 | 55.27% | 8.02% | 1.85% | 5.96% | — | 1.39% |
| x86-64, post-bootstrap | 10,602 | 60.67% | 5.79% | 2.41% | 6.69% | — | 0.54% |
| x86-64, first-login | 207 | 41.06% | 12.56% | 3.38% | 10.14% | 10.14% | 0.00% |
| x86-64, reconnect | 8,389 | 29.82% | 2.93% | 3.06% | 8.87% | 24.54% | 0.94% |

Each percentage uses all samples in that window, including the clients. The table shows selected groups. Running translated code includes memory checks, block entry polls and jumps. The translator column covers generating that code. A CPU sample does not measure wall time spent waiting for a device or another CPU.

The same JIT samples also show how much CPU time is attributed to the helpers discussed in the [earlier interpreter profiles](#cpu-samples-during-postgresql-initialization). Kernel RAM helpers combine loads, stores, slow paths for new accesses and atomic updates. Admission and exclusivity are the functions for entering or blocking shared RAM operations. Dispatch includes copying the registers and instruction pages, reading page tables in the adapter and entering native code. Code validation remains separate. The readiness probe runs on the host.

| Host and phase (2 CPUs) | Kernel RAM helpers | Admission and exclusivity | Dispatch | pg_isready |
|---|---:|---:|---:|---:|
| arm64, bootstrap | 13.15% | 0.55% | 2.04% | 3.41% |
| arm64, post-bootstrap | 14.15% | 0.40% | 1.35% | 3.03% |
| arm64, first-login | 18.53% | 0.00% | 2.70% | 0.00% |
| arm64, reconnect | 20.77% | 0.59% | 1.04% | 0.00% |
| x86-64, bootstrap | 18.51% | 1.18% | 1.34% | 4.83% |
| x86-64, post-bootstrap | 15.65% | 1.32% | 0.97% | 4.14% |
| x86-64, first-login | 17.39% | 1.45% | 0.97% | 0.00% |
| x86-64, reconnect | 24.93% | 1.73% | 0.82% | 0.00% |

Within `Kernel RAM helpers` at `3b0387f`, direct C `atomic updates` fell to 0.30–0.46% on arm64 and 0.58–1.75% on x86-64, while out-of-line Blood scalar wrappers (`loads and stores`) remained 3.30–6.18% on arm64 and 3.87–5.66% on x86-64 alongside `8-byte loads` (3.47–7.64% / 2.42–4.91%) and `8-byte stores` (1.45–2.51% / 4.32–6.76%).

For the one-CPU baseline across the identical four windows, the [arm64 at `c4bd1ac`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138912120/job/164551968199) and [x86-64 at `4f61999`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138978072/job/164552605768) jobs ran the `database` sampler on `a3cee54`. One CPU uses page guards instead of shared code validation and executes guest kernel memory accesses directly.

| Host and phase (1 CPU) | Samples | Translated guest | Translator | Guest kernel | psql | pg_isready | Machine runtime |
|---|---:|---:|---:|---:|---:|---:|---:|
| arm64, bootstrap | 950 | 80.00% | 5.26% | 8.95% | — | 3.16% | 1.58% |
| arm64, post-bootstrap | 6,081 | 79.74% | 4.24% | 10.08% | — | 3.77% | 1.25% |
| arm64, first-login | 92 | 51.09% | 10.87% | 11.96% | 21.74% | 0.00% | 3.26% |
| arm64, reconnect | 4,395 | 38.54% | 3.48% | 11.67% | 43.39% | 0.00% | 1.62% |
| x86-64, bootstrap | 819 | 74.60% | 9.16% | 8.91% | — | 5.98% | 0.85% |
| x86-64, post-bootstrap | 4,676 | 78.49% | 6.52% | 7.19% | — | 6.27% | 1.03% |
| x86-64, first-login | 70 | 51.43% | 2.86% | 17.14% | 28.57% | 0.00% | 0.00% |
| x86-64, reconnect | 3,332 | 38.42% | 3.84% | 10.92% | 44.03% | 0.00% | 1.41% |

#### Inside translated code

A [diagnostic build](https://github.com/kazhiramatsu/blood-linux/commit/e6ce0c3) of [`bce4f53`](https://github.com/kazhiramatsu/blood-linux/commit/bce4f53) repeated `smp-db-samples` in the [arm64 at `e6ce0c3`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53126885443/job/164514412160) and [x86-64 at `e6ce0c3`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53126885443/job/164514412565) jobs. The translator recorded a class for each range of emitted instructions in a separate map. This left the instructions themselves unchanged. The sampler matched the VM process and executable mapping before looking up a class. Addresses used for more than one class counted as unclassified. Only aggregate counts left the runner. The normal build omits this map.

Each row covers three new servers at two CPUs and 1 GiB each. Reconnect includes 303 psql clients. Percentages are shares of **all user CPU samples** in that window. Together they account for the samples in the JIT mapping. This is a separate recording from the preceding tables.

| Host and phase | JIT / total | Budget | Poll | Page checks | Misses and walks | Branches | Body | Other | Unclassified |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| arm64, bootstrap | 720 / 1251 | 3.20% | 11.35% | 9.35% | 4.16% | 11.27% | 17.51% | 0.72% | 0.00% |
| arm64, post-bootstrap | 4392 / 7976 | 6.71% | 9.43% | 9.05% | 5.74% | 11.51% | 11.99% | 0.64% | 0.00% |
| arm64, reconnect | 1923 / 6467 | 3.68% | 5.23% | 4.04% | 3.57% | 6.82% | 5.98% | 0.42% | 0.00% |
| x86-64, bootstrap | 1013 / 1812 | 3.48% | 10.10% | 14.51% | 5.52% | 6.57% | 14.79% | 0.94% | 0.00% |
| x86-64, post-bootstrap | 6791 / 12224 | 8.88% | 8.68% | 11.03% | 6.21% | 10.00% | 10.18% | 0.59% | 0.00% |
| x86-64, reconnect | 2401 / 8168 | 4.40% | 4.51% | 5.07% | 4.15% | 6.24% | 4.62% | 0.42% | 0.00% |

Budget checks bound the number of guest instructions. Polls check interrupts, shutdown and changes to shared code or mappings. Page checks include calculating addresses and checking the stack, fixed pages and cached translations. Misses and walks include slow paths for guest memory. Branches include indirect targets, lookups and exits to other blocks. Body includes the remaining guest operations, including actual loads, stores, barriers and atomics. Other covers entry, return and remaining exits.

After bootstrap, budget checks and polls together account for 1,287 of 7,976 samples on arm64 (16.14%) and 2,146 of 12,224 on x86-64 (17.56%). Within translated code alone those shares are 29.30% and 31.60%. Samples can land after a stall. Recording the ranges adds translation work. These shares help choose experiments and cannot predict elapsed time savings.

Measure changes to entry checks with `smp-db-pairs`. Keep the instruction limit, loop interruption, cross-CPU code update and permission tests. Compare post-bootstrap, first SQL and cleanup in the same job. For reconnects, measure the server's RAM helper calls separately from the psql client.

#### One worker with the shared kernel

This experiment and the following CPU samples predate the shared JIT. They measure interpreter costs. For a current profile, use `smp-db-samples` and compare with the [JIT measurements](#multi-cpu-jit).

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

The historical one-worker diagnostic used a temporary driver. The current two-CPU [database sampling windows](harness/blood/profile.blood) are available in `smp-db-samples`. Run `smp-initdb` separately to time a change without sampling.

### Reopening the same database

In `smp-postgres`, the [private endpoint](CONTAINERS.md#use-the-docker-cli) starts three separate guests. Initialize an empty 512 MiB volume on two CPUs, commit two concurrent TCP updates and shut down. Reopen it on two CPUs and finally on three. Each guest must report the requested CPU count and database identity. Both restarts must see the committed row. The first launch checks the Unix socket and rejects a bad password. The harness checks the ext4 filesystem after every shutdown.

The [arm64 at `c4bd1ac`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138912120/job/164551968199) and [x86-64 at `4f61999`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138978072/job/164552605768) jobs repeated this sequence three times. Each column gives a separate median. The timer includes a live CPU check and a readiness probe with a two-second polling interval. The counters cover the server, daemon and clients. Compare only within each restart job.

| Host and volume | TCP ready | First login | Launch to SQL | Instructions to SQL |
|---|---:|---:|---:|---:|
| arm64, new, 2 CPUs | 9.80 s | 143.7 ms | 9.94 s | 46,093 M |
| arm64, reopen, 2 CPUs | 2.98 s | 115.7 ms | 3.09 s | 8,240 M |
| arm64, reopen, 3 CPUs | 3.00 s | 119.0 ms | 3.13 s | 8,429 M |
| x86-64, new, 2 CPUs | 7.81 s | 69.2 ms | 7.89 s | 48,055 M |
| x86-64, reopen, 2 CPUs | 3.04 s | 78.2 ms | 3.12 s | 8,480 M |
| x86-64, reopen, 3 CPUs | 3.08 s | 85.0 ms | 3.16 s | 8,675 M |

At two CPUs, reusing the initialized volume reduced time to first SQL by 68.9% on arm64 and 60.4% on x86-64. The server starts afresh every time. The third launch tests persistence across a CPU count change. Its fixed position and coarse polling make it unsuitable for measuring scaling. For repeated tests with independent data, try [cloning an idle volume](CONTAINERS.md#clone-a-postgresql-database). The cold-start comparison always uses a fresh directory.

The x86-64 first login itself took longer on reopen, 78.2 ms on two CPUs and 85.0 ms on three versus 69.2 ms on the fresh server. Reopening on three CPUs also took longer to reach TCP and the first query than reopening on two on both hosts. To measure the effect of the CPU count, alternate the two reopen orders on separate copies of the same initialized volume and use the finer-grained readiness check from `smp-databases`.

An [early trial](https://github.com/kazhiramatsu/blood-linux/actions/runs/53003804440/job/164116336053) with the original per-access mutex exceeded the 30-minute readiness timeout on the second baseline launch. A later [arm64 comparison](https://github.com/kazhiramatsu/blood-linux/actions/runs/53015338856/job/164155006148) at `842fc66` held RAM handling constant and compared CPU activation at boot with activation at init. All six databases passed. On empty directories the launch-to-SQL medians were 147.355 and 146.618 seconds respectively. CPU activation alone did little for initialization.

### Effect of the shared RAM changes

The following comparison predates JIT support for shared guests. The `smp-pairs` comparison used [`df2f27c`](https://github.com/kazhiramatsu/blood-linux/commit/df2f27c) as the baseline and [`f47d4d1`](https://github.com/kazhiramatsu/blood-linux/commit/f47d4d1) as the candidate. For x86-64, a temporary workflow required counters before building the same source. The [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53030692644/job/164206094414) and [x86-64 at `979fd66`](https://github.com/kazhiramatsu/blood-linux/actions/runs/53033734602/job/164216571167) jobs each built both machines, checked the guest CPU count and alternated seven pairs after warmup. Each trial runs a fresh BusyBox guest and waits for an echo or two simultaneous sums of 0 through 399. Times end at the checked reply. Millions of host instructions (M) include exit. The worst after/before ratios were 0.1598 on arm64 and 0.1686 on x86-64.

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

For a further interpreter experiment, keep the guest kernel, memory size and CPU count fixed. Count aligned eight-byte operations and accesses crossing a word boundary on a separate diagnostic build. For PostgreSQL, start with the eight-byte read path on both hosts. Check eight-byte stores separately on x86-64, where they accounted for 29% in the two-CPU shell sample. Sample again on the runner used for the change. Compare a change to the cost of one of those paths with `smp-pairs`, using a parent revision as the baseline on both hosts. Require the standalone tests, topology checks, task migration and oversubscribed 16-CPU boot. Run `smp-initdb` and `smp-databases` to check whether less work in the interpreter reaches the SQL client. A short shell alone cannot establish a database win.

These samples predate the [shared JIT](#multi-cpu-jit). Repeat them on both revisions before changing the memory path. Continue to check the interpreter using `LINUX_JIT=0`.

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
| `smp-jit` | On two and four CPUs, compare startup, checked arithmetic, atomic updates with task migration, release/acquire messages, LSE updates, messages with explicit barriers, [page sweeps](DEVELOPMENT.md#multi-cpu-tests) and 16,777,216 checked updates split among four children. Alternate seven pairs with the JIT off and on after a warmup. Then [vary the placement of those four children](#fixed-work-on-one-two-and-four-cpus) in one four-CPU JIT guest. |
| `smp-initdb` | Time the [same fresh database](harness/blood/smp_postgres.blood) on one and two CPUs, both with and without guest translation. Run eight balanced orders. Count host instructions through cleanup. |
| `smp-db-pairs` | Alternate seven pairs of fresh two-CPU databases on two revisions. Collect startup phases, SQL checks, reconnects and instructions through cleanup. |
| `smp-db-samples` | Collect user CPU samples on one two-CPU revision across four windows (`bootstrap`, `post-bootstrap`, `first-login` on three fresh servers, and 303 `reconnect` clients). Report only aggregate categories. |
| `smp-postgres` | Start a fresh PostgreSQL 16 Alpine database on two CPUs through the private Docker endpoint. Require password rejection, SQL over TCP and a Unix socket, two concurrent updates, clean shutdown and persistence on fresh two- and three-CPU machines. The readiness probe has a two-second timeout and two seconds between attempts. |
| `smp-databases` | Request two CPUs and 1 GiB for five fresh PostgreSQL 16 Alpine servers per engine. Compare TCP readiness, launch to first SQL, first login and 25 reconnects. Keep direct and Docker CLI times separate. |
| `smp-containers` | [Compare Alpine launches and two shell computations](#multi-cpu-container-comparisons) with go-linux and, on arm64, native Docker. |
| `smp-pairs` | Choose two revisions with `build --cpus 2` and `exec --cpus N`. Alternate seven pairs after a warmup on two and four CPUs. Compare a fresh BusyBox reply and two concurrent shell computations with checked results. Run the eight `smp-jit` probes with each build's default engine. The final step [samples each revision](#shared-memory-cpu-samples) outside the timed trials. |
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
| `database` | Sample user CPU time on one single-CPU revision across four windows (`bootstrap`, `post-bootstrap`, `first-login` on three fresh servers, and 303 `reconnect` clients). This is a separate Actions job. The paired baseline is unused. |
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
| Shared CPU execution | [Builder](harness/blood/outline.blood), [dispatcher](machine/shared.blood), [RAM admission](machine/ram.c), [per-CPU state](cpu/guest/cpu.c), [pinned guest probes](harness/programs/enter.c), [integration checks](harness/blood/shared.blood) |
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
