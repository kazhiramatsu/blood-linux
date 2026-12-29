//! Pinned outside tools, all kept in `.tools` inside the project, and the paths of what is built.
//! Only `cargo harness setup` uses the network, and every download is checked against its SHA-256 or its commit.

use crate::{Result, fail};
use sha2::{Digest, Sha256};
use std::{
    fs,
    path::{Path, PathBuf},
    process::Command,
};

const BLOOD: &str = "0.0.26";
/// The translator from WebAssembly to Blood.
const WASM2BLOOD: (&str, &str) = ("https://github.com/kazhiramatsu/wasm2blood.git", "d155745fdd00532c82998817dbb69edd4aeacd23");
/// The kernel, and the JavaScript host that it is compared with.
const UNKERNEL: &str = "https://registry.npmjs.org/unkernel/-/unkernel-0.3.0-261211-8c60aa6.tgz";
const UNKERNEL_SHA: &str = "8171889657a74a951d824f1bc9ab8b0347b3f124aa313a3cf4f6acd64ec75a74";

pub struct Tools {
    pub root: PathBuf,
    pub dir: PathBuf,
}

impl Tools {
    pub fn new() -> Self {
        let root = Path::new(env!("CARGO_MANIFEST_DIR")).parent().unwrap().to_path_buf();
        Tools { dir: root.join(".tools"), root }
    }

    /// Everything that is made from the kernel. It is under the kernel's licence, so it stays out of the repository.
    pub fn build(&self) -> PathBuf {
        self.root.join("target/machine")
    }

    pub fn machine(&self) -> PathBuf {
        self.build().join("blood-linux")
    }

    /// The two libraries that the machine is linked from: "kernel" and "guest".
    pub fn library(&self, name: &str) -> PathBuf {
        self.build().join(format!("lib{name}.a"))
    }

    pub fn cpu_test(&self) -> PathBuf {
        self.build().join("cputest")
    }

    pub fn initramfs(&self) -> PathBuf {
        self.build().join("initrd")
    }

    pub fn unkernel(&self) -> PathBuf {
        self.dir.join("unkernel/package")
    }

    pub fn wasm2blood(&self) -> PathBuf {
        self.dir.join("bin/wasm2blood")
    }

    /// The Blood compiler, with its cache kept out of the user's home directory.
    pub fn blood(&self) -> Command {
        let mut command = Command::new(self.dir.join("blood").join("blood"));
        command.env("HOME", self.dir.join("home"));
        command
    }

    /// Go, with everything it downloads or caches kept in `.tools`.
    pub fn go(&self) -> Command {
        let mut command = Command::new("go");
        command.env("GOPATH", self.dir.join("go")).env("GOCACHE", self.dir.join("go-cache")).env("GOFLAGS", "-modcacherw").env("GOTOOLCHAIN", "local");
        command
    }

    pub fn require(&self) -> Result<()> {
        for path in [self.dir.join("blood/blood"), self.wasm2blood(), self.unkernel().join("dist/unkernel.wasm")] {
            if !path.exists() {
                return fail(format!("{} is missing. Run `cargo harness setup` first.", path.display()));
            }
        }
        Ok(())
    }

    pub fn setup(&self) -> Result<()> {
        fs::create_dir_all(self.dir.join("bin"))?;
        fs::create_dir_all(self.dir.join("home"))?;
        if !self.dir.join("blood/blood").exists() {
            let (platform, sha) = match (std::env::consts::OS, std::env::consts::ARCH) {
                ("macos", "aarch64") => ("macos-arm64", "d057a989731a975d68da322a5cee546b72dff5a0553ae9a7df0bf3cdbe2bf028"),
                ("linux", "aarch64") => ("linux-arm64", "5dfb7513c951b806aa32caf6c2bfedefd07e509571634624f5f27062ad219870"),
                ("linux", "x86_64") => ("linux-x86_64", "48d8559540831112ae35d5699db990eec5176566eee8e3ac29505fd34e62c1e6"),
                (os, arch) => return fail(format!("Blood {BLOOD} has no build for {os} {arch}")),
            };
            let archive = self.download(&format!("https://github.com/anomalyco/blood/releases/download/v{BLOOD}/blood-{BLOOD}-{platform}.tar.gz"), sha)?;
            let unpacked = self.dir.join("unpack");
            fs::create_dir_all(&unpacked)?;
            run(Command::new("tar").arg("xzf").arg(&archive).arg("-C").arg(&unpacked))?;
            // The archive may or may not have a top-level directory.
            let inner = fs::read_dir(&unpacked)?.filter_map(|e| Some(e.ok()?.path())).find(|p| p.join("blood").is_file());
            fs::rename(inner.unwrap_or(unpacked), self.dir.join("blood"))?;
            fs::remove_file(archive)?;
        }
        println!("{}", output(self.blood().arg("--version"))?.trim());
        if !self.unkernel().exists() {
            let archive = self.download(UNKERNEL, UNKERNEL_SHA)?;
            fs::create_dir_all(self.dir.join("unkernel"))?;
            run(Command::new("tar").arg("xzf").arg(&archive).arg("-C").arg(self.dir.join("unkernel")))?;
            fs::remove_file(archive)?;
        }
        let (url, commit) = WASM2BLOOD;
        // One binary for each commit, so that a new pin takes effect.
        let built = self.dir.join(format!("bin/wasm2blood-{commit}"));
        if !built.exists() {
            println!("building wasm2blood {}", &commit[..7]);
            let source = self.dir.join(format!("wasm2blood-{commit}"));
            fs::create_dir_all(&source)?;
            let git = |args: &[&str]| run(Command::new("git").current_dir(&source).args(args));
            git(&["init", "-q"])?;
            // Git checks that the content belongs to this commit.
            git(&["fetch", "-q", "--depth", "1", url, commit])?;
            git(&["checkout", "-q", "FETCH_HEAD"])?;
            run(self.blood().args(["build", "--release", "-o"]).arg(&built).current_dir(source.join("converter")))?;
        }
        fs::copy(&built, self.wasm2blood())?;
        println!("ready: {}", self.dir.display());
        Ok(())
    }

    fn download(&self, url: &str, sha: &str) -> Result<PathBuf> {
        println!("downloading {url}");
        let path = self.dir.join("download");
        run(Command::new("curl").args(["-fsSL", "--retry", "2", "-o"]).arg(&path).arg(url))?;
        let actual: String = Sha256::digest(fs::read(&path)?).iter().map(|b| format!("{b:02x}")).collect();
        if actual != sha {
            fs::remove_file(&path)?;
            return fail(format!("{url}: expected SHA-256 {sha}, got {actual}"));
        }
        Ok(path)
    }
}

/// Runs a command and shows what it printed only if it fails.
pub fn output(command: &mut Command) -> Result<String> {
    let shown = format!("{:?}", command.get_program());
    let result = command.output().map_err(|e| format!("{shown}: {e}"))?;
    let text = String::from_utf8_lossy(&result.stdout).into_owned();
    if !result.status.success() {
        return fail(format!("{shown} failed ({})\n{text}{}", result.status, String::from_utf8_lossy(&result.stderr)));
    }
    Ok(text)
}

pub fn run(command: &mut Command) -> Result<()> {
    output(command).map(drop)
}
