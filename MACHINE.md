# The Linux machine

[Quick start](README.md#quick-start) · [Containers](CONTAINERS.md) · [Development](DEVELOPMENT.md)

The console, `blood-linux exec` and each container start the same kind of machine. Each machine has its own Linux kernel, one or more guest CPUs and private memory. The console boots into BusyBox. A container adds an arm64 image and runs its entrypoint.

## Open the console

Follow the [quick start](README.md#quick-start) to put `blood-linux` on your `PATH` and run `blood-linux setup` once. Then use `blood-linux run` with no arguments to build the machine and open its console. At the **guest** prompt, try `uname -m`. To shut down the guest and return to the host, enter `poweroff -f` at that prompt. The guest also accepts `echo o > /proc/sysrq-trigger` for shutdown without starting another program.

Use `blood-linux build` with no arguments to build without opening a console. The CLI in `bin/` starts a separate executable, `target/machine/blood-linux`, and supplies the path to the boot archive and a cache for translated code. Keep `bin/` on your `PATH` so `blood-linux` accepts CLI commands. When calling the executable directly, supply the archive with `LINUX_INITRD`.

## Multiple CPUs

Select a whole number of guest CPUs with `--cpus N`. The default is 1. Counts from 2 through 16 select the shared-memory kernel and can all use the same build. You need Node.js for this first build (CI uses Node.js 26). The pinned unkernel SDK supplies the shared module. Node.js exits before the guest starts.

```sh
blood-linux build --cpus 2
blood-linux exec --cpus 4 cat /sys/devices/system/cpu/online
blood-linux run --cpus 2
```

The build is optional. The next command starts four CPUs and prints `0-3`. The last command starts the two-CPU console. To see a per-CPU breakdown at shutdown, use `LINUX_COUNTS=1 blood-linux run --cpus 2`. Run `grep -c '^processor' /proc/cpuinfo` at its prompt to see the number of processors. Shut down with `poweroff -f`.

Each multi-CPU machine runs in one host process. Each processor has its own worker, registers and kernel stacks. The workers share one Linux kernel, RAM and files. A separate worker delivers network and AF_VSOCK interrupts to CPU 0 when those devices are enabled. Linux schedules guest tasks and can move them between CPUs. The JIT translates guest instructions. Linux can switch tasks with the JIT enabled or disabled.

| To run two tasks | Can share guest memory | Can execute at the same time | Guest instructions |
|---|---|---|---|
| Start both in one guest with the default CPU count | Yes | No, Linux switches between them | JIT by default |
| Start two independent guests in parallel | No, each has private RAM | Yes | JIT by default |
| Start both inside one guest with `--cpus 2` | Yes | Yes | JIT on each CPU by default |

Start with one CPU for [short shell commands](CONTAINER-PERFORMANCE.md#one-guest-or-two). Starting a shared guest can cost more than the work it does. Two processes that [take turns sending messages](CONTAINER-PERFORMANCE.md#when-the-tasks-wait-for-each-other) can also finish sooner on the same CPU. For [longer, independent computations](CONTAINER-PERFORMANCE.md#fixed-work-on-one-two-and-four-cpus), try a second CPU.

- Select two or more CPUs for concurrent execution with shared memory, or to exercise CPU affinity. The host can have fewer physical cores than the guest sees.
- Each CPU has a private translation cache. The [RAM adapter](machine/ram.c) lets workers use the same memory concurrently. A bulk copy, a device borrowing guest memory or an interpreter access spanning two 64-bit words needs exclusive access. These operations can delay other CPUs.
- Guest RAM covers all processors. The [pinned kernel](https://github.com/pithings/unkernel/blob/8c60aa6/.agents/kernel/smp.md) reserves about 9 MiB per processor for emulation. Up to 10 CPUs the minimum is 128 MiB. With 11 to 16 CPUs the launcher requires 40 MiB plus 9 MiB per CPU. For example, 12 CPUs need at least 148 MiB and 16 need 184 MiB. These are [boot limits](CONTAINER-PERFORMANCE.md#minimum-guest-memory). Leave extra room for programs and large images. The 256 MiB default works for a 16-CPU BusyBox guest.
- Saved translations and snapshots require a single CPU. Leave `LINUX_SAVE`, `LINUX_SNAPSHOT`, `LINUX_CODE`, `LINUX_BOOT_CODE` and `LINUX_LEARN` unset for a multi-CPU console. Use [named volumes](CONTAINERS.md#named-volumes) for persistent container data.

The launcher selects `target/smp/blood-linux` and its boot archive. The console uses `maxcpus=N kw.smp=boot` so all CPUs are available at the first prompt. Leave CPU selection out of a custom `LINUX_CMDLINE`.

For `exec`, containers and Dockerfile RUN steps, CPU 0 boots Linux and the [kernel starts the remaining CPUs](https://github.com/pithings/unkernel/blob/8c60aa6/.agents/kernel/smp.md) once init is running. The guest command service waits for every CPU to be active before listening. This reduces synchronization at startup while preserving the requested CPU affinity for the first command.

### Two processes in the same guest

A single `run` starts Linux once. This example launches two background processes and waits for them. The parent can read both files through the guest's shared `/dev/shm`.

```sh
blood-linux run --rm --cpus 2 alpine:3.22 sh -ec '
  echo one > /dev/shm/first &
  a=$!
  echo two > /dev/shm/second &
  b=$!
  wait "$a"
  wait "$b"
  cat /dev/shm/first /dev/shm/second
'
```

The output is `one` followed by `two`. Omit `--cpus 2` to run the same two processes on one CPU. A second `blood-linux run` gets its own files, even when it uses the same image. Use `docker exec` through the [Docker endpoint](CONTAINERS.md#use-the-docker-cli) to reach an existing container.

## Machine settings

These environment variables configure the console machine. [Image runs](CONTAINERS.md#run-an-image) use their own flags and ignore inherited `LINUX_` variables.

| Variable | Effect |
|---|---|
| `LINUX_INITRD` | Boot archive. The harness uses `target/machine/initrd`. The executable looks for `initrd` in its working directory by default. |
| `LINUX_MEMORY_MIB` | Guest RAM in MiB, from 128 to 4095. The [minimum rises above 10 CPUs](#multiple-cpus). The default is 256. |
| `LINUX_CMDLINE` | Kernel command line. The default is `console=hvc0 rdinit=/init norandmaps`. Fixed addresses help the guest reuse translations. Replace `norandmaps` with `kw.aslr=1` to randomize addresses. |
| `LINUX_DISKS` | Colon-separated disk files, exposed as `/dev/wda`, `/dev/wdb` and so on. Append `,ro` to a filename for read-only access. |
| `LINUX_NET` | Comma-separated [network options](#the-network-and-af_vsock) for `eth0`. Omit this variable to leave the interface disabled. |
| `LINUX_VSOCK` | Base path for Unix sockets that carry guest `AF_VSOCK` connections. |
| `LINUX_JIT` | Set to `0` to interpret guest programs on all CPUs. The comparison profiles use `required` to fail if native code is unavailable. |
| `LINUX_COUNTS` | Set to `1` for translation statistics at shutdown. A shared machine reports native guest instructions, translations, emulator steps and flushes per CPU. |
| `LINUX_CODE` | File for native code translated during a single-CPU boot. A later machine with the same build can reuse it. |
| `LINUX_SAVE` | File to write when the single-CPU console reaches the end of its input and the guest becomes idle. |
| `LINUX_SNAPSHOT` | File to resume on single-CPU startup. Use the same executable and unchanged read-only disks. |
| `LINUX_TRY` | Input for the Linux trial restores that prepare a snapshot. The default runs `echo 'a' "b"`, `uname -a` and `poweroff -f` on separate lines. |

Attach only files you intend the guest to access. A writable disk belongs to one machine at a time. Console snapshots with `LINUX_SAVE` and `LINUX_SNAPSHOT` require read-only disks. [Live container snapshots](#live-container-snapshots) can capture writable volumes because the runtime copies every mounted disk while the guest is parked.

## Starting from a snapshot

A snapshot saves a booted single-CPU machine, including the guest's processes and memory. Use it when several runs should begin at the same point in a program. The snapshot is specific to the build that created it. Keep snapshots and translated code in private directories and out of Git. See [third-party software](THIRD-PARTY.md).

After the [quick start](README.md#quick-start), run this from the repository root. The first invocation starts a guest shell and saves it while it waits for a name. The next two invocations resume from that point with different input.

```sh
(
  set -eu
  demo=$(mktemp -d)
  trap 'rm -rf -- "$demo"' EXIT
  export LINUX_INITRD="$PWD/target/machine/initrd"
  machine=target/machine/blood-linux

  printf '%s\n' 'read -r name && echo "Hello, $name" && poweroff -f' |
    LINUX_SAVE="$demo/booted" "$machine"
  printf 'Ada\n' | LINUX_SNAPSHOT="$demo/booted" "$machine"
  printf 'Lin\n' | LINUX_SNAPSHOT="$demo/booted" "$machine"
)
```

Look for `Hello, Ada` and `Hello, Lin` in the guest output. The shell waits in `read` to avoid the 20 ms delay that BusyBox adds after each line at its interactive prompt. The shutdown command runs inside each guest. The example removes its temporary directory, including the snapshot, on exit.

### What a restore reuses

The host maps the snapshot copy-on-write. Restored machines share unchanged pages. Each gets private copies of the pages it writes. On resume, the kernel resets its clock and reseeds its random number generator.

The Linux host can prepare a console snapshot in three steps.

1. **Save sleeping tasks.** Where the executable and stacks can use fixed addresses, a trial restore starts the guest's tasks once. When they are idle, the host saves their stacks so later restores can skip that work.
2. **Keep translations.** A trial machine runs the sample input and saves the translated code needed after a restore.
3. **Record writes.** Another trial records which pages it modifies. Later machines can prepare groups of pages as needed for the first response, program execution and shutdown. This avoids taking a separate page fault for every write.

Set `LINUX_TRY` to representative input for the guest program. The [implementation](machine/snapshot.c) runs the trial restores on Linux. macOS can save and restore the initial snapshot directly.

### Live container snapshots

The [named container commands](CONTAINERS.md#live-snapshots) use the single-CPU park point and a separate on-disk format. The original keeps running after the save. No trial restore runs the application. Each `restore` starts a new host machine, maps saved memory privately and resumes the original guest processes. The machine checks the kernel and executable build IDs before using saved code.

1. The [session owner](harness/blood/live.blood) opens a detachable guest terminal with the kwtty service. The guest assigns the main PID. Each named machine has a private Unix socket and an inbound-only virtual network. Ports are optional.
2. The [host socket listener](net/stack/vsock.blood) accepts a local `SAVE` request only when the main session is alone and TCP clients have closed. The [network thread](machine/net.c) requests IRQ 8 and waits for the kernel. At the park point, all tasks are at rest and the host rechecks device queues.
3. The [machine](machine/snapshot.c) skips free pages and writes memory and translations to private staging storage. It supplies the device and inode of each open disk. The [harness](harness/blood/checkpoint.blood) verifies the locked files and copies them in device order. Disk I/O is synchronous. An acknowledgement releases the guest. A disconnect, copy error or timeout also releases it and prevents publication.
4. After guest release the harness syncs the private copies through descriptors it has held since creation. The manifest binds the memory and disk files to their identities, sizes and timestamps. A rename publishes the complete directory. These checks detect accidental changes. The store must be trusted. Restores can read concurrently while deletion waits.
5. The runtime opens the saved memory read-only and gives the machine new disk files through inherited descriptors. It preserves read-only mounts and checks sizes and access modes. After the guest resets its transports, the [client](harness/linux/session.blood) attaches to the saved terminal and verifies the original guest PID. Host clients reconnect to the new loopback ports.

The launcher holds a lock until the session relay takes ownership. The machine inherits the relay's lock and checks its parent. If the relay dies, the machine exits and releases its disks. `wait` reports 125 if the relay could not record a guest exit status. `rm` then removes the abandoned instance and its private socket.

For a temporary, writable disk restored by sparse copying on Linux, the harness starts writeback before resuming. The machine receives the same open file description and honors guest flush requests. The [paired measurements](CONTAINER-PERFORMANCE.md#private-disks-on-restore) include a committed update and clean shutdown.

`LINUX_LIVE`, `LINUX_LIVE_OWNER`, `LINUX_LIVE_FD` and `LINUX_DISK_FDS` belong to this internal exchange. Use the CLI to keep the descriptors, locks and resume point together. The shared-memory build rejects live snapshots.

## The guest's processor

The [kernel builder](harness/blood/kernel.blood) extracts the initramfs and translates unkernel's WebAssembly kernel to Blood. The [host](machine/) supplies the console, disks, clocks, randomness, task stacks and snapshots. The [guest CPU](cpu/guest/) translates arm64 Linux programs while they run. The translator can call unkernel's emulator for instructions outside its supported set.

Linux can switch tasks and migrate them between CPUs with translation enabled. The single-CPU builder installs the translator at `kw_run`. The pinned shared kernel inlines that function. The [shared builder](harness/blood/outline.blood) checks the enclosing function's digest and extracts the emulator from the local module before conversion. A changed function stops the build so the call boundary can be reviewed.

### How CPUs share memory

Each worker owns its registers, translation cache and page mappings. Linux keeps the task's architectural state in guest RAM between runs. The [dispatcher](machine/shared.blood) can hand one instruction to the kernel's SMP emulator and resume translation with the remaining instruction budget. When an unsupported operation interrupts an exclusive sequence, the emulator keeps the rest of that time slice. A store can fail and retry after the handoff.

- Generated code checks the CPU's pending interrupts, the shared code epoch and requests for exclusive RAM access at each block entry, including direct branches. A block contains at most 64 guest instructions. A pending request can therefore interrupt a linked loop.
- For a [short loop with a forward exit](CONTAINER-PERFORMANCE.md#guarded-loops), the loop header and the path into its body can share a block. Taking the exit returns the unused part of the instruction budget before jumping. The loop stays on one instruction page. Every back edge and every direct entry into the body still goes through the entry checks.
- Linux tells each affected CPU about page-table changes. Both the interpreter and the JIT invalidate cached mappings, including fast paths for the stack. Switching address spaces drops the CPU's cached mappings.
- Each CPU tracks physical frames that supplied instructions. A store through another virtual mapping of the same frame takes the checked path. When one CPU executes `IC IVAU`, the other workers see the new epoch and recheck their code before continuing.
- Translation reads page tables and instructions through aligned atomic loads. Each worker decodes from a private copy. When Linux remaps a page, the worker compares the 64-byte lines that contributed to the cached code against guest RAM before reuse. The JIT reserves 64 MiB of virtual address space per CPU for native code, plus private tables and copies of translated instructions. The host backs those pages as the workers touch them.
- Both hosts translate single-register `LDXR`/`STXR` pairs, their acquire and release variants, `CLREX`, `LDAR` and `STLR`. They check the address, width and observed value before committing a store atomically. Like the underlying emulator, this check can miss an intervening write that restores the original value (the ABA case). Paired exclusives use the shared emulator.
- The JIT also handles atomic add (`LDADD`), swap (`SWP`) and compare-and-swap (`CAS`). On arm64 it checks for the Large System Extensions (LSE). On x86-64 it uses locked memory operations. A guest `DMB` issues a full memory barrier on either host. The emulator handles the remaining LSE operations, missing host instructions, `DSB`, `ISB` and `IC IVAU`.

### On arm64

Many instructions use the host instruction directly after register renumbering. The guest kernel still controls address translation, permissions and faults.

- **Memory access** uses a table of 4,096 entries with two candidate slots per page. Generated code can check the entry that a previous access used in five instructions. Several accesses with the same base register can share a check. On a miss, the translator walks the guest page tables.
- **Branches** link up to 12 blocks. A fixed branch can cross a page boundary after checking a bit for the target mapping. The first successful lookup can install that check. Remapping clears the bit and each process starts with its own set. Returns and indirect jumps use a hash table.
- **Code changes** invalidate translations. The translator checks a page against the saved copy before executing it. On one CPU stable pages can be write-protected so a write signals a change.
- **Reuse across boots** on one CPU uses `LINUX_CODE`. A snapshot also carries its own translations. The machine checks code pages before reuse and checks the build that produced the file.

### On x86-64

The [x86-64 translator](cpu/guest/x64_block.blood) uses the same memory and control-flow checks. It keeps nine frequently used guest registers in host registers and the remainder in memory. It can keep the guest flags in host flags until another instruction needs them. For operations with different floating-point semantics, a NaN, infinity or result near underflow can send the instruction to the emulator.

Translation requires AVX and AVX2 with OS support, SSE4.2, FMA, F16C, BMI1, BMI2, LAHF and LZCNT. If a required feature is missing, the guest uses the interpreter. PCLMULQDQ and SHA-NI are optional. The [CPU tests](DEVELOPMENT.md#cpu-tests) check both translators.

## The network and AF_VSOCK

With `LINUX_NET` enabled, each guest gets a private IPv4 network at `10.0.2.0/24`. Its address is `10.0.2.15`, the gateway is `10.0.2.2` and DNS is at `10.0.2.3`. The [network stack](net/stack/) runs in a host thread, answers ARP and DHCP, uses the host resolver and opens host sockets for TCP connections, UDP ports and ICMP echo requests. No host interface setup is required.

| `LINUX_NET` value | Result |
|---|---|
| `on` | Allow connections to other hosts. |
| `loopback` | Also make host services on `127.0.0.1` reachable through the guest's gateway. |
| `8080:80` | Forward host TCP connections to `127.0.0.1:8080` to guest port 80. |
| `inbound,8080:80` | Accept forwarded connections on the same port and disable guest-initiated outbound connections. |

The stack terminates TCP connections and acknowledges guest data once it holds the bytes in memory. The host uses its own TCP stack for delivery. At shutdown it tries to drain pending data and gives up after two seconds without progress. The stack drops IP fragments and has no IPv6 support. The [network tests](net/test/main.blood) simulate losing one in 50 frames and one in eight. They also send 200,000 malformed frames and verify that the stack can still exchange data. See [harness commands](DEVELOPMENT.md#harness-commands) for the test suite.

[AF_VSOCK](net/stack/vsock.blood) works independently of IP networking. The host uses Unix sockets with Firecracker-style names. With `LINUX_VSOCK=/tmp/vm`, a guest connection to host port 52 reaches `/tmp/vm_52`. In the other direction, connect to `/tmp/vm` and write `CONNECT 80\n` to reach guest port 80. The host replies with a line starting with `OK`. Open streams end when restoring from a snapshot.
