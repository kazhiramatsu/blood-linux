//! Where the time goes, for people who tune. Needs Linux with `perf`, and `sysctl kernel.perf_event_paranoid=-1 kernel.kptr_restrict=0`.

use crate::{
    Result, build, check, measure, order,
    tools::{Tools, output, run},
};
use std::{
    collections::{BTreeMap, HashSet},
    fs,
    path::Path,
    process::Command,
};

/// The parts of a start, as the machine itself sees them, and what the processor did in many of them.
pub fn starts(tools: &Tools) -> Result<()> {
    build::all(tools)?;
    let snapshot = measure::snapshot(tools)?;
    // What the kernel wrote, read and waited for, once.
    let input = tools.build().join("once.sh");
    fs::write(&input, "echo re''ady\npoweroff -f\n")?;
    let once =
        measure::machine(tools).env("LINUX_SNAPSHOT", &snapshot).env("LINUX_TIME", "1").env("LINUX_COUNTS", "1").stdin(fs::File::open(&input)?).output()?;
    println!("{}", String::from_utf8_lossy(&once.stderr));
    // Snapshots that learned the pages of a start from other input, by turns, and one without these pages. Each machine answers and
    // ends in one of two ways: `echo` and a program that switches off, or a program and the shell itself switches off.
    let trials = [("a line", "\n"), ("uname", "uname -a\n"), ("uname and the end", "uname -a\npoweroff -f\n")];
    let mut kinds = vec![("nothing", snapshot.clone(), "0")];
    for (i, (name, trial)) in trials.iter().enumerate() {
        kinds.push((name, measure::snapshot_tried(tools, &format!("snapshot{i}"), trial)?, "1"));
    }
    let inputs = [("echo", format!("{}{}", measure::ASK, measure::POWER_OFF)), ("uname", format!("uname -a\n{}", measure::POWER_OFF_FAST))];
    let mut times = vec![vec![Vec::new(); inputs.len()]; kinds.len()];
    let (sh, mut native) = (check::busybox(tools)?, Vec::new());
    for _ in 0..150 {
        native.push(measure::start_with(Command::new(&sh).arg("sh"), Path::new(""), &format!("{}exit\n", measure::ASK))?.0);
        for (k, (_, snapshot, hot)) in kinds.iter().enumerate() {
            for (i, (_, input)) in inputs.iter().enumerate() {
                times[k][i].push(measure::start_with(measure::machine(tools).env("LINUX_HOT", hot), snapshot, input)?);
            }
        }
    }
    native.sort_by(f64::total_cmp);
    println!("start, a native process: answer after {:.2} ms; best {:.2} ms", native[native.len() / 2], native[0]);
    for ((name, ..), times) in kinds.iter().zip(&mut times) {
        for ((input, _), times) in inputs.iter().zip(times) {
            times.sort_by(|a, b| a.0.total_cmp(&b.0));
            let (answer, best) = (times[times.len() / 2].0, times[0].0);
            times.sort_by(|a, b| a.1.total_cmp(&b.1));
            let end = times[times.len() / 2].1;
            println!("start, learned from {name}, {input}: answer after {answer:.2} ms, end after {end:.2} ms; best answer {best:.2} ms");
        }
    }
    faults(tools, &snapshot, &input)?;
    let data = tools.build().join("starts.data");
    let itself = std::env::current_exe()?;
    println!(
        "{}",
        output(
            Command::new("perf")
                .args(["stat", "-e", "page-faults,minor-faults,context-switches,cycles:u,cycles:k,instructions:u,instructions:k"])
                .arg(&itself)
                .args(["repeat-starts", "200"])
                .stderr(std::process::Stdio::inherit())
        )?
    );
    run(Command::new("perf").args(["record", "-q", "-F", "15000", "-o"]).arg(&data).arg(&itself).args(["repeat-starts", "300"]))?;
    for keys in ["comm,dso", "comm,dso,symbol"] {
        report(&data, keys, 70)?;
    }
    // What the host's kernel does for a machine, with all that it calls.
    run(Command::new("perf").args(["record", "-q", "-g", "-F", "15000", "-o"]).arg(&data).arg(&itself).args(["repeat-starts", "300"]))?;
    let calls = ["perf", "report", "--stdio", "--children", "-g", "none", "--percent-limit", "0.2", "--comm", "blood-linux", "--sort", "symbol", "-i"];
    let text = output(Command::new(calls[0]).args(&calls[1..]).arg(&data))?;
    println!("Of all samples, with what is called:");
    text.lines().filter(|l| !l.starts_with('#') && !l.trim().is_empty()).take(140).for_each(|l| println!("{}", l.trim_end()));
    Ok(())
}

/// Writes `machine/order.txt`: the functions that a start uses with a program that is started by the shell, then what a boot uses
/// besides, and then what the workloads do.
pub fn order(tools: &Tools) -> Result<()> {
    build::all(tools)?;
    let snapshot = measure::snapshot(tools)?;
    let first_line = "echo re''ady\n/bin/true\n";
    let work: Vec<String> = measure::WORK.iter().map(|w| format!("{}\n", w.1)).collect();
    let mut order: Vec<String> = vec![];
    let mut known = HashSet::new();
    for (i, input) in [first_line, first_line, first_line, &work.concat()].into_iter().enumerate() {
        let path = tools.build().join("order.sh");
        // A shell that boots asks for the console with an empty line.
        fs::write(&path, format!("{}{input}{}", if i == 0 { "" } else { "\n" }, measure::POWER_OFF))?;
        let mut machine = measure::machine(tools);
        machine.stdin(fs::File::open(&path)?).stdout(std::process::Stdio::null());
        match i {
            0 => drop(machine.env("LINUX_SNAPSHOT", &snapshot)),
            1 => {
                // It leaves its code for the next one, which is what most boots have.
                machine.status()?;
                machine.stdin(fs::File::open(&path)?);
            }
            2 => drop(machine.env_remove("LINUX_CODE")),
            _ => {}
        }
        for name in order::trace(&tools.machine(), &mut machine)? {
            if known.insert(name.clone()) {
                order.push(name);
            }
        }
    }
    println!("{} functions in all", order.len());
    let mut text = String::new();
    let mut width = 0;
    for name in order {
        width += name.len() + 1;
        text += if width > 120 {
            "\n"
        } else if text.is_empty() {
            ""
        } else {
            " "
        };
        width = if width > 120 { name.len() } else { width };
        text += &name;
    }
    fs::write(tools.root.join("machine/order.txt"), text + "\n")?;
    Ok(())
}

/// Which mappings one start touches by its page faults, and what touches them.
fn faults(tools: &Tools, snapshot: &Path, input: &Path) -> Result<()> {
    let data = tools.build().join("faults.data");
    let mut c = Command::new("perf");
    c.args(["record", "-q", "-e", "page-faults", "-c", "1", "-d", "-o"]).arg(&data).arg(tools.machine());
    c.env("LINUX_SNAPSHOT", snapshot).env("LINUX_TIME", "maps").stdin(fs::File::open(input)?);
    let said = c.output()?;
    // Lines of /proc/self/maps: the addresses, what is allowed, and at the end the name.
    let maps: Vec<(u64, u64, String)> = String::from_utf8_lossy(&said.stderr)
        .lines()
        .filter_map(|l| {
            let words: Vec<_> = l.split_whitespace().collect();
            let (from, to) = words.first()?.split_once('-')?;
            let name = words.get(5).map_or("", |n| n.rsplit('/').next().unwrap_or(n));
            Some((u64::from_str_radix(from, 16).ok()?, u64::from_str_radix(to, 16).ok()?, format!("{} {name}", words.get(1)?)))
        })
        .collect();
    let mut parts: BTreeMap<(u64, u64, String), BTreeMap<String, usize>> = Default::default();
    for line in output(Command::new("perf").args(["script", "-F", "addr,ip,sym", "-i"]).arg(&data))?.lines() {
        let mut words = line.split_whitespace();
        let at = words.next().and_then(|a| u64::from_str_radix(a, 16).ok()).unwrap_or(0);
        let symbol = words.next_back().unwrap_or("?").split('$').take(2).collect::<Vec<_>>().join("$");
        let part = maps.iter().find(|m| m.0 <= at && at < m.1).cloned().unwrap_or((at >> 20 << 20, (at >> 20 << 20) + 1, "not mapped at the end".into()));
        *parts.entry(part).or_default().entry(symbol).or_default() += 1;
    }
    println!("{} page faults", parts.values().flat_map(|p| p.values()).sum::<usize>());
    for ((from, to, name), symbols) in &parts {
        let mut symbols: Vec<_> = symbols.iter().collect();
        symbols.sort_by_key(|s| std::cmp::Reverse(s.1));
        let who: Vec<_> = symbols.iter().take(8).map(|(name, n)| format!("{name} {n}")).collect();
        println!("{:5} {from:#x} {:7} KB {name}: {}", symbols.iter().map(|s| s.1).sum::<usize>(), (to - from) >> 10, who.join(", "));
    }
    Ok(())
}

fn report(data: &Path, keys: &str, lines: usize) -> Result<()> {
    let text = output(Command::new("perf").args(["report", "--stdio", "--no-children", "--percent-limit", "0.3", "--sort", keys, "-i"]).arg(data))?;
    text.lines().filter(|l| !l.starts_with('#') && !l.trim().is_empty()).take(lines).for_each(|l| println!("{}", &l[..l.floor_char_boundary(150)]));
    println!();
    Ok(())
}

/// One workload: counters, the busiest functions, and the busiest translated code.
pub fn work(tools: &Tools, name: &str) -> Result<()> {
    build::all(tools)?;
    let script = tools.build().join("profile.sh");
    fs::write(&script, measure::script(name)?)?;
    let code = tools.build().join("code.bin");
    let data = tools.build().join("work.data");
    let addresses = tools.build().join("addresses.txt");
    let events = "cycles:u,instructions:u,branch-misses:u,L1-icache-load-misses:u,iTLB-load-misses:u,dTLB-load-misses:u,L1-dcache-load-misses:u";
    let machine = |wrapper: &[&str]| {
        let mut c = Command::new(wrapper[0]);
        c.args(&wrapper[1..]).arg(tools.machine()).env("LINUX_INITRD", tools.initramfs()).env("LINUX_COUNTS", "1");
        c.stdin(fs::File::open(&script)?);
        Ok::<_, Box<dyn std::error::Error>>(c)
    };
    let counted = machine(&["perf", "stat", "-e", events])?.output()?;
    String::from_utf8_lossy(&counted.stderr)
        .lines()
        .filter(|l| l.contains(":u") || l.starts_with("cpu:") || l.starts_with("handed over:") || l.starts_with("guards:"))
        .for_each(|l| println!("{l}"));
    let path = data.to_string_lossy().into_owned();
    let recorded = machine(&["perf", "record", "-q", "-e", "cycles:u", "-o", &path])?.env("LINUX_DUMP", &code).output()?;
    report(&data, "symbol", 40)?;
    let ips = output(Command::new("perf").args(["script", "-F", "ip", "-i"]).arg(&data))?;
    fs::write(&addresses, ips)?;
    let said = String::from_utf8_lossy(&recorded.stderr).into_owned();
    let base = said.lines().find_map(|l| l.strip_prefix("code at ")).ok_or("the machine did not say where its code is")?;
    println!("{}", output(Command::new("python3").arg("-I").arg(tools.root.join("harness/hot.py")).arg(addresses).arg(code).arg(base))?);
    Ok(())
}
