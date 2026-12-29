//! What the tests take from the guest.

use crate::{Result, fail, tools::Tools};
use std::{
    fs,
    path::PathBuf,
    process::{Command, Stdio},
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
