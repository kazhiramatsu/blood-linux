# blood-linux

blood-linux runs a Linux machine inside one ordinary process. [unkernel](https://github.com/pithings/unkernel) compiles the Linux kernel to WebAssembly, and [wasm2blood](https://github.com/kazhiramatsu/wasm2blood) translates it to [Blood](https://blood-lang.org).

The idea comes from goccy's [go-linux](https://github.com/goccy/go-linux), which does the same with Go.

> This is an experiment. [What works](#what-works) says what is missing, and that is a lot.

## Design principles

Our goal is to run the same kernel and programs faster while preserving six properties.

- **Rootless** — You can boot Linux and run containers as a regular host user, even when a program runs as root inside the guest.
- **Daemonless** — The built-in commands run without a background service. The [Docker CLI endpoint](CONTAINERS.md#use-the-docker-cli) is optional.
- **Hypervisor-free** — The [guest CPU](#the-guests-processor) translates or interprets arm64 instructions in software, without KVM or hardware virtualization.
- **Self-contained** — The guest kernel, CPU and virtual devices all run in the same host process.
- **Independent kernels** — Each [container](CONTAINERS.md) boots its own Linux kernel with its own memory and process tree.
- **Portable** — The same Linux arm64 programs run on Linux (arm64 or x86-64) and macOS (Apple silicon).

## Persistent volumes and independent clones

To test two migrations in parallel, initialize [PostgreSQL 16](CONTAINERS.md#clone-a-postgresql-database) once on a [named volume](#named-volumes) called `pg-base`. Load your test data and shut down PostgreSQL cleanly. The volume survives container removal. Once all readers and writers have detached, clone it for each test.

```sh
./harness.sh volume clone pg-base test-a
./harness.sh volume clone pg-base test-b
```

Mount each clone at `/var/lib/postgresql/data` in a separate container. Each server gets its own Linux kernel and a writable copy of the original data, including credentials. Writes to `test-a` leave `test-b` and `pg-base` unchanged.

Reusing the database skips `initdb`. At [`7d8aaaf`](https://github.com/kazhiramatsu/blood-linux/commit/7d8aaaf), we measured the time from `volume create` or `volume clone` through the first authenticated SQL response. Each row shows medians from [five paired trials](CONTAINER-PERFORMANCE.md#initialized-postgresql-volumes) on one runner, with the PostgreSQL 16 Alpine image already local, `pg-base` ready and the optional blood-linux Engine running.

| Linux host | New database | Cloned database | Time saved |
|---|---:|---:|---:|
| [arm64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52914997642/job/163821254031) | 3,303.8 ms | 493.6 ms | 85.1% |
| [x86-64](https://github.com/kazhiramatsu/blood-linux/actions/runs/52914997642/job/163822001489) | 2,463.2 ms | 491.7 ms | 80.0% |

Both jobs used sparse copies. The savings came before PostgreSQL accepted connections. The first login itself took longer on both clones. The separate comparisons with go-linux and native Docker still use empty databases.

## Performance

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../kpi/speed-dark.svg">
  <img alt="Run time and peak memory of each workload relative to unkernel, with marks for go-linux" src="../kpi/speed-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../kpi/start-dark.svg">
  <img alt="Time from starting a program until its shell answers" src="../kpi/start-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../kpi/progress-dark.svg">
  <img alt="Run time, memory and starting times from the first commit to the latest" src="../kpi/progress-light.svg">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../kpi/containers-dark.svg">
  <img alt="Container build, start, import, exec and PostgreSQL times relative to go-linux and native Docker" src="../kpi/containers-light.svg">
</picture>

GitHub Actions measures both Linux hosts on every push to `main`. The charts above show ARM. The `kpi` branch keeps the results and charts for each architecture separately.

| Host | Latest measurements | History | Charts |
|---|---|---|---|
| ARM | [KPI.md](../kpi/KPI.md) | [history.tsv](../kpi/history.tsv) | [Run time and memory](../kpi/speed-light.svg) · [Start](../kpi/start-light.svg) · [Progress](../kpi/progress-light.svg) · [Containers](../kpi/containers-light.svg) |
| x86-64 | [KPI.md](../kpi/x86-64/KPI.md) | [history.tsv](../kpi/x86-64/history.tsv) | [Run time and memory](../kpi/x86-64/speed-light.svg) · [Start](../kpi/x86-64/start-light.svg) · [Progress](../kpi/x86-64/progress-light.svg) · [Containers](../kpi/x86-64/containers-light.svg) |

unkernel runs in Node.js here, with its JIT, and go-linux with its JIT for basic blocks. All three run the same BusyBox on a kernel with one processor.

## Usage

You need Linux on ARM, Linux on x86-64, or macOS on ARM, and Git, curl, cpio, clang, on Linux also lld, and 11 GB of memory for the build, which takes about five minutes.

```sh
./harness.sh setup   # download the pinned Blood, wasm2blood and unkernel into .tools
./harness.sh run     # translate the kernel, build the machine, boot it to a shell
```

Run a command directly, or give it a Linux arm64 image. The first image run pulls missing layers over HTTPS.

```sh
./harness.sh exec /bin/uname -m
./harness.sh run --rm alpine:3.22 /bin/echo ready
./harness.sh docker build -t example examples/hello
./harness.sh run example
```

### Named volumes

Attach a [named volume](CONTAINERS.md#named-volumes) with `-v` or `--mount`. Only the guest mounts the ext4 disk, so you can run these commands as a regular host user without a Docker daemon. Creating a volume requires `mke2fs` from `e2fsprogs`.

Use fresh names for this example. The two read-only mounts show that the original and the clone keep different values after the writers exit.

```sh
./harness.sh volume create seed
./harness.sh run --rm -v seed:/db alpine:3.22 sh -c 'echo original > /db/value'
./harness.sh volume clone --verbose seed trial
./harness.sh run --rm -v trial:/db alpine:3.22 sh -c 'echo changed > /db/value'
./harness.sh run --rm -v seed:/db:ro alpine:3.22 cat /db/value  # original
./harness.sh run --rm -v trial:/db:ro alpine:3.22 cat /db/value # changed
./harness.sh volume rm trial seed
```

`--verbose` reports the copy method. On APFS and Linux filesystems that support reflinks, clones use copy-on-write and share unchanged disk blocks. Elsewhere the harness makes a sparse copy. In a [separate XFS test](https://github.com/kazhiramatsu/blood-linux/actions/runs/52911375005), cloning the PostgreSQL volume alone took a median of 1.80 ms on arm64 and 2.54 ms on x86-64.

[Working with containers](CONTAINERS.md) covers Dockerfiles, archives, [PostgreSQL clones](CONTAINERS.md#clone-a-postgresql-database), the local Docker CLI endpoint and its limitations. The [performance guide](CONTAINER-PERFORMANCE.md) explains the comparisons and open targets.

### Machine settings

The machine is `target/machine/blood-linux`. `poweroff -f` ends it, and `echo o > /proc/sysrq-trigger` does so without starting a program. It takes its settings from the environment:

| Variable | Meaning |
|---|---|
| `LINUX_INITRD` | the initramfs, `target/machine/initrd` |
| `LINUX_MEMORY_MIB` | guest RAM in MiB, 128 to 4095, with 256 as the default |
| `LINUX_CMDLINE` | the kernel's command line, `console=hvc0 rdinit=/init norandmaps`. As in unkernel, programs get the same addresses every time, and find the code again that was translated for earlier ones; `kw.aslr=1` in place of `norandmaps` gives them random ones |
| `LINUX_DISKS` | files for the guest's disks `/dev/wda`, `/dev/wdb` and so on, with `:` between them. The guest can only read a disk with `,ro` behind its name. A snapshot can only have disks of that kind, and goes on with the same ones |
| `LINUX_NET` | gives the guest a network, `eth0`. A list with `,` between its words: `on` lets it reach other hosts, `loopback` also what listens at 127.0.0.1 on this one, and `8080:80` leads who connects to port 8080 of 127.0.0.1 to port 80 of the guest. Add `inbound` to permit only forwarded connections |
| `LINUX_VSOCK` | gives the guest `AF_VSOCK`, with Unix sockets on the host that are named as in Firecracker. With `/tmp/vm`, a program in the guest that connects to port 52 of the host reaches `/tmp/vm_52`. Who connects to `/tmp/vm` and writes the line `CONNECT 80` reaches port 80 in the guest, and reads a line with `OK` first |
| `LINUX_JIT` | `0`: interpret the guest's code instead of translating it |
| `LINUX_CODE` | file for the translated code of machines that boot: the first one writes it when it ends, later ones use it |
| `LINUX_SAVE` | keep the machine in this file once its console input has ended and it has nothing left to do |
| `LINUX_TRY` | console input for the first machines from a new snapshot, which find out what a start needs; `echo 'a' "b"`, `uname -a` and `poweroff -f` if not set |
| `LINUX_SNAPSHOT` | go on from this file instead of booting |

### Starting from a snapshot

A machine that has booted can be kept in a file. Later ones go on from there, each with a copy of its own:

```sh
export LINUX_INITRD=$PWD/target/machine/initrd
printf 'while read -r line; do eval "$line"; done\n' | LINUX_SAVE=booted target/machine/blood-linux
printf 'uname -a; poweroff -f\n' | LINUX_SNAPSHOT=booted target/machine/blood-linux
```

The shell of this one waits in `read`. At its prompt BusyBox sleeps for 20 ms after each line, on any machine, which is ten times as long as the start itself.

The file is mapped copy-on-write, so a machine only takes time and memory for the pages it touches, and machines share the rest. The kernel sets its clock and seeds its random numbers again. A snapshot only works with the build that made it.

Three machines work on each new snapshot before it is ready:

1. unkernel's kernel can bring all its tasks to rest so that everything about them is in its memory. A machine that goes on from there has to start more than thirty tasks again, most of which only go back to sleep. So the first machine does this once, waits until all of them sleep, and writes a snapshot that has their stacks as well.
2. The code that the second one translates for the guest is put into the file.
3. The third learns which pages are written. Later machines get these in a few system calls instead of one page fault each: those for the first answer at the start, the others after that answer, when the shell starts a program, and when the machine switches off.

`LINUX_TRY` makes the last two more like what the machines will do; other code is translated when a machine needs it.

## How it works

1. **The kernel** (`harness/blood/kernel.blood`): takes unkernel's Wasm module, gives it a memory of its own, translates it with wasm2blood and connects it to the host.
2. **The host** (`machine/`): what the kernel asks of the outside. A console, disks, clocks, random numbers, a stack for each task, and snapshots.
3. **The guest's processor** (`cpu/guest/`): programs in the machine are ordinary arm64 programs for Linux. unkernel has an emulator for them, which was the slowest part by far. blood-linux translates their code while it runs.

### The guest's processor

On an arm64 host, most instructions are copied as they are, with some registers renumbered. What touches memory cannot be copied: the guest's addresses are its own, and every access has to go through the page tables that the guest's kernel keeps.

- **Memory**: a table of 4,096 entries says where the guest's pages are, with two places for each page, so that two pages in use never drive each other out. Each access remembers the entry that it needed last and only checks that it is still the right one, which takes five instructions. Several accesses with the same base register share one check. When the entry is missing, translated code walks the kernel's page tables itself.
- The translator follows **control flow** for up to 12 blocks at a time. On ARM, a fixed branch can jump directly across a page boundary after checking one bit for that mapping. The first successful lookup can install the check if the target was still untranslated. A remap clears the bit, and every process starts with a fresh set. Returns and indirect jumps use a hash table.
- **Changed code**: a page that holds translated code is compared with its copy before it runs again. If it never changes, the host write-protects it instead, and the first write ends that.
- **Kept code**: machines that boot run the same programs each time, so the first one can leave its translated code in a file for the others (`LINUX_CODE`). A snapshot has its own. Pages from there are compared as well before they run, and a file only fits the build that made it.
- **What it does not know** goes to unkernel's emulator, one instruction at a time.

An x86-64 host has another translator for the instructions themselves (`cpu/guest/x64*.blood`); all of the above is the same. The host has only 16 general registers, so the nine that programs use most stay in registers, and the others in memory. The guest's flags are the host's as long as nothing in between needs them, and are only written down if someone may read them later. Where the two processors compute differently, the result decides: if it is not a number, does not fit, or lies just at the border of an underflow, the emulator does that instruction again.

Mistakes here show up as random crashes in the guest, so `cpu/test` compares translated code with the processor itself: each instruction, random sequences, compiled C functions, and whole BusyBox programs whose pages move while they run. An x86-64 processor cannot say what is right, so there the tests compare with what one on ARM has written down.

### The network and AF_VSOCK

The guest is alone in a network of its own, 10.0.2.0/24, with the same addresses as in unkernel: it is 10.0.2.15, the gateway 10.0.2.2, the name server 10.0.2.3. It takes no rights on the host and no settings there. `net/stack`, in Blood, answers ARP and DHCP, and makes a socket of the host for every TCP connection, UDP port and echo that the guest begins. The name server is the host's own.

It runs in a thread of its own, which exists only with `LINUX_NET`. TCP ends there: what the guest sends is confirmed once it is in memory here, and goes on through the host's own TCP. So when the guest is switched off, the machine passes on what is left before it ends, and gives up only if the host takes nothing for two seconds. The guest cannot reach what this host offers only to itself unless `loopback` allows it. Parts of larger IP packets are dropped, and there is no IPv6.

`./harness.sh network` tests it without a kernel, against a small TCP written for that, over a cable that loses one frame in 8 or 50, and with 200,000 frames that make no sense.

`AF_VSOCK` works without a network, in the same thread (`net/stack/vsock.blood`). Streams do not go on after a start from a snapshot; the guest sees them end.

## What works

- **Hosts**: Linux on ARM and on x86-64, and macOS on ARM. CI measures on Linux only. A start from a snapshot takes about 3 ms on macOS. On x86-64, translation requires AVX and AVX2 with OS support, SSE4.2, FMA, F16C, BMI1, BMI2, LAHF and LZCNT. If any are missing, the guest runs in the interpreter. PCLMULQDQ and SHA-NI are optional.
- **The default guest**: one processor, a console, disks, a network, `AF_VSOCK`, an initramfs with BusyBox, and 256 MiB of memory by default. Each container boots a separate Linux machine.
- **Experimental**: a separate Linux console machine with two processors and 256 MiB of shared memory.
- **Missing**: x86-64 guest programs and multiple processors in the regular machine and containers.

## Development

The [shared-memory check](cpu/shared/threadmem.wat) runs two instances with separate globals and one shared memory. It covers atomic updates, waiting, notification and a polling loop. `./harness.sh shared` builds its own pinned wasm2blood on first use. The default single-processor Linux machine also lets guest applications share files and memory through `/dev/shm`.

Select `smp` in the [Profile workflow](.github/workflows/profile.yml) for the two-CPU Linux check. The harness loads the shared module from the pinned SDK, builds a console machine under `target/smp`, and boots it three times. On every boot two shell processes pin themselves to different guest CPUs, wait for each other, compute a sum, check their CPU in `/proc/self/stat` and exchange results through files. Both must exit successfully before shutdown. The shared machine interprets guest programs. It has no disks, network, container support, saved code or snapshots. Its build and measurements are separate from the default machine and all speed comparisons.

These conditions must hold in each of the six workload comparisons. CI fails if any is missed.

- blood-linux **is faster than go-linux**, with its JIT.
- blood-linux **is faster than unkernel** in Node.js, with its JIT, and needs less memory.
- All outputs are the same.

The container goal is to beat go-linux and native Docker on **all eleven measured operations**, including both the first PostgreSQL login and fresh connections to a running server. Each comparison uses a ratio of medians on a single runner. A tie misses the goal. Missing required results fail CI. Docker runs on native arm64 and the go-linux comparison runs on both architectures.

A machine restored from a snapshot should answer within 2.5 times the native BusyBox `sh` time. Regression checks use comparable results on the same processor model. Compare speed ratios from paired measurements. Runner speeds vary too much to compare elapsed times across jobs. [KPI.md](../kpi/KPI.md) shows which conditions hold at the moment.

```sh
./harness.sh check            # types, lints, and the guest's processor against the host's; x86-64 needs --notes
./harness.sh translator       # build only the translator of the guest's code (seconds)
./harness.sh shared           # check Wasm shared memory on two workers, with wat2wasm from WABT
./harness.sh smp              # build and check the separate two-CPU console on Linux
./harness.sh network          # test the network without a kernel (seconds)
./harness.sh boots            # boot many times, try disks, network and snapshots, measure nothing
./harness.sh docker-tests     # upstream Docker CLI cases, the example build and live exec
./harness.sh volume-tests     # check named volumes and independent clones without Docker
./harness.sh volume-tests --postgres --repeat 5  # verify PostgreSQL persistence and time five pairs
./harness.sh postgres         # connect to a new PostgreSQL 16 database, write and read a row
./harness.sh image-starts     # time Alpine build, start, live exec and import vs go-linux
./harness.sh docker-times     # compare both Docker Engine sockets on an arm64 GitHub runner
./harness.sh measure          # measure and judge the KPIs, draw the charts
./harness.sh definitions      # how each KPI is measured
./harness.sh profile starts   # where time goes during a start
./harness.sh profile containers --baseline DIR --suite all  # paired Actions experiment
./harness.sh blood            # is there a newer release of Blood? --update pins it
```

The harness is written in Blood, like most of blood-linux. `harness.sh` downloads the pinned compiler, builds the harness with it, and runs it.

GitHub Actions runs CI, including kernel builds, repeated boots, [ten upstream Docker CLI tests](CONTAINER-PERFORMANCE.md#inputs-and-correctness) on Linux, PostgreSQL and performance measurements. The PostgreSQL check needs `psql` and `pg_isready` on the runner.

On all three hosts, the [volume suite](.github/actions/volumes/action.yml) uses `mke2fs` and the Docker client against a private blood-linux socket. It verifies that a committed row survives container removal and recreation, runs two clones concurrently and checks that writes stay independent. After shutdown, `e2fsck -fn` checks all three disks without modifying them.

For the six workload memory comparisons, GitHub Actions runs nine fresh processes each for blood-linux and unkernel with translation. Each process runs the same three rounds. The memory ratio uses the median of each engine's peak RSS. Only the first process supplies time and instruction counts. Additional pairs alternate engine order and check every checksum. See `run.ENGINE.WORKLOAD.peak_mb.sample.0` through `.8` in [results.tsv](../kpi/results.tsv) for individual peaks. Earlier rows in the history used one process per workload.

A machine from a snapshot answers in about a millisecond, so how the time is taken matters. The harness starts a machine and a native BusyBox `sh` by turns, 200 times each, and compares the medians. The time ends when the answer arrives. A small C program ([start.c](harness/programs/start.c)) does this, because a larger one takes longer to start others. While it waits, it keeps asking for output instead of sleeping, because otherwise the time that Linux takes to wake it up would count as well, on both sides.

Blood is released almost daily. If there is a newer version than the pinned one, a daily run on GitHub Actions tests and measures blood-linux with it.

## Licence

blood-linux's own code is under the GNU General Public License, version 2 or later ([LICENSE](LICENSE)).

**What you build is under GPL-2.0-only**, because it contains Linux and BusyBox: the translated kernel, the program, snapshots and files with translated code. Running them carries no obligations. If you pass them on, you have to offer the complete source as the GPL asks. This repository and its CI publish only source code and measurements. [THIRD-PARTY.md](THIRD-PARTY.md) has the details.
