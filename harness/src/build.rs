//! Builds the machine: the translated kernel, the translator of the guest's code, and the test of the latter.

use crate::{
    Result, fail, kernel,
    tools::{Tools, run},
};
use std::{fs, path::Path};

/// The translator of the guest's code, a library that the machine loads. Takes seconds.
pub fn translator(tools: &Tools) -> Result<()> {
    workspace(tools)?;
    run(tools
        .blood()
        .args(["build", "plug", "--release", "--symbols", "--emit", "cdylib", "-o"])
        .arg(tools.translator())
        .current_dir(tools.root.join("cpu/plug")))
}

/// The test of the guest's processor. It needs no kernel.
pub fn cpu_test(tools: &Tools) -> Result<()> {
    workspace(tools)?;
    run(tools.blood().args(["build", "cputest.main", "--release", "-o"]).arg(tools.cpu_test()).current_dir(tools.root.join("cpu/test")))
}

fn workspace(tools: &Tools) -> Result<()> {
    Ok(fs::create_dir_all(tools.build())?)
}

/// The kernel. Takes several minutes and 11 GB of memory, so it is kept until something that it is made from changes.
pub fn kernel(tools: &Tools) -> Result<()> {
    let build = tools.build();
    kernel::translate(tools)?;
    let stamp = build.join("kernel.stamp");
    let now = fingerprint(&build.join("kernel"))? + &fingerprint(&tools.root.join("machine/app"))?;
    if tools.machine().exists() && fs::read_to_string(&stamp).is_ok_and(|old| old == now) {
        return Ok(());
    }
    println!("building the kernel, which takes several minutes");
    let app = build.join("app");
    fs::create_dir_all(&app)?;
    fs::write(build.join("workspace.blood"), "Workspace {\n    members: [\"app\", \"kernel\"]\n}\n")?;
    for entry in fs::read_dir(tools.root.join("machine/app"))? {
        let path = entry?.path();
        fs::copy(&path, app.join(path.file_name().ok_or("a file without a name")?))?;
    }
    run(tools.blood().args(["build", "app.main", "--release", "--symbols", "-o"]).arg(tools.machine()).current_dir(&app))?;
    Ok(fs::write(stamp, now)?)
}

pub fn all(tools: &Tools) -> Result<()> {
    if !cfg!(unix) {
        return fail("blood-linux runs on Linux and macOS");
    }
    translator(tools)?;
    kernel(tools)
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
