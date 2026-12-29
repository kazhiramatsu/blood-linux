//! Where the time goes, for people who tune. Needs Linux with `perf`, and `sysctl kernel.perf_event_paranoid=-1 kernel.kptr_restrict=0`.

use crate::{
    Result, build, measure,
    tools::{Tools, output, run},
};
use std::{fs, path::Path, process::Command};

/// The parts of a start, as the machine itself sees them, and what the processor did in many of them.
pub fn starts(tools: &Tools) -> Result<()> {
    build::all(tools)?;
    let snapshot = measure::snapshot(tools)?;
    // What the kernel wrote, read and waited for, once.
    let input = tools.build().join("once.sh");
    fs::write(&input, "echo re''ady\npoweroff -f\n")?;
    let once = measure::machine(tools).env("LINUX_SNAPSHOT", &snapshot).env("LINUX_TIME", "1").stdin(fs::File::open(&input)?).output()?;
    println!("{}", String::from_utf8_lossy(&once.stderr));
    // With and without the pages that the snapshot knows a start will write, by turns.
    let mut times = [Vec::new(), Vec::new()];
    for i in 0..400 {
        let mut machine = measure::machine(tools);
        times[i % 2].push(measure::start_with(machine.env("LINUX_HOT", if i % 2 == 0 { "1" } else { "0" }), &snapshot)?);
    }
    for (name, times) in ["at once", "one by one"].iter().zip(&mut times) {
        times.sort_by(|a, b| a.0.total_cmp(&b.0));
        let middle = times[times.len() / 2];
        println!("pages {name}: answer after {:.2} ms, end after {:.2} ms; best answer {:.2} ms", middle.0, middle.1, times[0].0);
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
    Ok(())
}

/// Which parts of the address space one start touches, by its page faults.
fn faults(tools: &Tools, snapshot: &Path, input: &Path) -> Result<()> {
    let data = tools.build().join("faults.data");
    let mut c = Command::new("perf");
    c.args(["record", "-q", "-e", "page-faults", "-c", "1", "-d", "-o"]).arg(&data).arg(tools.machine());
    c.env("LINUX_SNAPSHOT", snapshot).env("LINUX_TIME", "maps").stdin(fs::File::open(input)?);
    let said = c.output()?;
    println!("{}", String::from_utf8_lossy(&said.stderr).lines().filter(|l| l.starts_with("map ")).collect::<Vec<_>>().join("\n"));
    let mut parts: std::collections::BTreeMap<u64, usize> = Default::default();
    for line in output(Command::new("perf").args(["script", "-F", "addr", "-i"]).arg(&data))?.lines() {
        *parts.entry(u64::from_str_radix(line.trim(), 16).unwrap_or(0) >> 20).or_default() += 1;
    }
    println!("{} page faults", parts.values().sum::<usize>());
    parts.iter().filter(|p| *p.1 > 4).for_each(|(at, n)| println!("{:#x}00000: {n}", at));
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
        .filter(|l| l.contains(":u") || l.starts_with("cpu:") || l.starts_with("guards:"))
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
