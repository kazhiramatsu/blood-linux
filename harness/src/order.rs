//! The order of the functions in the program. A machine uses a few thousand of the 60,000, and if these lie next to each other,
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
    // Large arrays first. So what is small lies next to each other behind them.
    let large = ["guards", "events", "spare", "file", "part", "first"];
    let names: Vec<&str> = large.into_iter().chain(list.split_ascii_whitespace()).map(|name| symbols.get(name).map_or(name, String::as_str)).collect();
    let path = tools.build().join("order.txt");
    fs::write(&path, names.join("\n") + "\n")?;
    Ok(path)
}

/// Runs a program and lists its functions in the order in which they first run. Each of them begins with a breakpoint, which goes
/// when it is reached.
#[cfg(all(target_os = "linux", target_arch = "aarch64"))]
pub fn trace(program: &std::path::Path, command: &mut Command) -> Result<Vec<String>> {
    use std::os::unix::{fs::FileExt, process::CommandExt};
    const BREAK: [u8; 4] = 0xd420_0000u32.to_le_bytes();
    let mut functions: Vec<(u64, String)> = output(Command::new("nm").args(["-n", "--defined-only"]).arg(program))?
        .lines()
        .filter_map(|line| {
            let words: Vec<&str> = line.split_ascii_whitespace().collect();
            matches!(words[..], [_, "t" | "T" | "W" | "i", _]).then(|| Some((u64::from_str_radix(words[0], 16).ok()?, short(words[2]).to_string())))?
        })
        // Marks of the assembler, not functions.
        .filter(|f| !f.1.starts_with('$') && f.0 % 4 == 0)
        .collect();
    functions.dedup_by_key(|f| f.0);
    // Safety: only a system call between fork and exec.
    let child =
        unsafe { command.pre_exec(|| if libc::ptrace(libc::PTRACE_TRACEME, 0, 0usize, 0usize) == 0 { Ok(()) } else { Err(std::io::Error::last_os_error()) }) }
            .spawn()?;
    let pid = child.id() as libc::pid_t;
    let wait = || {
        let mut status = 0;
        // Safety: `child` is ours and stays until this has seen its end.
        if unsafe { libc::waitpid(pid, &mut status, 0) } == pid { Ok(status) } else { Err("the traced program is gone") }
    };
    let mut status = wait()?; // It stops before its first instruction.
    let memory = fs::OpenOptions::new().read(true).write(true).open(format!("/proc/{pid}/mem"))?;
    let mut code = vec![BREAK; functions.len()];
    for (f, code) in functions.iter().zip(&mut code) {
        // A few symbols are only numbers, and nothing is there.
        if memory.read_exact_at(code, f.0).is_ok() {
            memory.write_all_at(&BREAK, f.0)?;
        }
    }
    let mut order = vec![];
    while !libc::WIFEXITED(status) && !libc::WIFSIGNALED(status) {
        let mut signal = libc::WSTOPSIG(status);
        if signal == libc::SIGTRAP {
            let mut registers = [0u64; 34];
            let mut space = libc::iovec { iov_base: registers.as_mut_ptr().cast(), iov_len: size_of_val(&registers) };
            // Safety: the registers fit into the space.
            unsafe { libc::ptrace(libc::PTRACE_GETREGSET, pid, 1usize, &mut space) };
            signal = 0;
            if let Ok(i) = functions.binary_search_by_key(&registers[32], |f| f.0) {
                memory.write_all_at(&code[i], functions[i].0)?;
                order.push(functions[i].1.clone());
            }
        }
        // Safety: `pid` is a stopped child that is being traced.
        unsafe { libc::ptrace(libc::PTRACE_CONT, pid, 0usize, signal as usize) };
        status = wait()?;
    }
    println!("{} functions, end {status:#x}", order.len());
    if status == 0 { Ok(order) } else { Err("the traced program failed".into()) }
}

#[cfg(not(all(target_os = "linux", target_arch = "aarch64")))]
pub fn trace(_: &std::path::Path, _: &mut Command) -> Result<Vec<String>> {
    crate::fail("this needs Linux on ARM")
}
