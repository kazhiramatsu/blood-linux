# Third-party software

This repository holds only blood-linux's own code, which is under the GPL, version 2 or later ([LICENSE](LICENSE)). It contains no part of Linux, BusyBox or unkernel, neither as source nor translated or compiled.

`blood-linux setup` and `blood-linux build` download and make the rest on your machine, in the directories `.tools` and `target`, which Git ignores.

## What the built machine contains

`target/machine/` is made from the npm package [`unkernel`](https://www.npmjs.com/package/unkernel/v/0.3.0-261211-8c60aa6), version 0.3.0-261211-8c60aa6, at a pinned checksum. The package is `MIT AND GPL-2.0-only`. It holds:

- **Linux** with unkernel's patches, among them its `arch/wasm`, which is based on [linux-wasm](https://github.com/joelseverin/linux-wasm) by Joel Severin: GPL-2.0-only.
- **unkernel**'s own code in the kernel, its emulator of the guest's processor among it: GPL-2.0-or-later.
- **BusyBox** 1.37.0 from Alpine Linux's package `busybox-static`, in the initramfs: GPL-2.0-only. It is linked with **musl**: MIT.
- **unkernel's programs** in the initramfs: GPL-2.0-or-later.

The source of all of this, and the way it is built, is at <https://github.com/pithings/unkernel>, commit 8c60aa6. Its [THIRD-PARTY.md](https://github.com/pithings/unkernel/blob/main/THIRD-PARTY.md) has the notices, and a copy is in `.tools/unkernel/package/`.

Translating the kernel to another language does not change its licence. These are works based on Linux, and so under GPL-2.0-only as a whole:

- the generated Blood package `target/machine/kernel`,
- the program `target/machine/blood-linux`,
- the shared WebAssembly module, generated package, initramfs, library and multi-CPU machine under `target/smp/`,
- console and live container snapshots, which hold a copy of the kernel's memory and of every program that was running.

Keep the machine store private. This includes `instances-v1` and `snapshots-v1` under `BLOOD_IMAGE_STORE` (by default `.images/`). Live state can contain application data and credentials. Keep it out of Git, image archives and CI artifacts.

**You may build and run them without further obligations. If you give one to others, the GPL applies**: among other things you have to offer the complete corresponding source, which includes unkernel's sources, Linux with its patches, BusyBox, this repository and wasm2blood. This is a summary, not legal advice.

## Tools

These are used to build, test or compare, and are not part of the machine:

- [Blood](https://blood-lang.org) 0.0.28, the compiler. Its runtime library is linked into what it builds.
- [WABT](https://github.com/WebAssembly/wabt) supplies `wat2wasm` for the standalone shared-memory test.
- [wasm2blood](https://github.com/kazhiramatsu/wasm2blood), which translates WebAssembly to Blood.
- [go-linux](https://github.com/goccy/go-linux) v0.4.1 (MIT) with [linuxwasm2go](https://github.com/goccy/linuxwasm2go) (GPL-2.0-only), only for measuring.
- [Node.js](https://nodejs.org) for measuring and for loading the shared module from the pinned SDK for a multi-CPU build.

## Container tests

The harness downloads [docker/cli at the pinned commit](https://github.com/docker/cli/tree/0fd480722286da80ac4d4210f56102c5b9100efe) and verifies its SHA-256 before building the client and running selected upstream tests. Its source and binaries stay in a temporary directory on the runner.

The [Alpine](https://hub.docker.com/_/alpine) and [PostgreSQL](https://hub.docker.com/_/postgres) Docker Official Images are pinned by digest in the harness. The runner downloads these images for the tests and removes them afterwards. No test image, layer, guest program, database or snapshot is published. Images pulled or built by a user stay in the local image store, outside Git.
