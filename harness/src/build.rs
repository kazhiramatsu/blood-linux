//! Builds the machine: the translated kernel, the translator of the guest's code, and the test of the latter.

use crate::{
    Result, fail, kernel, order, release,
    tools::{Tools, output, run},
};
use std::{fs, path::Path, process::Command};

/// The translator of the guest's code. Takes seconds.
pub fn translator(tools: &Tools) -> Result<()> {
    workspace(tools)?;
    library(tools, "guest", &tools.root.join("cpu/plug"), "plug")
}

/// Compiles a package to a library whose runtime has names of its own, so that several fit into one program.
fn library(tools: &Tools, name: &str, dir: &Path, package: &str) -> Result<()> {
    run(tools
        .blood()
        .args(["build", package, "--release", "--symbols", "--emit", "staticlib", "--rt-prefix", name, "-o"])
        .arg(tools.library(name))
        .current_dir(dir))
}

/// The program, from its two libraries and the host in C. On Linux it depends on nothing and its addresses are fixed, so that nothing has to be
/// done before it runs.
fn link(tools: &Tools) -> Result<()> {
    let mut c = Command::new("clang");
    c.args(["-O2", "-Wall", "-fno-stack-protector", "-I"]).arg(tools.build().join("kernel")).arg("-I").arg(tools.build());
    c.args(["main.c", "tasks.c", "host.c", "snapshot.c", "loader.c"].map(|file| tools.root.join("machine").join(file)));
    c.arg(tools.library("kernel")).arg(tools.library("guest"));
    if cfg!(target_os = "linux") {
        // Without the compiler's start files: they go through all tables for exceptions, which nothing here throws.
        c.args(["-static", "-no-pie", "-fuse-ld=lld", "-pthread", "-lm", "-nostartfiles"]);
        for file in ["crt1.o", "crti.o", "crtn.o"] {
            c.arg(output(Command::new("clang").arg(format!("-print-file-name={file}")))?.trim());
        }
        c.args(["-ffunction-sections", "-fdata-sections", "-Wl,--no-warn-symbol-ordering", "-Wl,--build-id=sha1"]);
        c.arg("-Wl,--wrap=calloc,--wrap=free,--wrap=_dl_early_allocate,--wrap=_dl_get_origin,--wrap=_dl_init_paths");
        c.arg(format!("-Wl,--symbol-ordering-file={}", order::for_linker(tools)?.display()));
    }
    run(c.arg("-o").arg(tools.machine()))
}

/// The test of the guest's processor. It needs no kernel.
pub fn cpu_test(tools: &Tools) -> Result<()> {
    workspace(tools)?;
    run(tools.blood().args(["build", "cputest.main", "--release", "-o"]).arg(tools.cpu_test()).current_dir(tools.root.join("cpu/test")))
}

fn workspace(tools: &Tools) -> Result<()> {
    Ok(fs::create_dir_all(tools.build())?)
}

/// The kernel. Takes several minutes and 11 GB of memory, so it is kept until something that it is made from or with changes.
pub fn kernel(tools: &Tools) -> Result<()> {
    let build = tools.build();
    kernel::translate(tools)?;
    let stamp = build.join("kernel.stamp");
    let now = format!("{} {}", release::version(), fingerprint(&build.join("kernel"))?);
    if tools.library("kernel").exists() && fs::read_to_string(&stamp).is_ok_and(|old| old == now) {
        return Ok(());
    }
    println!("building the kernel, which takes several minutes");
    fs::write(build.join("workspace.blood"), "Workspace {\n    members: [\"kernel\"]\n}\n")?;
    library(tools, "kernel", &build.join("kernel"), "kernel")?;
    Ok(fs::write(stamp, now)?)
}

pub fn all(tools: &Tools) -> Result<()> {
    if !cfg!(unix) {
        return fail("blood-linux runs on Linux and macOS");
    }
    translator(tools)?;
    kernel(tools)?;
    link(tools)
}

/// Changes when any file below `dir` does.
fn fingerprint(dir: &Path) -> Result<String> {
    use sha2::{Digest, Sha256};
    let mut paths: Vec<_> = fs::read_dir(dir)?.map(|e| Ok(e?.path())).collect::<Result<_>>()?;
    paths.sort();
    let mut hash = Sha256::new();
    for path in paths.iter().filter(|p| p.is_file()) {
        hash.update(path.file_name().ok_or("a file without a name")?.to_string_lossy().as_bytes());
        hash.update(Sha256::digest(fs::read(path)?));
    }
    Ok(hash.finalize().iter().map(|b| format!("{b:02x}")).collect())
}
