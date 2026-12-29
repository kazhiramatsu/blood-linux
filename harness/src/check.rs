//! Tests that need no kernel: the translator of the guest's code against the processor itself.

use crate::{Result, build, fail, measure::Results, tools::Tools};
use std::{
    fs,
    path::PathBuf,
    process::{Command, Stdio},
    thread,
};

/// The BusyBox of the initramfs. It is a static program for Linux on ARM.
pub fn busybox(tools: &Tools) -> Result<PathBuf> {
    let dir = tools.build().join("initramfs");
    let path = dir.join("bin/busybox");
    if !path.exists() {
        fs::create_dir_all(&dir)?;
        let archive = fs::File::open(tools.initramfs())?;
        // cpio also complains about the device files, which only root can make.
        Command::new("cpio").args(["-id", "--quiet", "bin/busybox"]).stdin(archive).stderr(Stdio::null()).current_dir(&dir).status()?;
        if !path.exists() {
            return fail("the initramfs holds no bin/busybox");
        }
    }
    Ok(path)
}

/// Every instruction, alone and in sequences, and whole programs, each compared with the processor or with one instruction
/// at a time. The test ends with an error if anything differs.
pub fn processor(tools: &Tools, results: &mut Results) -> Result<()> {
    build::cpu_test(tools)?;
    let (test, sh) = (tools.cpu_test(), busybox(tools)?);
    let one = |only: &str| {
        let mut c = Command::new(&test);
        c.env("ONLY", only).env("PAGES", "300");
        c
    };
    let mut programs = Command::new("bash");
    programs.arg(tools.root.join("cpu/test/programs.sh")).arg(&test).arg(sh).current_dir(tools.build());
    let parts = [
        ("registers", one("r")),
        ("faults", one("n")),
        ("moved code", one("c")),
        ("memory", one("m")),
        ("sequences", one("s")),
        ("functions", one("f")),
        ("programs", programs),
    ];
    let outputs: Vec<_> = thread::scope(|s| {
        let running: Vec<_> = parts.into_iter().map(|(name, mut c)| s.spawn(move || (name, c.output()))).collect();
        running.into_iter().map(|r| r.join().unwrap()).collect()
    });
    let mut failed = 0;
    for (name, output) in outputs {
        let output = output?;
        let text = String::from_utf8_lossy(&output.stdout);
        text.lines().take(60).for_each(|l| println!("{l}"));
        if !output.status.success() {
            println!("{name}: failed ({})\n{}", output.status, String::from_utf8_lossy(&output.stderr));
            failed += 1;
        }
    }
    results.insert("cpu.failed".into(), f64::from(failed));
    Ok(())
}
