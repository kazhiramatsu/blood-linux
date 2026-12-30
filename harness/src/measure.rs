//! Runs the same work in blood-linux, unkernel and go-linux, and starts machines again and again.

use crate::{
    Result, check, fail, process,
    tools::{Tools, run},
};
use std::{
    collections::BTreeMap,
    fs,
    io::{Read, Write},
    os::unix::fs::MetadataExt,
    path::Path,
    process::{Command, Stdio},
    sync::mpsc,
    thread,
    time::{Duration, Instant},
};

/// `group.engine.name.what` and its value.
pub type Results = BTreeMap<String, f64>;

/// What the guest does: a name, and a shell command whose output has to be the same everywhere.
pub const WORK: [(&str, &str); 6] = [
    ("loop", "i=0; while [ $i -lt 100000 ]; do i=$((i+1)); done; echo $i"),
    ("clock", "i=0; while [ $i -lt 20000 ]; do read -t 0 x < /proc/uptime; i=$((i+1)); done; echo $i"),
    ("spawn", "i=0; while [ $i -lt 300 ]; do /bin/true; i=$((i+1)); done; echo $i"),
    ("file", "dd if=/dev/zero of=/tmp/f bs=64k count=512 2>/dev/null; cat /tmp/f | cksum; rm /tmp/f"),
    ("sort", "seq 100000 | sort -r"),
    ("sha256", "dd if=/dev/zero bs=64k count=256 2>/dev/null | sha256sum"),
];
pub const WORKLOADS: [&str; 6] = ["loop", "clock", "spawn", "file", "sort", "sha256"];

/// All with the same kernel, the same BusyBox and one processor. The last two interpret the guest's code.
pub const ENGINES: [(&str, &str); 5] = [
    ("blood", "blood-linux"),
    ("unkernel", "unkernel in Node.js, with its JIT"),
    ("golinux", "go-linux, with its JIT for basic blocks"),
    ("blood0", "blood-linux without translation"),
    ("unkernel0", "unkernel in Node.js, without its JIT"),
];

/// Machines and processes that are started again and again: an engine or a program, and what it does until it is ready.
pub const STARTS: [(&str, &str); 7] = [
    ("true", "A native process: /bin/true, start to end"),
    ("sh", "A native process: BusyBox sh answers"),
    ("snapshot", "blood-linux from a snapshot: its shell answers"),
    ("blood", "blood-linux boots: its shell answers"),
    ("first", "blood-linux boots for the first time: its shell answers"),
    ("unkernel", "unkernel boots: its shell answers"),
    ("golinux", "go-linux boots: its shell answers"),
];

pub const BOOTS: u32 = 40;
/// Machines that go on from a snapshot with several processes.
const PROCESSES: u32 = 10;
pub const POWER_OFF: &str = "poweroff -f\n";
/// The same without starting a program for it: the shell itself asks the kernel.
pub const POWER_OFF_FAST: &str = "echo o > /proc/sysrq-trigger\n";
/// The console echoes what is typed; only the answer is the word "ready".
pub const ASK: &str = "echo re''ady\n";

fn command(tools: &Tools, engine: &str, script: &Path) -> Command {
    match engine {
        "golinux" => {
            let mut c = Command::new(tools.build().join("golinux"));
            c.arg(script);
            c
        }
        "unkernel" | "unkernel0" => {
            let mut c = Command::new("node");
            c.arg(tools.unkernel().join("dist/cli.mjs")).args(["--distro", "none", "--mem", "256"]);
            if engine == "unkernel0" {
                c.arg("--no-jit");
            }
            c
        }
        _ => {
            let mut c = machine(tools);
            match engine {
                "blood0" => c.env("LINUX_JIT", "0"),
                "first" => c.env_remove("LINUX_CODE"),
                "random" => c.env("LINUX_CMDLINE", RANDOM),
                "random.first" => c.env("LINUX_CMDLINE", RANDOM).env_remove("LINUX_CODE"),
                _ => &mut c,
            };
            c
        }
    }
}

/// blood-linux, about to boot.
pub fn machine(tools: &Tools) -> Command {
    let mut c = Command::new(tools.machine());
    c.env("LINUX_INITRD", tools.initramfs()).env("LINUX_CODE", tools.build().join("code"));
    c
}

/// Runs shell commands in a new machine and lets it end.
fn session(tools: &Tools, engine: &str, commands: &str) -> Result<process::Usage> {
    let script = tools.build().join("script.sh");
    fs::write(&script, commands)?;
    let input = if engine == "golinux" { String::new() } else { format!("\n{commands}{POWER_OFF}") };
    process::measure(&mut command(tools, engine, &script), input.as_bytes())
}

/// The part number of the processor, as in 3401 for 0xd49.
fn processor() -> Option<f64> {
    let info = fs::read_to_string("/proc/cpuinfo").ok()?;
    let part = info.lines().find_map(|l| l.strip_prefix("CPU part")?.trim_start().strip_prefix(": 0x"))?;
    u32::from_str_radix(part.trim(), 16).ok().map(f64::from)
}

pub fn all(tools: &Tools) -> Result<Results> {
    let mut results = Results::new();
    results.extend(processor().map(|part| ("host.cpu".into(), part)));
    // In a process of its own: the peak memory of a child is at least that of the process that starts it.
    run(Command::new(std::env::current_exe()?).arg("build"))?;
    check::processor(tools, &mut results)?;
    boots(tools, &mut results)?;
    let others = others(tools);
    starts(tools, &others, &mut results)?;
    work(tools, &others, &mut results)?;
    Ok(results)
}

/// The engines to compare with, as far as they can be had here.
fn others(tools: &Tools) -> Vec<&'static str> {
    let mut found = vec!["blood", "blood0"];
    if Command::new("node").arg("--version").output().is_ok_and(|o| o.status.success()) {
        found.extend(["unkernel", "unkernel0"]);
    }
    let source = tools.root.join("harness/programs/golinux");
    match run(tools.go().args(["build", "-o"]).arg(tools.build().join("golinux")).arg(".").current_dir(source)) {
        Ok(()) => found.push("golinux"),
        Err(e) => eprintln!("go-linux is missing from the comparison: {e}"),
    }
    found
}

/// The command line of a kernel that gives every program random addresses.
const RANDOM: &str = "console=hvc0 rdinit=/init kw.aslr=1";

/// Boots again and again, with and without kept code. Half of these machines have random addresses, and so what goes wrong with
/// them is random too.
pub fn boots(tools: &Tools, results: &mut Results) -> Result<()> {
    let mut failed = 0;
    let _ = fs::remove_file(tools.build().join("code")); // The first of these leaves its own for the others.
    for i in 0..BOOTS {
        let engine = ["blood", "first", "random", "random.first"][i as usize % 4];
        match session(tools, engine, "uname -a\nls /\nls -l /bin | head -3\n") {
            Ok(u) if u.lines.iter().any(|l| l.1.starts_with("Linux ")) => {}
            Ok(u) => {
                eprintln!("a boot without an answer:\n{}", u.stdout);
                failed += 1;
            }
            Err(e) => {
                eprintln!("{e}");
                failed += 1;
            }
        }
    }
    if let Err(e) = unfinished_lines(tools) {
        eprintln!("{e}");
        failed += 1;
    }
    println!("boots: {failed} of {BOOTS} failed");
    results.insert("boots.failed".into(), f64::from(failed));
    Ok(())
}

/// The machine keeps output back until a line is complete, but not while someone waits for it: what is typed shows before the line
/// ends, and so does what a program writes before it sleeps.
fn unfinished_lines(tools: &Tools) -> Result<()> {
    let mut child = machine(tools).stdin(Stdio::piped()).stdout(Stdio::piped()).spawn()?;
    let (mut input, mut output) = (child.stdin.take().unwrap(), child.stdout.take().unwrap());
    let (send, parts) = mpsc::channel();
    thread::spawn(move || {
        let mut buffer = [0; 4096];
        while let Ok(n @ 1..) = output.read(&mut buffer) {
            if send.send(buffer[..n].to_vec()).is_err() {
                break;
            }
        }
    });
    let (mut seen, mut from, mut late) = (String::new(), 0, None);
    'steps: for (typed, answer) in
        [("\nprintf 'half''way'; read -r line; echo \"$line\"\n", "halfway"), ("typed", "typed"), ("\necho 'the ''end'\n", "the end")]
    {
        input.write_all(typed.as_bytes())?;
        let limit = Instant::now() + Duration::from_secs(10);
        while !seen[from..].contains(answer) {
            match parts.recv_timeout(limit.saturating_duration_since(Instant::now())) {
                Ok(part) => seen += &String::from_utf8_lossy(&part),
                Err(_) => {
                    late = Some(answer);
                    break 'steps;
                }
            }
        }
        from = seen.len();
    }
    child.kill()?;
    child.wait()?;
    late.map_or(Ok(()), |answer| fail(format!("a machine kept \"{answer}\" back:\n{seen}")))
}

/// Writes a snapshot of a machine whose shell waits for its first command.
pub fn snapshot(tools: &Tools) -> Result<std::path::PathBuf> {
    snapshot_tried(tools, "snapshot", "")
}

/// The same in the file `name`. It learns which pages a start writes from a machine that gets the input `trial`.
pub fn snapshot_tried(tools: &Tools, name: &str, trial: &str) -> Result<std::path::PathBuf> {
    snapshot_of(machine(tools).env("LINUX_TRY", trial), tools, name, "")
}

/// The same of a `machine` with other settings, whose shell has run the commands in `before`.
fn snapshot_of(machine: &mut Command, tools: &Tools, name: &str, before: &str) -> Result<std::path::PathBuf> {
    let path = tools.build().join(name);
    // The machine is written when its console input has ended, so that is a file here. At a prompt, BusyBox sleeps for 20 ms
    // after each line, whatever machine it is on. `read` does not, so the shell of the snapshot waits in one.
    let input = tools.build().join("first");
    fs::write(&input, format!("{before}while read -r line; do eval \"$line\"; done\n"))?;
    run(machine.env("LINUX_SAVE", &path).stdin(fs::File::open(input)?))?;
    Ok(path)
}

/// How many of some machines do not go on from a snapshot with all their processes, each in its own memory. With random addresses,
/// no two of the processes have their code at the same place, and the first to run is not the one that ran last. Should it have the
/// page tables of that one, the kernel puts it right as if a page were missing, so the machine checks this itself and stops.
fn processes(tools: &Tools) -> Result<u32> {
    // A snapshot is written when nothing happens for 20 ms, so they have to sleep for longer.
    let count = "n=$0; while :; do usleep 200000; n=$((n + 1)); echo $n > /tmp/n$0; done";
    let before = format!("for i in 1 2 3 4; do sh -c '{count}' ${{i}}0000 & done; usleep 500000\n");
    let path = snapshot_of(machine(tools).env("LINUX_CMDLINE", RANDOM), tools, "processes", &before)?;
    let read = "for i in 1 2 3 4; do until read -r n < /tmp/n${i}0000; do :; done; echo $((n / 10000)) $((n % 10000)); done";
    let input = format!("{read}; usleep 500000; {read}; echo ready\n{POWER_OFF}");
    let mut failed = 0;
    for _ in 0..PROCESSES {
        let usage = match process::measure(machine(tools).env("LINUX_SNAPSHOT", &path), input.as_bytes()) {
            Ok(usage) => usage,
            Err(e) => {
                eprintln!("a machine with several processes: {e}");
                failed += 1;
                continue;
            }
        };
        let pairs = usage.lines.iter().filter_map(|l| l.1.split_once(' ')).filter_map(|(a, b)| a.parse().ok().zip(b.parse().ok()));
        let seen: Vec<(usize, u32)> = pairs.collect();
        let good = seen.len() == 8 && (0..4).all(|i| seen[i].0 == i + 1 && seen[i + 4].0 == i + 1 && seen[i].1 < seen[i + 4].1);
        if !good {
            eprintln!("a machine with several processes did not go on:\n{}", usage.stdout);
            failed += 1;
        }
    }
    println!("processes: {failed} of {PROCESSES} machines did not go on with all of them");
    Ok(failed)
}

/// Starts a machine from the snapshot and lets it end. Returns when its shell answered and when it ended, in ms.
pub fn start(tools: &Tools, snapshot: &Path) -> Result<(f64, f64)> {
    start_with(&mut machine(tools), snapshot, &format!("{ASK}{POWER_OFF}"))
}

/// The same with a machine that has other settings, or gets other input.
pub fn start_with(machine: &mut Command, snapshot: &Path, input: &str) -> Result<(f64, f64)> {
    let usage = process::measure(machine.env("LINUX_SNAPSHOT", snapshot), input.as_bytes())?;
    let answer = usage.lines.iter().find(|l| l.1.ends_with("ready") || l.1.starts_with("Linux ")).ok_or("no answer")?.0;
    Ok((answer, usage.wall_ms))
}

/// The console input for a longer run of one workload.
pub fn script(name: &str) -> Result<String> {
    let body = WORK.iter().find(|w| w.0 == name).ok_or("there is no such workload")?.1;
    Ok(format!("\nfor r in $(seq 5); do ({body}) > /dev/null; done\n{POWER_OFF}"))
}

fn median(mut values: Vec<f64>) -> f64 {
    values.sort_by(f64::total_cmp);
    values[values.len() / 2]
}

/// How long it takes from starting a program to its answer, and to its end.
fn starts(tools: &Tools, engines: &[&str], results: &mut Results) -> Result<()> {
    let snapshot = snapshot(tools)?;
    let file = fs::metadata(&snapshot)?;
    results.insert("snapshot.mb".into(), file.len() as f64 / 1e6);
    // Always in units of 512 bytes. Parts that are 0 take no room.
    results.insert("snapshot.disk.mb".into(), file.blocks() as f64 * 512.0 / 1e6);
    let sh = check::busybox(tools)?;
    let script = tools.build().join("start.sh");
    fs::write(&script, ASK)?;
    // To put another environment together for a process takes the harness 0.05 ms, a tenth of a whole start. That is not the
    // machine's time. So a machine from a snapshot inherits the harness's own variables, as the native processes do that it is
    // compared with.
    let mut variables = machine(tools);
    variables.env("LINUX_SNAPSHOT", &snapshot);
    let inherit = |all: bool| {
        for (name, value) in variables.get_envs().filter_map(|(name, value)| Some((name, value?))) {
            // SAFETY: there is no other thread, as `process::measure` waits for its own.
            unsafe { if all { std::env::set_var(name, value) } else { std::env::remove_var(name) } };
        }
    };
    // The quick ones take turns, so that the state of the host is the same for all of them.
    let (quick, slow): (Vec<&str>, Vec<&str>) = STARTS
        .iter()
        .map(|s| s.0)
        .filter(|n| !["unkernel", "golinux"].contains(n) || engines.contains(n))
        .partition(|n| ["true", "sh", "snapshot"].contains(n));
    let mut times: BTreeMap<&str, [Vec<f64>; 3]> = BTreeMap::new();
    let mut start = |name: &'static str| -> Result<()> {
        let (mut c, input) = match name {
            "true" => (Command::new("/bin/true"), String::new()),
            "sh" => {
                let mut c = Command::new(&sh);
                c.arg("sh");
                (c, format!("{ASK}exit\n"))
            }
            "snapshot" => (Command::new(tools.machine()), format!("{ASK}{POWER_OFF}")),
            "golinux" => (command(tools, name, &script), String::new()),
            _ => (command(tools, name, &script), format!("\n{ASK}{POWER_OFF}")),
        };
        let usage = if quick.contains(&name) { process::measure_start(&mut c, input.as_bytes())? } else { process::measure(&mut c, input.as_bytes())? };
        let answer = usage.lines.iter().find(|l| l.1.ends_with("ready")).map(|l| l.0);
        if name != "true" && answer.is_none() {
            return fail(format!("{name} started but did not answer:\n{}", usage.stdout));
        }
        let new = [answer.unwrap_or(usage.wall_ms), usage.wall_ms, usage.peak_bytes / 1e6];
        times.entry(name).or_default().iter_mut().zip(new).for_each(|(all, v)| all.push(v));
        Ok(())
    };
    inherit(true);
    for _ in 0..200 {
        quick.iter().try_for_each(|name| start(name))?;
    }
    inherit(false);
    for name in slow {
        let count = if ["blood", "first"].contains(&name) { 30 } else { 5 };
        (0..count).try_for_each(|_| start(name))?;
    }
    for (name, times) in times {
        let [answer, end, peak] = times.map(median);
        println!("start {name}: answers after {answer:.2} ms, ends after {end:.2} ms, {peak:.1} MB");
        results.extend([("answer", answer), ("end", end), ("peak_mb", peak)].map(|(what, v)| (format!("start.{name}.{what}"), v)));
    }
    Ok(())
}

/// Every workload in a machine of its own, for its memory and instructions; the time is taken between two marks in the output.
fn work(tools: &Tools, engines: &[&str], results: &mut Results) -> Result<()> {
    let mut mismatches = 0;
    let mut sums: BTreeMap<&str, String> = BTreeMap::new();
    for (engine, _) in ENGINES.iter().filter(|e| engines.contains(&e.0)) {
        let rounds = if engine.ends_with('0') { 1 } else { 3 };
        let empty = session(tools, engine, "true\n")?.instructions;
        for (name, body) in WORK {
            let work = format!("for r in $(seq {rounds}); do echo \"@BEGIN\"; ({body}) > /tmp/out; echo \"@END $(cksum < /tmp/out)\"; done\n");
            let usage = session(tools, engine, &work)?;
            let (mut begin, mut times) = (None, vec![]);
            for (at, line) in &usage.lines {
                if line == "@BEGIN" {
                    begin = Some(*at);
                } else if let Some(sum) = line.strip_prefix("@END ").filter(|s| s.starts_with(|c: char| c.is_ascii_digit())) {
                    times.extend(begin.take().map(|b| at - b));
                    if sums.entry(name).or_insert_with(|| sum.to_string()) != sum {
                        eprintln!("{engine} {name}: another result, {sum}");
                        mismatches += 1;
                    }
                }
            }
            if times.len() != rounds {
                return fail(format!("{engine} {name}: {} of {rounds} rounds\n{}", times.len(), usage.stdout));
            }
            let best = times.iter().copied().fold(f64::INFINITY, f64::min);
            println!("{engine} {name}: {best:.1} ms, {:.1} MB", usage.peak_bytes / 1e6);
            let mut put = |what: &str, v: f64| results.insert(format!("run.{engine}.{name}.{what}"), v);
            put("ms", best);
            put("peak_mb", usage.peak_bytes / 1e6);
            if let Some((all, empty)) = usage.instructions.zip(empty) {
                put("minstr", (all - empty) / rounds as f64 / 1e6);
            }
        }
    }
    // Machines from a snapshot, with the translated code that is kept in it, have to come to the same results.
    let snapshot = tools.build().join("snapshot");
    for (name, body) in WORK {
        // Without the space, the shell would take it for arithmetic.
        let input = format!("echo \"@END $( ({body}) | cksum)\"\n{POWER_OFF}");
        let usage = process::measure(machine(tools).env("LINUX_SNAPSHOT", &snapshot), input.as_bytes())?;
        let sum = usage.lines.iter().find_map(|l| l.1.strip_prefix("@END ").filter(|s| s.starts_with(|c: char| c.is_ascii_digit())));
        if sum != sums.get(name).map(String::as_str) {
            eprintln!("from a snapshot, {name}: another result, {sum:?}\n{}", usage.stdout);
            mismatches += 1;
        }
    }
    mismatches += processes(tools)?;
    results.insert("mismatches".into(), f64::from(mismatches));
    Ok(())
}
