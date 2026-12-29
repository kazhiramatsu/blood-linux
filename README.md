# blood-linux

blood-linux runs a Linux machine inside one ordinary process. The kernel is Linux itself, compiled to WebAssembly by [unkernel](https://github.com/pithings/unkernel) and translated to [Blood](https://blood-lang.org) by [wasm2blood](https://github.com/kazhiramatsu/wasm2blood). It needs no root, no KVM and no daemon.

The idea comes from goccy's [go-linux](https://github.com/goccy/go-linux), which does the same with Go. blood-linux is about speed: how much faster can the same kernel run the same programs?

> This is an experiment. [What works](#what-works) says what is missing, and that is a lot.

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

GitHub Actions measures all of this again on every push to `main`, on Linux on ARM. The numbers are in [KPI.md](../kpi/KPI.md) and the data behind the charts is in [history.tsv](../kpi/history.tsv), both on the `kpi` branch.

unkernel runs in Node.js here, with its JIT, and go-linux with its JIT for basic blocks. blood-linux interprets the guest's code. All three run the same BusyBox on a kernel with one processor.

## Usage

You need Linux on ARM, Rust, Git, curl, cpio, clang with lld, and 11 GB of memory for the build, which takes about five minutes.

```sh
cargo harness setup   # download the pinned Blood, wasm2blood and unkernel into .tools
cargo harness run     # translate the kernel, build the machine, boot it to a shell
```

The machine is `target/machine/blood-linux`. `poweroff -f` ends it. It takes its settings from the environment:

| Variable | Meaning |
|---|---|
| `LINUX_INITRD` | the initramfs, `target/machine/initrd` |

## How it works

1. **The kernel** (`harness/src/kernel.rs`): takes unkernel's Wasm module, gives it a memory of its own, translates it with wasm2blood and connects it to the host.
2. **The host** (`machine/`): what the kernel asks of the outside. A console, clocks, random numbers, and a stack for each task.
3. **The guest's processor**: programs in the machine are ordinary arm64 programs for Linux. unkernel's emulator runs them, which is the slowest part by far.

## What works

- **Hosts**: Linux on ARM.
- **The guest**: one processor, a console, and an initramfs with BusyBox, and 256 MB of memory.
- **Missing**: disks, network, more than one processor, x86-64 programs. unkernel and go-linux have all of these.

## Development

The yardstick is unkernel: blood-linux **must be faster** than unkernel in Node.js when both interpret the guest's code, **and need less memory** in every workload, and all outputs must be the same. Beyond that, the goals are to beat unkernel with its JIT, to beat go-linux and to start a machine as fast as a process. CI fails if a condition is missed or a value gets worse than in the previous commit.

```sh
cargo harness check         # formatting, lints
cargo harness measure       # measure and judge the KPIs, draw the charts
cargo harness definitions   # how each KPI is measured
```

`build` and `measure` are heavy, so normally leave them to GitHub Actions.

## Licence

blood-linux's own code is under the GNU General Public License, version 2 or later ([LICENSE](LICENSE)).

**What you build is under GPL-2.0-only**, because it contains Linux and BusyBox: the translated kernel and the program. Running them carries no obligations. If you pass them on, you have to offer the complete source as the GPL asks. This repository and its CI publish only source code and measurements. [THIRD-PARTY.md](THIRD-PARTY.md) has the details.
