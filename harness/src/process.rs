//! Runs a program with some input, times what it prints, and reads what the kernel counted for it.

use crate::{Result, fail};
use counter::Counter;
use std::{
    io::{self, Read, Write},
    os::fd::AsRawFd,
    process::{Command, Stdio},
    sync::mpsc,
    thread,
    time::{Duration, Instant},
};

/// Nothing that is measured here takes this long, so a program that does hangs.
const LIMIT: Duration = Duration::from_secs(120);

pub struct Usage {
    pub stdout: String,
    /// Each line of the output, with the time from the start of the program until it was there.
    pub lines: Vec<(f64, String)>,
    pub wall_ms: f64,
    pub peak_bytes: f64,
    /// Instructions the CPU completed, in user mode only on Linux. `None` if the machine does not tell.
    pub instructions: Option<f64>,
}

/// `input` has to fit into a pipe. It stays open until the program ends, as a console does.
pub fn measure(command: &mut Command, input: &[u8]) -> Result<Usage> {
    measure_with(command, input, false)
}

/// The same for a program that answers within a millisecond. This does not sleep until there is output but keeps asking for it.
/// Otherwise the system may wake it on the processor on which the program goes on running, and it sees some answers much too late.
pub fn measure_start(command: &mut Command, input: &[u8]) -> Result<Usage> {
    measure_with(command, input, true)
}

fn measure_with(command: &mut Command, input: &[u8], asks: bool) -> Result<Usage> {
    let shown = format!("{:?} {:?}", command.get_program(), command.get_args().collect::<Vec<_>>());
    let counter = Counter::start();
    let start = Instant::now();
    let since = || start.elapsed().as_secs_f64() * 1e3;
    let mut child = command.stdin(Stdio::piped()).stdout(Stdio::piped()).spawn().map_err(|e| format!("{shown}: {e}"))?;
    let mut stdin = child.stdin.take().unwrap();
    let pid = child.id() as libc::pid_t;
    let (done, ended) = mpsc::channel::<()>();
    // The process cannot be collected before the end of `measure`, so the number stays its own while this waits.
    let guard = thread::spawn(move || {
        let hangs = ended.recv_timeout(LIMIT) == Err(mpsc::RecvTimeoutError::Timeout);
        if hangs {
            unsafe { libc::kill(pid, libc::SIGKILL) };
        }
        hangs
    });
    // A program that needs no input may be gone by now.
    let _ = stdin.write_all(input).and_then(|()| stdin.flush());
    let (mut all, mut lines, mut seen) = (vec![], vec![], 0);
    let mut stdout = child.stdout.take().unwrap();
    let mut buffer = vec![0; 65536];
    if asks && unsafe { libc::fcntl(stdout.as_raw_fd(), libc::F_SETFL, libc::O_NONBLOCK) } != 0 {
        return fail(format!("{shown}: fcntl failed"));
    }
    loop {
        let n = match stdout.read(&mut buffer) {
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                std::hint::spin_loop();
                continue;
            }
            n => n?,
        };
        let now = since();
        if n == 0 {
            break;
        }
        all.extend_from_slice(&buffer[..n]);
        while let Some(end) = all[seen..].iter().position(|b| *b == b'\n') {
            lines.push((now, String::from_utf8_lossy(&all[seen..seen + end]).trim().to_string()));
            seen += end + 1;
        }
    }
    // Wait without collecting the process: its counters are gone once it is.
    let mut info: libc::siginfo_t = unsafe { std::mem::zeroed() };
    if unsafe { libc::waitid(libc::P_PID, pid as libc::id_t, &mut info, libc::WEXITED | libc::WNOWAIT) } != 0 {
        return fail(format!("{shown}: waitid failed"));
    }
    let wall_ms = since();
    let instructions = counter.read(pid);
    drop((stdin, done));
    let hung = guard.join().unwrap_or(false);
    let stdout = String::from_utf8_lossy(&all).into_owned();
    let (mut status, mut usage): (libc::c_int, libc::rusage) = (0, unsafe { std::mem::zeroed() });
    if unsafe { libc::wait4(pid, &mut status, 0, &mut usage) } != pid || status != 0 {
        let end = stdout.char_indices().rev().nth(3000).map_or(0, |c| c.0);
        let why = if hung { "took too long".into() } else { format!("failed (status {status:#x})") };
        return fail(format!("{shown} {why}\n{}", &stdout[end..]));
    }
    // Linux counts in KiB.
    let unit = if cfg!(target_os = "macos") { 1.0 } else { 1024.0 };
    Ok(Usage { stdout, lines, wall_ms, peak_bytes: usage.ru_maxrss as f64 * unit, instructions })
}
#[cfg(target_os = "macos")]
mod counter {
    pub struct Counter;

    impl Counter {
        pub fn start() -> Self {
            Counter
        }

        /// macOS counts for every process.
        pub fn read(self, pid: libc::pid_t) -> Option<f64> {
            let mut info: libc::rusage_info_v4 = unsafe { std::mem::zeroed() };
            let ok = unsafe { libc::proc_pid_rusage(pid, libc::RUSAGE_INFO_V4, (&raw mut info).cast()) } == 0;
            (ok && info.ri_instructions > 0).then_some(info.ri_instructions as f64)
        }
    }
}

#[cfg(not(target_os = "macos"))]
mod counter {
    use std::{
        fs::File,
        io::Read,
        os::fd::{FromRawFd, RawFd},
    };

    pub struct Counter(Option<File>);

    impl Counter {
        /// Counts user-mode instructions of this thread and of every process it starts from now on. This thread
        /// only waits, so its own share does not matter. Needs `sysctl kernel.perf_event_paranoid` of 2 or less
        /// and a machine that shows the CPU's counters.
        pub fn start() -> Self {
            const INHERIT: u64 = 1 << 1;
            const EXCLUDE_KERNEL: u64 = 1 << 5;
            const EXCLUDE_HYPERVISOR: u64 = 1 << 6;
            const INSTRUCTIONS: u64 = 1;
            // `struct perf_event_attr`: type and size, event, three unused fields, flags, two more unused fields.
            let attr: [u64; 8] = [64 << 32, INSTRUCTIONS, 0, 0, 0, INHERIT | EXCLUDE_KERNEL | EXCLUDE_HYPERVISOR, 0, 0];
            let fd = unsafe { libc::syscall(libc::SYS_perf_event_open, attr.as_ptr(), 0, -1, -1, 0) };
            Counter((fd >= 0).then(|| unsafe { File::from_raw_fd(fd as RawFd) }))
        }

        pub fn read(self, _: libc::pid_t) -> Option<f64> {
            let mut value = [0; 8];
            self.0?.read_exact(&mut value).ok()?;
            Some(u64::from_ne_bytes(value) as f64)
        }
    }
}
