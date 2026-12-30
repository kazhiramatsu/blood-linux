# Rules for working on this repository

- **Everything in this repository is in English**: code, comments, commits, documents, charts.
- **Nothing made from the kernel goes in**: no translated code, no kernel or BusyBox binaries, no snapshots, no initramfs, and none of them in CI artifacts. They are under GPL-2.0-only and would need their complete source next to them. CI downloads, translates and measures. See [THIRD-PARTY.md](THIRD-PARTY.md).
- **Heavy work runs on GitHub Actions**: building the kernel (11 GB of memory), measuring, booting many times. Locally: `./harness.sh translator`, the tests in `cpu/test`, and single checks of a few seconds.
- **Limits live in `harness/blood/kpi.blood` only.** Ask before loosening one.
- **Blood and a little C, no Rust**: the harness is written in Blood as well. C is for what has to run without a runtime (`machine/`), Go for the comparison with go-linux. Everything goes through `./harness.sh`.
- **Measure, do not guess.** One optimization per commit, with its effect on time and instructions. Undo what does not help.
- **Correctness first.** A fixed bug gets a test that finds it. Faults in the translator of the guest's code show up as random crashes in the guest, so `cpu/test` compares it with the processor itself.
- **Never compare times of different CI runs**: the runners differ in speed by a quarter. Every KPI for speed is a ratio within one run.
