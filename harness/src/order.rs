//! The order of the functions in the program. A start uses a few thousand of the 60,000, and if these lie next to each other,
//! the system has far fewer pages to map. `machine/order.txt` lists them, made by `cargo harness profile order`.

use crate::{
    Result,
    tools::{Tools, output},
};
use std::{collections::HashMap, fs, path::PathBuf, process::Command};

/// The name without the hash that the compiler puts behind it and the package in front.
fn short(symbol: &str) -> &str {
    let Some(rest) = symbol.strip_prefix("blood$") else { return symbol };
    rest.split('$').next().unwrap_or(rest)
}

/// Writes the list for the linker, with the names as they are in the two libraries.
pub fn for_linker(tools: &Tools) -> Result<PathBuf> {
    let mut symbols: HashMap<String, String> = HashMap::new();
    for library in ["kernel", "guest"] {
        for line in output(Command::new("nm").arg("--defined-only").arg(tools.library(library)))?.lines() {
            let mut words = line.split_ascii_whitespace().skip(1);
            if let (Some("t" | "T"), Some(symbol)) = (words.next(), words.next()) {
                symbols.insert(short(symbol).to_string(), symbol.to_string());
            }
        }
    }
    let list = fs::read_to_string(tools.root.join("machine/order.txt")).unwrap_or_default();
    let names: Vec<&str> = list.split_ascii_whitespace().map(|name| symbols.get(name).map_or(name, String::as_str)).collect();
    let path = tools.build().join("order.txt");
    fs::write(&path, names.join("\n") + "\n")?;
    Ok(path)
}

/// Runs a program one instruction at a time and lists its functions in the order in which they first run.
#[cfg(all(target_os = "linux", target_arch = "aarch64"))]
pub fn trace(program: &std::path::Path, command: &mut Command) -> Result<Vec<String>> {
    use std::os::unix::process::CommandExt;
    let mut functions: Vec<(u64, String)> = output(Command::new("nm").args(["-n", "--defined-only"]).arg(program))?
        .lines()
        .filter_map(|line| {
            let words: Vec<&str> = line.split_ascii_whitespace().collect();
            matches!(words[..], [_, "t" | "T" | "W" | "i", _]).then(|| Some((u64::from_str_radix(words[0], 16).ok()?, short(words[2]).to_string())))?
        })
        // Marks of the assembler, not functions.
        .filter(|f| !f.1.starts_with('$'))
        .collect();
    functions.dedup_by_key(|f| f.0);
    let mut seen = vec![false; functions.len()];
    let mut order = vec![];
    // Safety: only a system call between fork and exec.
    let child =
        unsafe { command.pre_exec(|| if libc::ptrace(libc::PTRACE_TRACEME, 0, 0usize, 0usize) == 0 { Ok(()) } else { Err(std::io::Error::last_os_error()) }) }
            .spawn()?;
    let pid = child.id() as libc::pid_t;
    let mut steps = 0u64;
    let mut within = 0..0;
    loop {
        let mut status = 0;
        // Safety: `child` is ours and stays until this has seen its end.
        if unsafe { libc::waitpid(pid, &mut status, 0) } != pid {
            return Err("the traced program is gone".into());
        }
        if libc::WIFEXITED(status) || libc::WIFSIGNALED(status) {
            println!("{steps} instructions, {} functions, end {status:#x}", order.len());
            return Ok(order);
        }
        let signal = match libc::WSTOPSIG(status) {
            libc::SIGTRAP => 0,
            other => other,
        };
        let mut registers = [0u64; 34];
        let mut space = libc::iovec { iov_base: registers.as_mut_ptr().cast(), iov_len: size_of_val(&registers) };
        // Safety: the registers fit into the space.
        unsafe { libc::ptrace(libc::PTRACE_GETREGSET, pid, 1usize, &mut space) };
        let pc = registers[32];
        if !within.contains(&pc) {
            let next = functions.partition_point(|f| f.0 <= pc);
            if next > 0 && next < functions.len() {
                within = functions[next - 1].0..functions[next].0;
                if !std::mem::replace(&mut seen[next - 1], true) {
                    order.push(functions[next - 1].1.clone());
                }
            }
        }
        steps += 1;
        if signal == 0 && beyond_exclusive(pid, pc) {
            continue;
        }
        if steps > 20_000_000 {
            unsafe { libc::kill(pid, libc::SIGKILL) };
            return Err(format!("no end after {steps} instructions; last at {pc:#x}").into());
        }
        // Safety: as above.
        unsafe { libc::ptrace(libc::PTRACE_SINGLESTEP, pid, 0usize, signal as usize) };
    }
}

/// Each stop makes the processor forget an exclusive load, so its store never succeeds one step at a time. If `pc` is at such
/// a load, this lets the program run until it is behind the loop.
#[cfg(all(target_os = "linux", target_arch = "aarch64"))]
fn beyond_exclusive(pid: libc::pid_t, pc: u64) -> bool {
    // Safety: `pid` is a stopped child that is being traced. These read and write its code, eight bytes at a time.
    let read = |at: u64| unsafe { libc::ptrace(libc::PTRACE_PEEKTEXT, pid, at & !7, 0usize) } as u64;
    let write = |at: u64, words: u64| unsafe { libc::ptrace(libc::PTRACE_POKETEXT, pid, at & !7, words as usize) };
    let word = |at: u64| (read(at) >> ((at & 4) * 8)) as u32;
    let exclusive = |w: u32, loads: u32| w & 0x3fc0_0000 == 0x0800_0000 | loads << 22;
    if !exclusive(word(pc), 1) {
        return false;
    }
    // Behind the branch back, or straight behind the store if there is none.
    let Some(store) = (1..16).map(|i| pc + i * 4).find(|at| exclusive(word(*at), 0)) else { return false };
    let next = store + 4;
    let end = if word(next) >> 25 & 0x3f == 0x1a || word(next) >> 24 == 0x54 { next + 4 } else { next };
    let before = read(end);
    let shift = (end & 4) * 8;
    write(end, before & !(0xffff_ffff << shift) | 0xd420_0000 << shift);
    let mut status = 0;
    unsafe {
        libc::ptrace(libc::PTRACE_CONT, pid, 0usize, 0usize);
        libc::waitpid(pid, &mut status, 0);
    }
    write(end, before);
    // From here on step by step again. A branch out of the loop is not followed until it comes by this place.
    unsafe { libc::ptrace(libc::PTRACE_SINGLESTEP, pid, 0usize, 0usize) };
    true
}

#[cfg(not(all(target_os = "linux", target_arch = "aarch64")))]
pub fn trace(_: &std::path::Path, _: &mut Command) -> Result<Vec<String>> {
    crate::fail("this needs Linux on ARM")
}
