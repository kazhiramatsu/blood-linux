# blood-linux

**Run Linux in a regular process.** Each container has its own Linux kernel, memory and process tree. You can run arm64 Linux images on macOS (Apple silicon) or Linux (arm64 or x86-64) without root privileges, Docker, a background service or a hypervisor.

> **Thank you, [goccy](https://github.com/goccy), for creating [go-linux](https://github.com/goccy/go-linux).**
> We borrowed most of the ideas behind blood-linux from your work. Seeing a real Linux kernel boot inside a Go process made us wonder if we could do the same in [Blood](https://blood-lang.org).

Try an Alpine shell, build a Dockerfile or [clone a running PostgreSQL server](CONTAINERS.md#clone-a-running-postgresql-server) for two independent tests.

[Quick start](#quick-start) · [Examples](#examples) · [Live snapshots](#clone-a-running-container) · [Containers](CONTAINERS.md) · [Volume clones](#persistent-volumes-and-independent-clones) · [Performance](#performance) · [Compatibility](#compatibility-and-limits) · [How it works](#how-it-works)

<a id="usage"></a>

## Quick start

The first build needs **11 GB of memory**. In [fresh checkouts on GitHub Actions](https://github.com/kazhiramatsu/blood-linux/actions/runs/52930389524), it took about 5–7 minutes from cloning the repository to seeing `ready`.

You need Git, curl, tar, shasum, cpio and Clang. On Linux, you also need lld, binutils and the static glibc libraries.

<details>
<summary>Install prerequisites on Ubuntu or macOS</summary>

On Ubuntu 24.04, install the build tools with your package manager.

```sh
sudo apt-get update
sudo apt-get install git curl ca-certificates tar libdigest-sha-perl cpio clang lld binutils libc6-dev
```

On macOS, run `xcode-select --install` if the Command Line Tools are missing.

</details>

Run these commands as a regular user in a host terminal. If you already have a checkout, start at the `export` line in the repository root.

```sh
git clone https://github.com/kazhiramatsu/blood-linux.git
cd blood-linux
export PATH="$PWD/bin:$PATH"
blood-linux setup
blood-linux run --rm alpine:3.22 /bin/echo ready
```

The last command builds the machine on first use, runs `/bin/echo` inside Alpine and returns to your host shell. Look for this line at the end of the output.

```text
ready
```

The `export` line makes `blood-linux` available from any directory in this terminal. In a new terminal, repeat it from the checkout or use `./blood-linux` there. For a permanent shortcut, add the checkout's absolute `bin` path to your shell's `PATH`.

`blood-linux setup` downloads the pinned tools into `.tools/`. Subsequent runs reuse the build in `target/` and images in `.images/`. The first pull of each image needs internet access.

> This project is experimental. Use trusted images and build contexts. See [compatibility and limits](#compatibility-and-limits) before running your own workloads.

## Examples

Use `blood-linux --help` to list commands, `blood-linux run --help` for run options and `blood-linux version` to check the version. The following examples work without Docker.

### Run a Linux command

```sh
blood-linux exec /bin/uname -m
```

This prints `aarch64` even on an x86-64 host. Each `blood-linux exec` starts a fresh machine with BusyBox.

- For an interactive Alpine shell, run `blood-linux run --rm -it alpine:3.22 sh` and type `exit` to leave it.
- For a second command in a running container, use `docker exec` through the [optional endpoint](CONTAINERS.md#use-the-docker-cli) started by `blood-linux dockerd`.

### Give Linux more than one CPU

```sh
blood-linux exec --cpus 2 cat /sys/devices/system/cpu/online
blood-linux run --rm --cpus 4 alpine:3.22 nproc
```

The first command prints `0-1` and the second prints `4`. The first multi-CPU run needs Node.js. The launcher builds a separate kernel and replaces any older interpreter-only build.

The [JIT](CONTAINER-PERFORMANCE.md#multi-cpu-jit) runs by default with **1 to 16 CPUs** on supported hosts. With `--cpus 2`, two guest CPUs can execute native code at the same time in one host process. They share Linux, memory and files. Each CPU has its own translation cache.

One CPU can already run several processes. Start there for short commands. Choose [multiple CPUs](MACHINE.md#multiple-cpus) for [parallel work](#parallel-work) in one Linux system. For independent jobs, you can also run [two separate guests](CONTAINER-PERFORMANCE.md#one-guest-or-two).

### Build and run a Dockerfile

From the repository root, build the [sample Dockerfile](examples/hello/Dockerfile) and run the resulting image.

```sh
blood-linux build -t blood-hello:local examples/hello
blood-linux run --rm blood-hello:local
```

The first stage writes a file and the second stage copies it. The container prints `hello from Linux`. See [supported instructions and image archives](CONTAINERS.md#build-and-transfer-images) for `blood-linux save` and `blood-linux load`.

### Test PostgreSQL

Install the PostgreSQL client tools `psql` and `pg_isready` on the host. You do not need a local PostgreSQL server. On Ubuntu, install `postgresql-client`. On macOS with Homebrew, run `brew install libpq` and then `export PATH="$(brew --prefix libpq)/bin:$PATH"`.

```sh
blood-linux postgres
```

The [smoke test](CONTAINERS.md#postgresql-smoke-test) starts PostgreSQL 16 Alpine, connects over TCP, writes a row, reconnects and reads back `1|blood-linux`. It shuts down the temporary database when it finishes.

## Clone a running container

Save a running container once and resume it as many times as you need. Each copy continues from the same point in the program. Memory pages are shared until a copy writes to them. Each copy gets its own writable files.

Use the default single CPU. If you built an older checkout, run `blood-linux build` first. This example pauses `source` briefly to save it as `ready`. The original then continues.

```sh
blood-linux run -d --name source alpine:3.22 sleep 600
blood-linux exec --container source sh -c 'echo original > /tmp/note'
blood-linux snapshot create source ready
blood-linux restore ready --name copy
blood-linux exec --container copy sh -c 'echo changed > /tmp/note'
blood-linux exec --container source cat /tmp/note
blood-linux exec --container copy cat /tmp/note
```

The last two commands print `original` and `changed`. You can restore `ready` again under another name, even after removing `source`. These commands clean up the example.

```sh
blood-linux stop source copy
blood-linux rm source copy
blood-linux snapshot rm ready
```

**Keep snapshots private.** They can contain credentials and executable state tied to the machine build. Close TCP clients and finish `exec` sessions before saving. Reconnect each client to its copy's new port. The [PostgreSQL walkthrough](CONTAINERS.md#clone-a-running-postgresql-server) shows how to check that two copies share a start time and keep separate rows.

## Persistent volumes and independent clones

Each container starts with a private filesystem. Use a [named volume](CONTAINERS.md#named-volumes) to keep data after the container exits. To give two tests the same starting data, stop all readers and writers, then clone the volume. Each clone can run in its own Linux machine.

### Named volumes

Install `e2fsprogs` for `mke2fs`. On macOS, use `brew install e2fsprogs`. Only the guest mounts the ext4 disk.

This example uses a temporary image store so you can run it repeatedly without touching your existing volumes. It pulls Alpine into that store and removes the store on exit.

```sh
(
  set -eu
  demo=$(mktemp -d)
  trap 'rm -rf -- "$demo"' EXIT
  export BLOOD_IMAGE_STORE="$demo"

  blood-linux volume create seed
  blood-linux run --rm -v seed:/db alpine:3.22 sh -c 'echo original > /db/value'
  blood-linux volume clone --verbose seed trial
  blood-linux run --rm -v trial:/db alpine:3.22 sh -c 'echo changed > /db/value'

  blood-linux run --rm -v seed:/db:ro alpine:3.22 cat /db/value
  blood-linux run --rm -v trial:/db:ro alpine:3.22 cat /db/value
)
```

The last two lines are `original` and `changed`. The two read-only mounts (`:ro`) show that writing to the clone left the original intact.

`--verbose` reports the copy method. APFS and Linux filesystems with reflink support share unchanged blocks through copy-on-write. On other filesystems, `blood-linux` makes a sparse copy.

### Clone a PostgreSQL database

To try two migrations in parallel, initialize PostgreSQL once, load your test data and shut it down cleanly. Clone the data volume for each test. Each copy includes the original credentials. The [step-by-step example](CONTAINERS.md#clone-a-postgresql-database) creates the source, starts both servers and checks that their writes stay independent.

For an automated check, install the **Docker CLI** alongside `e2fsprogs` and the PostgreSQL client tools. The test starts a private blood-linux endpoint. No Docker daemon is required.

```sh
blood-linux volume-tests --postgres
```

## Performance

### Parallel work

With two CPUs, switching on the JIT sped up a [checked arithmetic loop](CONTAINER-PERFORMANCE.md#interpreter-and-jit-in-the-same-build) by 8.18× on arm64 and 8.51× on x86-64 (and 35.5× / 27.5× on the longer fixed-work loop). That compares execution modes at the same CPU count.

To measure parallelism, we kept the JIT on and [spread four processes](CONTAINER-PERFORMANCE.md#fixed-work-on-one-two-and-four-cpus) over one, two or four CPUs in the same running guest. The work stayed fixed at 16,777,216 array updates. Each row shows medians from 12 trials per placement.

| Linux host | All on CPU 0 | Two CPUs | Four CPUs |
|---|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138917282/job/164551983619) | 35.46 ms | 29.01 ms | 21.94 ms |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53138981894/job/164552400096) | 38.19 ms | 32.13 ms | 33.28 ms |

Two CPUs helped on both hosts. Four helped further on this arm64 runner (four cores). On x86-64 (two cores, four threads), [sharing a physical core](CONTAINER-PERFORMANCE.md#sharing-a-physical-core-on-x86-64) can limit the gain. For [short commands](CONTAINER-PERFORMANCE.md#one-guest-or-two), boot time can outweigh it.

### Time to the first PostgreSQL query

For an empty database, [one CPU reached the first query sooner than two](CONTAINER-PERFORMANCE.md#how-cpu-configuration-affects-initialization) in our tests. With two CPUs in [both builds](CONTAINER-PERFORMANCE.md#previous-and-new-defaults), the JIT cut the time from launch to the first authenticated SQL response from 83.23 to 7.99 seconds on arm64 and from 66.36 to 5.68 seconds on x86-64.

Reusing an initialized PostgreSQL 16 Alpine volume skips `initdb`. Each row shows median time from `volume create` or `volume clone` through the first authenticated SQL response in [five paired trials](CONTAINER-PERFORMANCE.md#initialized-postgresql-volumes) on one runner at [`7d8aaaf`](https://github.com/kazhiramatsu/blood-linux/commit/7d8aaaf). The image was local, the seed was ready and the blood-linux Engine was running.

| Linux host | New database | Cloned database | Time saved |
|---|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52914997642/job/163821254031) | 3,303.8 ms | 493.6 ms | 85.1% |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52914997642/job/163822001489) | 2,463.2 ms | 491.7 ms | 80.0% |

Both jobs used sparse copies. Cloning saved time during initialization. Once PostgreSQL was listening, the first login itself took longer on both clones. In a [separate XFS test](https://github.com/kazhiramatsu/blood-linux/actions/runs/52911375005), the **clone command alone** took a median of 1.80 ms on arm64 and 2.54 ms on x86-64.

### Resume an already running database

If several tests need the same initial rows, [save the running server once](CONTAINERS.md#clone-a-running-postgresql-server). Each test can resume a private copy. The [five paired trials](CONTAINER-PERFORMANCE.md#restoring-a-running-postgresql-server) at [`46dc98f`](https://github.com/kazhiramatsu/blood-linux/commit/46dc98f) used the built-in CLI and the same initialized PostgreSQL 16 cluster on both sides. Each median includes the disk copy and ends at the first authenticated SQL response.

| Linux host | Clone volume and restart | Resume live snapshot | Time saved |
|---|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096350955/job/164419102511) | 389.8 ms | 92.3 ms | 76.3% |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/53096350955/job/164419668206) | 510.1 ms | 142.6 ms | 72.0% |

Saving took 1.35 s on arm64 and 2.18 s on x86-64 in those jobs. That one-time cost is separate. The first update itself took slightly longer after restore. Total time through its commit still fell from 410.3 to 112.4 ms on arm64 and from 538.4 to 170.4 ms on x86-64.

### Latest benchmarks

GitHub Actions measures single-CPU guests on both Linux hosts on every push to `main`. The [container benchmarks](CONTAINER-PERFORMANCE.md) compare the built-in commands with go-linux on both hosts and the Docker CLI with native Docker on arm64. Those comparisons start with empty databases. For multiple CPUs, see the [shared JIT results](CONTAINER-PERFORMANCE.md#multi-cpu-jit) and [two-CPU PostgreSQL comparison](CONTAINER-PERFORMANCE.md#postgresql-with-two-cpus).

| Host | Latest measurements | History | Charts |
|---|---|---|---|
| arm64 | [KPI.md][arm64-kpi] | [history.tsv][arm64-history] | [Run time and memory][arm64-speed] · [Start][arm64-start] · [Progress][arm64-progress] · [Containers][arm64-containers] |
| x86-64 | [KPI.md][x86-64-kpi] | [history.tsv][x86-64-history] | [Run time and memory][x86-64-speed] · [Start][x86-64-start] · [Progress][x86-64-progress] · [Containers][x86-64-containers] |

[arm64-kpi]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/KPI.md
[arm64-history]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/history.tsv
[arm64-speed]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/speed-light.svg
[arm64-start]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/start-light.svg
[arm64-progress]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/progress-light.svg
[arm64-containers]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/containers-light.svg
[x86-64-kpi]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/x86-64/KPI.md
[x86-64-history]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/x86-64/history.tsv
[x86-64-speed]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/x86-64/speed-light.svg
[x86-64-start]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/x86-64/start-light.svg
[x86-64-progress]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/x86-64/progress-light.svg
[x86-64-containers]: https://github.com/kazhiramatsu/blood-linux/blob/kpi/x86-64/containers-light.svg

<details>
<summary>Show arm64 charts for workloads, startup, history and containers</summary>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/kazhiramatsu/blood-linux/kpi/speed-dark.svg">
  <img alt="Run time and peak memory of each workload relative to unkernel, with marks for go-linux" src="https://raw.githubusercontent.com/kazhiramatsu/blood-linux/kpi/speed-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/kazhiramatsu/blood-linux/kpi/start-dark.svg">
  <img alt="Time from starting a program until its shell answers" src="https://raw.githubusercontent.com/kazhiramatsu/blood-linux/kpi/start-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/kazhiramatsu/blood-linux/kpi/progress-dark.svg">
  <img alt="Run time, memory and starting times from the first commit to the latest" src="https://raw.githubusercontent.com/kazhiramatsu/blood-linux/kpi/progress-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/kazhiramatsu/blood-linux/kpi/containers-dark.svg">
  <img alt="Container build, start, import, exec and PostgreSQL times relative to go-linux and native Docker" src="https://raw.githubusercontent.com/kazhiramatsu/blood-linux/kpi/containers-light.svg">
</picture>

</details>

<a id="what-works"></a>

## Compatibility and limits

| Area | Current support |
|---|---|
| Hosts | Linux arm64, Linux x86-64 and macOS on Apple silicon. Older x86-64 processors can fall back to the [interpreter](MACHINE.md#the-guests-processor). |
| Guests | Linux arm64 programs only, including on x86-64 hosts. Each container has 1–16 virtual CPUs (default 1) and shared memory through `/dev/shm`. The default RAM is 256 MiB and increases for larger images. |
| Storage | Named volumes support one writer or several readers. Host bind mounts and anonymous volumes are unsupported. |
| Live snapshots | Use `run -d --name` with one CPU. Restores use private disks and new connections. |
| Docker | The optional [Docker CLI endpoint](CONTAINERS.md#use-the-docker-cli) supports a subset of the Engine API. BuildKit and full Compose support are unavailable. |
| Network | IPv4, loopback port forwarding and [AF_VSOCK](MACHINE.md#the-network-and-af_vsock). No IPv6. |

<a id="the-guests-processor"></a>

## How it works

[unkernel](https://github.com/pithings/unkernel) compiles Linux to WebAssembly. [wasm2blood](https://github.com/kazhiramatsu/wasm2blood) translates the kernel to [Blood](https://blood-lang.org). By default, the [guest CPU](MACHINE.md#the-guests-processor) translates arm64 programs to host instructions and interprets the instructions it cannot translate.

### Design principles

- **Rootless** — Even guest root runs inside an ordinary user's process on the host.
- **Daemonless** — The built-in commands start each machine directly.
- **Hypervisor-free** — The guest CPU runs in software without KVM or hardware virtualization.
- **Self-contained** — The kernel, CPU and virtual devices run together in one host process.
- **Independent kernels** — Each container gets its own kernel, memory and process tree.
- **Portable** — The same arm64 Linux image runs on all three supported hosts.

### Starting from a snapshot

A volume clone preserves disk data. A [machine snapshot](MACHINE.md#starting-from-a-snapshot) lets several machines resume from the same saved kernel and process state. Each restore gets its own copy-on-write memory and requires the build that created the snapshot.

<a id="machine-settings"></a>
<a id="the-network-and-af_vsock"></a>

See the machine guide to [open the console](MACHINE.md#open-the-console), [configure memory and disks](MACHINE.md#machine-settings) or [set up networking](MACHINE.md#the-network-and-af_vsock).

## Development

The [development guide](DEVELOPMENT.md) covers the harness, CPU tests, the [multi-CPU tests](DEVELOPMENT.md#multi-cpu-tests), GitHub Actions and performance goals. See the [container performance guide](CONTAINER-PERFORMANCE.md) for paired measurements and open targets.

## Licence

blood-linux's own code is under the GNU General Public License, version 2 or later ([LICENSE](LICENSE)).

**The built machine is under GPL-2.0-only** because it contains Linux and BusyBox. This covers the translated kernel, the program, snapshots and files with translated code. Running them carries no obligations. If you pass them on, you have to offer the complete source as the GPL asks. This repository and its CI publish only source code and measurements. [THIRD-PARTY.md](THIRD-PARTY.md) has the details.
