# Container performance

The goal is to beat both comparison engines on every measured operation. Start with the latest [arm64 report](../kpi/KPI.md) and [x86-64 report](../kpi/x86-64/KPI.md). The [container guide](CONTAINERS.md) describes the supported runtime and Dockerfile features.

## Open goals and next experiments

A measured reference for the 11 operations is [`eddd679`](https://github.com/kazhiramatsu/blood-linux/commit/eddd679) on main. All six [Actions jobs](https://github.com/kazhiramatsu/blood-linux/actions/runs/52874820332) passed, including the seven upstream CLI cases and example build. The [published results](https://github.com/kazhiramatsu/blood-linux/tree/4ff8447) include both sets of raw measurements. Read the linked reports for the latest revision and keep separate records for each host.

| Host and comparison | Result in that job | Follow-up |
|---|---|---|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52874820332/job/163688924857) against go-linux | All 11 operations won. OCI import was closest at 0.545. | Use `imports` for load and first use, then check `connections` with fresh clients. |
| arm64 against Docker 28.0.4 | Seven wins. The four losses below give both `native.worst` and `container.worst` a ratio of 2.738. | Start with `initdb`, then verify both sockets with the normal KPI job. |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52874820332/job/163694932737) against go-linux | All 11 operations won. Import was closest at 0.561. Native Docker is only measured on arm64. | Select `ubuntu-24.04`. Repeat a pair if the host does not expose counters. |
| Both hosts against unkernel and go-linux | All six machine workloads won against both on both hosts. The interpreter mean against unkernel missed on arm64 (0.63) and x86-64 (0.79). | Use `interpreter` for the translated kernel and `workloads` for the guest JIT. File and SHA-256 had the largest x86-64 JIT ratios against unkernel at 0.43 and 0.39. |
| Startup | The arm64 snapshot ratio missed at 2.62. The x86-64 ratio was 2.07. | Use `snapshots` for the restored shell. Use `boots` to check the first and repeated boot separately. |

| arm64 operation | blood-linux ms | Native Docker ms | Ratio |
|---|---:|---:|---:|
| Fresh database to TCP readiness | 3049.38 | 1113.82 | 2.738 |
| Fresh database to first SQL response | 3080.58 | 1133.20 | 2.718 |
| First psql and SELECT | 31.03 | 19.17 | 1.619 |
| Fresh psql reconnect and SELECT | 15.25 | 12.46 | 1.223 |

1. For startup, use the [phase breakdown](#where-the-database-spends-time) to isolate post-bootstrap from archive loading. Measure one change to the translated memory checks or the jump path. Keep the single-page checks, guest faults and instruction budget exact. Exercise the CPU tests before merging. A faster mount can still lose at readiness.
2. For connections, use `connections` on an already running server to separate the cost of a new backend from startup. Examine user-mode translation and process creation before changing the socket implementation. Keep fresh psql processes, SCRAM, the wrong-password check and the same SQL.
3. For a small or inconsistent gain, repeat the interleaved pair. Record the losing cases and discarded change here. A green goal still leaves room to improve. Keep measuring through cleanup and retain the first cold trial.

## Read the measurements

Each ratio is the blood-linux median divided by the comparison median on **one runner in one job**. Smaller is better. Use the unrounded ratio to evaluate a close result. Runner speeds vary too much to subtract times from different jobs. The [KPI definitions](harness/blood/kpi.blood) own all limits.

- `image.*` compares the direct process interface with [go-linux v0.4.1](harness/programs/golinux/go.mod) on both architectures. The [Go driver](harness/programs/golinux/image/main.go) loads the same arm64 image, converts it to EROFS and runs it in go-linux. The build uses the same Blood frontend on both sides. Only the guest executing RUN changes. The resulting IDs must match and both images must run.
- `native.*` compares two Docker sockets through the same Docker client on a native arm64 Linux runner. The Docker server uses BuildKit. The blood-linux server supports the classic API. Both build with `--no-cache --network none` from a local base. Both results must print `ready`. No cross-architecture Docker emulation enters this series.
- `image.worst` and `native.worst` take the largest time ratio in each group. `container.worst` covers all twenty-two pairs on arm64. A tie or a loss on any operation misses the goal. A successful workflow can still have open speed goals. `container.missing` fails CI for absent, nonpositive or nonfinite required times. x86-64 has no native Docker or combined ratio.
- In the source results, direct times start with `image.` and Docker client times start with `docker.`. For example, compare `docker.query.blood.ms` with `docker.query.docker.ms`. Through-exit uses `start.*.end`. The report and [container chart](../kpi/containers-light.svg) use the same pairs.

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

Use [Profile](.github/workflows/profile.yml) to build two checkouts on the same runner. Both revisions need a compatible `./harness.sh` command interface. Choose an ancestor as the baseline. The job checks ancestry and shares the kernel library only for matching build inputs. Each revision has its own machine, helper and private image store. Profiles never publish KPI history.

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
| `connections` | Alternate 51 fresh authenticated clients per revision after two independent servers have started. No pooling. |
| `workloads` | Compare the six standard machine workloads on seven independent machines per revision. Verify all three rounds in each VM and compare the fastest round. Instruction counts cover the full machine lifetime. |
| `memory` | Rotate both revisions and unkernel through 15 fresh VMs each per workload. Use all three KPI rounds, check every output and report median, minimum and maximum peak RSS and the median of each ratio. This diagnostic leaves the normal KPI unchanged. |
| `jit` | Run `workloads` and `initdb` together. This covers six machine workloads, then 11 cold databases and 55 fresh reconnects per revision. |
| `interpreter` | Run the same six workloads with the guest JIT disabled. Check one round per VM, seven VMs per workload. |
| `boots` | Pair 31 first boots and 61 boots with saved translations. Each revision primes its own file. Time to the same first shell reply as the KPI, count instructions through shutdown. |
| `snapshots` | Compare four sets of 200 shell restores with native sh. Collect instruction counts separately from 60 more restores per revision. On Linux, break down 51 extra restores on the current revision. |

A socket profile opens counters **before** spawning both daemons. Counts include the client, the two process trees and the idle peer. The native Docker KPI intentionally omits client-only instruction counts. A measured improvement should have a paired run, revision IDs, trial count, time and instructions in the commit. If counters are unavailable, repeat on a fresh runner. Confirm the full test workflow before merging. Keep regressions and cold costs visible.

## Inputs and correctness

- [Official CLI selection](harness/blood/official.blood) downloads and verifies [docker/cli at 0fd4807](https://github.com/docker/cli/tree/0fd480722286da80ac4d4210f56102c5b9100efe/e2e). It runs seven unchanged cases against the blood-linux socket. They are `TestBuildFromContextDirectoryWithTag`, `TestRunAttach`, `TestRunInvalidEntrypointWithAutoremove`, `TestAttachExitCode`, `TestContainerRename`, `TestKillContainer` and `TestInspectInvalidReference`. Separate project tests check live exec, streams, logs, status and shutdown, then build and run [examples/hello](examples/hello/Dockerfile) using the pinned Alpine base. This selection covers basic compatibility only.
- The same file pins the Alpine index used by those upstream tests. [PostgreSQL](harness/blood/postgres.blood) pins the Linux arm64 manifest of the official PostgreSQL 16 Alpine image. Each database starts with a new password and empty storage, a 1 GiB machine or Docker memory limit, 8 MiB shared buffers, ten connections, JIT disabled in PostgreSQL and TCP password authentication. The guest translator stays active. The host waits 20 ms between unsuccessful `pg_isready` attempts. [Client setup](.github/actions/postgres/action.yml) resolves Ubuntu's wrapper once and checks both binary versions for every engine.
- The direct smoke test checks the server identity, rejection of a bad password, table creation, insert, reconnect, the committed row, guest Unix-socket access and a clean stop. The Docker timing check verifies identity, denial of a bad password and exit status on both sockets. Never reuse a database, credentials or a running server in a cold trial.
- Only reports, charts and timing data belong on the KPI branch. Follow [THIRD-PARTY.md](THIRD-PARTY.md) for guest code and binaries.

## Source map

| Task | Start here |
|---|---|
| Reproduce or extend a pair | [Paired profiler](harness/blood/container_profile.blood), [runner steps](.github/workflows/profile.yml), [process timing](harness/blood/process.blood) |
| Direct and Docker comparisons | [Image trials](harness/blood/image_starts.blood), [Docker trials](harness/blood/docker_times.blood), [database probes](harness/blood/postgres.blood) |
| Import and verify | [Archive reader](harness/linux/archive.blood), [image store](harness/blood/store.blood), [prepared files](harness/blood/prepared.blood), [newc output](harness/linux/cpio.blood) |
| Build an image | [Dockerfile](harness/linux/dockerfile.blood), [builder](harness/blood/builder.blood), [tree cache](harness/linux/image.blood), [layer changes](harness/linux/layers.blood) |
| Start and attach | [Machine launch](harness/blood/container.blood), [image reads](machine/host.c), [requests](harness/blood/attach.blood), [records](harness/blood/containers.blood) |
| Live commands and network | [AF_VSOCK sessions](harness/linux/session.blood), [host sockets](machine/net.c), [network stack](net/stack) |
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

[Five repeats on Linux x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52845019829/job/163587981786) used software CPU-clock sampling. Loads accounted for 72.26% of samples inside translated user code for file, 18.64% for loop, 18.32% for clock and 16.46% for SHA-256. This excludes time in the kernel and translator. Use the `jit` suite on `ubuntu-24.04` to check changes to [memory operands](cpu/guest/x64_block.blood) against all six workloads and PostgreSQL.

[Keeping the host page and byte offset separate](https://github.com/kazhiramatsu/blood-linux/actions/runs/52845410206/job/163593195688) sped up file in seven pairs (140.09 → 131.49 ms, 4665.96 → 4664.09 M), but lost loop in seven pairs (523.64 → 538.60 ms, 23572.33 → 23518.16 M) and database cleanup in nine of eleven. Avoid this form without more evidence.

| Change | Comparison | Median ms | Million user instructions |
|---|---|---:|---:|
| `0ad4426` Use the guest address and host offset as x86 memory operands | [7 file runs](https://github.com/kazhiramatsu/blood-linux/actions/runs/52850156309/job/163605497706) | 140.81 → 123.62 | 4670.36 → 4664.62 |
| `d6aff12` Cache aligned stack pages by permission | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52850178239/job/163605573260) | 3237.72 → 2966.66 | 20842.79 → 20113.69 |
| `579a201` Check wider stack intervals while retaining the aligned case | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52852748991/job/163614231934) | 2912.46 → 2843.01 | 20116.23 → 20001.93 |
| `0779268` Use the original base across safe pairs and vector transfers | [11 databases through cleanup](https://github.com/kazhiramatsu/blood-linux/actions/runs/52853669221/job/163618234963) | 2902.39 → 2887.07 | 19994.10 → 19857.82 |

The [combined offset and aligned stack run](https://github.com/kazhiramatsu/blood-linux/actions/runs/52851488669/job/163613499897) compared the x86 code at `98237c4` with the first two changes. File improved from 140.67 to 123.86 ms, loop from 517.05 to 496.07 and clock from 179.04 to 166.78, seven wins each. Sort won six pairs. Spawn lost five at 19.77 → 19.95 ms and SHA-256 won just three at 99.78 → 99.72 ms. TCP readiness took 3013.47 → 2729.42 ms and first SQL took 3039.38 → 2753.37 ms. Both improved in all eleven pairs. Through cleanup took 3226.46 → 2932.65 ms and 20607.53 → 20121.89 M instructions.

For `579a201`, sort and spawn won all seven pairs. Loop and SHA-256 medians each rose by 0.46%. TCP readiness won nine of eleven and reconnect won 44 of 55. [Checking both ends even on small aligned accesses](https://github.com/kazhiramatsu/blood-linux/actions/runs/52851692530/job/163610661964) improved cleanup in all 11 pairs (2992.62 → 2923.71 ms, 20104.64 → 19991.81 M), but loop and clock each lost six of seven.

For `0779268`, TCP readiness won seven of eleven, reconnect won 35 of 55 and sort won all seven. File, spawn and SHA-256 also improved. Loop took 499.10 → 499.11 ms and clock took 166.40 → 166.63 ms. An [earlier trial](https://github.com/kazhiramatsu/blood-linux/actions/runs/52851207769/job/163612045084) also improved TCP readiness in seven of eleven and reduced the instruction count through cleanup from 20853.94 to 20756.67 M.

- [A shared miss handler for direct entries](https://github.com/kazhiramatsu/blood-linux/actions/runs/52855881398/job/163627451700) reduced SHA-256 time. File went from 124.10 to 180.70 ms and 4665.53 to 5784.93 M instructions. All eleven databases slowed through cleanup, from 2862.90 to 3036.06 ms and 19877.46 to 20539.50 M.
- [Folding the indexed TLB address into the operand](https://github.com/kazhiramatsu/blood-linux/actions/runs/52857704527/job/163636243498) helped sort in all seven pairs. TCP readiness lost eight of eleven. Through cleanup took 2816.06 → 2818.69 ms even with 19863.08 → 19664.94 M instructions.
- [Adding the base to the host displacement for indexed loads](https://github.com/kazhiramatsu/blood-linux/actions/runs/52879727663/job/163705343293) improved file on x86-64 from 123.42 to 114.43 ms despite a rise from 4667.74 to 4763.85 M instructions. Clock, sort and SHA-256 were slower. Keep the full address for permission checks. Isolate unscaled reads before trying a different arrangement of the two additions.

## Boot and restore experiments

For a boot experiment use `boots` and check the shell answer in both modes. For snapshot changes include all four batches from `snapshots`. The latter also measures the native shell on that runner. Avoid drawing conclusions about boot time from a restore.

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

These are separate arm64 sampling jobs. The percentages have different denominators. Do not compare elapsed times across jobs.

- [Preparing the image](https://github.com/kazhiramatsu/blood-linux/actions/runs/52835955113/job/163557224712) accounted for repeated work even with the original layers already on disk. Across the preparation suite, SHA-256 took 47.34% of sampled cycles and the fast DEFLATE decoder took 30.05%. This suite runs echo from the PostgreSQL image. It does not include database initialization.
- [Four fresh servers](https://github.com/kazhiramatsu/blood-linux/actions/runs/52821673843/job/163508719492) spent 55.28% of sampled user cycles in translated guest programs, 8.30% in the guest kernel, 15.41% in the harness, 11.74% in pg_isready and 3.19% in the translator. Readiness probes run concurrently with the guest. Their cycle share does not measure the delay they add.
- [Inside translated code](https://github.com/kazhiramatsu/blood-linux/actions/runs/52823487756/job/163514897303), memory operations accounted for 17.92% of cycle samples, last-page slots for 12.72%, indexed checks for 11.25%, page walks for 8.63%, instruction budgets for 9.07%, jump lookup for 7.58%, fixed jumps for 5.71% and indirect jumps for 5.16%.
- [Three servers with finer instruction labels](https://github.com/kazhiramatsu/blood-linux/actions/runs/52841653987/job/163576565630) attributed 18.88% of cycle samples in translated code to block entries that count the guest instruction budget. Short indexed checks took 7.95%, short slot checks 6.76% and slot misses 5.14%. Samples can land after the instruction that incurred a stall. Measure an actual change against all six workloads and the database with `jit` before drawing conclusions.
- [After the four ARM stack changes](https://github.com/kazhiramatsu/blood-linux/actions/runs/52851399141/job/163609663867), the budget check accounted for 18.10% of cycle samples in translated code. Short indexed checks accounted for 8.00%, short slot checks 7.80% and slot misses 3.79%. The aligned and longer stack checks accounted for 1.25% and 0.62% respectively.
- [301 fresh clients](https://github.com/kazhiramatsu/blood-linux/actions/runs/52826296534/job/163524417768) started after the first successful authentication. Sampling was enabled only for the reconnect loop. The host psql client accounted for 56.99% of sampled cycles, translated guest programs 28.51%, the guest kernel 7.94%, translation 2.40% and guest networking 0.28%. Keep a new psql process, TCP, SCRAM and the identity query in each measurement.
