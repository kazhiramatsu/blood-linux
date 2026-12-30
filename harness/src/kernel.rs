//! Turns unkernel's WebAssembly module into a Blood package: gives it a memory of its own, translates it with wasm2blood,
//! and connects it to the host functions in `machine/`.

use crate::{Result, fail, tools::Tools, tools::run};
use sha2::{Digest, Sha256};
use std::{fs, path::Path};

/// What the module holds besides its code.
pub struct Parts {
    pub wasm: Vec<u8>,
    /// The custom sections `unkernel.*`, by name. One of them is the initramfs.
    pub files: Vec<(String, Vec<u8>)>,
    /// The functions that are `KNOWN`, by name.
    functions: Vec<(String, u64)>,
}

/// The functions that `connect` changes or calls: those that run or concern the guest's code, where a machine from a snapshot
/// begins, and what brings the tasks to rest for one.
const KNOWN: [&str; 8] = ["__wasm_init_memory", "kw_cpu_setup", "kw_run", "kw_resume", "kw_set_pgd", "kw_flush_tlb_all", "kw_flush_tlb_range", "kw_parkd_fn"];

struct Reader<'a> {
    bytes: &'a [u8],
    at: usize,
}

impl<'a> Reader<'a> {
    fn byte(&mut self) -> Result<u8> {
        let b = *self.bytes.get(self.at).ok_or("the module ends too early")?;
        self.at += 1;
        Ok(b)
    }

    fn number(&mut self) -> Result<u64> {
        let (mut value, mut shift) = (0u64, 0);
        loop {
            let b = self.byte()?;
            if shift > 63 {
                return fail("a number in the module is too long");
            }
            value |= u64::from(b & 127) << shift;
            shift += 7;
            if b < 128 {
                return Ok(value);
            }
        }
    }

    fn take(&mut self, n: u64) -> Result<&'a [u8]> {
        let end = self.at.checked_add(usize::try_from(n)?).filter(|e| *e <= self.bytes.len()).ok_or("the module ends too early")?;
        let part = &self.bytes[self.at..end];
        self.at = end;
        Ok(part)
    }

    fn name(&mut self) -> Result<String> {
        let n = self.number()?;
        Ok(String::from_utf8(self.take(n)?.to_vec())?)
    }
}

fn number(mut n: u64) -> Vec<u8> {
    let mut out = vec![];
    loop {
        let b = (n & 127) as u8;
        n >>= 7;
        out.push(if n == 0 { b } else { b | 128 });
        if n == 0 {
            return out;
        }
    }
}

fn section(out: &mut Vec<u8>, id: u8, body: &[u8]) {
    out.push(id);
    out.extend(number(body.len() as u64));
    out.extend(body);
}

/// Replaces the imported memory by one of the module's own, `pages` of 64 KiB, and takes the custom sections out. wasm2blood
/// brings an implementation of WASI, but the kernel wants the one of `machine/`. So its imports get another module's name.
pub fn prepare(module: &[u8], pages: u64) -> Result<Parts> {
    let mut r = Reader { bytes: module, at: 0 };
    if r.take(8)? != b"\0asm\x01\0\0\0" {
        return fail("not a WebAssembly module");
    }
    let mut parts = Parts { wasm: module[..8].to_vec(), files: vec![], functions: vec![] };
    let (mut memory, mut placed) = (false, false);
    while r.at < module.len() {
        let id = r.byte()?;
        let size = r.number()?;
        let body = r.take(size)?;
        let mut b = Reader { bytes: body, at: 0 };
        if (6..=12).contains(&id) && !placed && memory {
            let mut own = vec![1, 1];
            own.extend(number(pages));
            own.extend(number(65536));
            section(&mut parts.wasm, 5, &own);
            placed = true;
        }
        match id {
            0 => {
                let name = b.name()?;
                if name == "name" {
                    parts.functions = known_functions(&mut b)?;
                }
                match name.strip_prefix("unkernel.") {
                    Some(name) => parts.files.push((name.to_string(), body[b.at..].to_vec())),
                    None => section(&mut parts.wasm, id, body),
                }
            }
            2 => {
                let mut kept: Vec<Vec<u8>> = vec![];
                for _ in 0..b.number()? {
                    let from = b.name()?;
                    let from = if from == "wasi_snapshot_preview1" { "wasi" } else { &from };
                    let start = b.at;
                    b.name()?;
                    match b.byte()? {
                        0 => {
                            b.number()?;
                            kept.push([&number(from.len() as u64), from.as_bytes(), &body[start..b.at]].concat());
                        }
                        2 => {
                            let flags = b.byte()?;
                            b.number()?;
                            if flags & 1 != 0 {
                                b.number()?;
                            }
                            memory = true;
                        }
                        kind => return fail(format!("the kernel imports something of kind {kind}")),
                    }
                }
                let mut imports = number(kept.len() as u64);
                kept.iter().for_each(|k| imports.extend(k));
                section(&mut parts.wasm, id, &imports);
            }
            _ => section(&mut parts.wasm, id, body),
        }
    }
    if !placed || parts.functions.len() != KNOWN.len() {
        return fail("this is not the kernel that blood-linux knows: no imported memory, or not all functions");
    }
    Ok(parts)
}

fn known_functions(names: &mut Reader) -> Result<Vec<(String, u64)>> {
    let mut found = vec![];
    while names.at < names.bytes.len() {
        let (kind, size) = (names.byte()?, names.number()?);
        let mut b = Reader { bytes: names.take(size)?, at: 0 };
        if kind != 1 {
            continue;
        }
        for _ in 0..b.number()? {
            let (index, name) = (b.number()?, b.name()?);
            if KNOWN.contains(&name.as_str()) {
                found.push((name, index));
            }
        }
    }
    Ok(found)
}

/// Where the text between `from` and `to` is, searching from `at`.
fn between<'a>(text: &'a str, from: &str, to: &str) -> Result<&'a str> {
    let start = text.find(from).ok_or_else(|| format!("wasm2blood wrote no {from:?}"))? + from.len();
    let end = text[start..].find(to).ok_or_else(|| format!("no {to:?} behind {from:?}"))? + start;
    Ok(&text[start..end])
}

/// Declares on every function that it reaches the host, except on the few that only touch memory.
fn needs_host(source: &str) -> String {
    const PLAIN: [&str; 4] = ["fn write_bytes(", "fn bytes(", "fn read_bytes(", "fn memory_pages("];
    let mut out = String::with_capacity(source.len() + source.len() / 50);
    for line in source.split_inclusive('\n') {
        let is_function = ["priv fn ", "pub fn ", "@inline"].iter().any(|p| line.starts_with(p)) && line.contains(" fn ");
        match line.find(" {").filter(|_| is_function && !PLAIN.iter().any(|p| line.contains(p))) {
            Some(at) => {
                out += &line[..at];
                out += " needs { Host }";
                out += &line[at..];
            }
            None => out += line,
        }
    }
    out
}

/// What an import of the kernel does. Devices that the host does not have answer -19, "no such device".
fn import(name: &str, result: Option<&str>) -> Result<String> {
    let zero = |value: &str| format!("{value}{}", result.unwrap_or(""));
    if let Some(call) = name.strip_prefix("wasi_") {
        // The parameters that the function in C takes; it gets the memory first.
        let parameters = match call {
            "proc_exit" => return Ok("Host.proc_exit(p0)".into()),
            "fd_close" => return Ok("Host.fd_close(p0)".into()),
            "sched_yield" => return Ok("0i32".into()),
            "args_sizes_get" | "args_get" | "random_get" | "fd_filestat_get" | "fd_prestat_get" => "01",
            "clock_time_get" => "02",
            "fd_write" | "fd_read" | "poll_oneoff" => "0123",
            "path_open" => "02348",
            _ => return fail(format!("the kernel imports {name}, which the host does not have")),
        };
        let list: Vec<String> = parameters.chars().map(|p| format!("p{p}")).collect();
        return Ok(format!("Host.{call}(mut m, {})", list.join(", ")));
    }
    Ok(match name {
        "unkernel_wasm_switch_to" => "Host.switch_to(mut m, mut g, p0, p1, p2, p3)".into(),
        "unkernel_wasm_dump_stacktrace" => "Host.dump_stacktrace(mut m, p0, p1)".into(),
        "unkernel_wasm_snapshot_point" => "Host.snapshot(mut m, mut g, p0, p1, p2, p3)".into(),
        _ if name.ends_with("_init") || name.ends_with("block_info") => zero("-19"),
        _ if ["console_size", "block_reap", "kw_host_jit_caps"].iter().any(|n| name.ends_with(n)) => zero("0"),
        _ if result.is_some() => format!("assert false\n  {}", zero("0")),
        _ => "assert false".into(),
    })
}

fn imports(source: &str) -> Result<String> {
    let mut out = String::new();
    let mut lines = source.lines();
    while let Some(line) = lines.next() {
        let Some(rest) = line.strip_prefix("priv fn import_").filter(|_| line.ends_with(" {")) else {
            out += line;
            out.push('\n');
            continue;
        };
        let name = &rest[..rest.find('(').ok_or("an import without parameters")?];
        let head = &line[..line.len() - 2];
        let result = head.rsplit_once(") -> ").map(|r| r.1);
        out += &format!("{head} needs {{ Host }} {{\n  {}\n}}\n", import(name, result)?);
        lines.by_ref().find(|l| *l == "}");
    }
    Ok(out)
}

/// The size of the kernel's global variables, which are kept with a snapshot.
fn globals_size(library: &str) -> Result<usize> {
    let mut size = 0usize;
    for field in between(library, "pub struct G {", "}")?.split(',') {
        let bytes = match field.rsplit(' ').find(|w| !w.is_empty()) {
            Some("i32" | "f32") => 4,
            Some("i64" | "f64") => 8,
            other => return fail(format!("a global variable of type {other:?}")),
        };
        size = size.next_multiple_of(bytes) + bytes;
    }
    Ok(size.next_multiple_of(8))
}

/// A kernel that goes on from a snapshot first resets its emulator of the guest's processor, which writes to all of a table of
/// 1.8 MB. That would be most of what a machine writes at its start. So it is done before the snapshot is written, and this
/// takes it out of the function at `at`. Returns the name of the function that does it.
fn without_reset(source: &mut String, at: usize) -> Result<String> {
    let end = at + source[at..].find("\n}\n").ok_or("a function without an end")?;
    let body = &source[at..end];
    // Two loops make it forget what the host's JIT made, which there is none of here. Then it asks the host for a JIT.
    let loops = body.find(" v3 = 9294304i64\n while true {\n").ok_or("kw_resume begins in another way")?;
    let ask = body.find(" v7 = f").ok_or("kw_resume does not ask for a JIT")?;
    let stores = body[loops..ask].lines().filter(|l| l.contains("st16(") || l.contains("st32(")).count();
    let zeros = body[loops..ask].lines().filter(|l| l.ends_with(", 0u64, 0i32)")).count();
    if ask < loops || stores != 25 || zeros != stores || body[loops..ask].matches("while true").count() != 2 {
        return fail("kw_resume is not the function that blood-linux knows");
    }
    // The first call behind that, with the emulator's part of the memory, drops all code that it has decoded.
    let call = ask + 1 + body[ask + 1..].find("\n f").ok_or("kw_resume does not drop the emulator's code")? + 1;
    let line = body[call..].lines().next().unwrap_or_default();
    let name = line.trim().strip_suffix("(mut m, mut g, v2)").and_then(|n| n.strip_prefix('f')).ok_or("kw_resume drops the emulator's code in another way")?;
    let name = format!("x{name}");
    let new = format!("{}{}{}", &body[..loops], &body[ask..call], &body[call + line.len() + 1..]);
    source.replace_range(at..end, &new);
    Ok(name)
}

/// The kernel's task that parks the others waits for a request in the loop of the function at `at`, which is `kw_parkd_fn`, the
/// function with the number `index`. When it has taken one, it now asks the host whether that is all. In a machine that goes on
/// from there it begins again, and does first what it has to do in a machine that goes on from a snapshot.
fn freezes(source: &mut String, at: usize, index: u64) -> Result<()> {
    let end = at + source[at..].find("\n}\n").ok_or("a function without an end")?;
    let body = &source[at..end];
    let restored = between(body, " if ld32(m, ", "i32, 0u64) != 0i32 {\n")?;
    // While there is none: `if requested == done`. Then `current = requested`, `value = wanted`, `wanted = 0`, `snapshot = value`.
    let requested = between(body, "\n  if ld32(m, ", "i32, 0u64) == ld32(m, ")?;
    let mut takes = body.lines().filter(|l| l.starts_with("  st32(mut m, ") && l.ends_with(&format!("i32, 0u64, ld32(m, {requested}i32, 0u64))")));
    let (Some(line), None) = (takes.next(), takes.next()) else { return fail("kw_parkd_fn takes no request, or several") };
    let start = at + body.find(line).unwrap_or_default();
    let four: Vec<&str> = source[start..end].lines().take(4).collect();
    let wanted = between(four[1], "ld32(m, ", "i32")?;
    if four[2] != format!("  st32(mut m, {wanted}i32, 0u64, 0i32)") || !four[3].starts_with("  st32(mut m, ") || !restored.bytes().all(|b| b.is_ascii_digit()) {
        return fail("kw_parkd_fn is not the function that blood-linux knows");
    }
    let behind = start + four.iter().map(|l| l.len() + 1).sum::<usize>();
    let new = format!(
        "  if Host.freeze(mut m, mut g) != 0i32 {{\n   st32(mut m, {restored}i32, 0u64, 1i32)\n   return x{index}(move pass(mut m), mut g, 0i64)\n  }}\n"
    );
    source.insert_str(behind, &new);
    Ok(())
}

/// The memory of a machine that boots is 0, and yet the function at `at` clears all of the kernel's own data that has no other value,
/// almost 10 MB. This leaves it to the host. The function is `__wasm_init_memory`, which runs before all others.
fn clears_first(source: &mut String, at: usize) -> Result<()> {
    let end = at + source[at..].find("\n}\n").ok_or("a function without an end")?;
    let mut lines: Vec<String> = source[at..end].lines().map(String::from).collect();
    let mut found = 0;
    for line in &mut lines {
        let Some((place, size)) = line.strip_prefix(" fill(mut m, ").and_then(|l| l.strip_suffix("i32)")).and_then(|l| l.split_once("i32, 0i32, ")) else {
            continue;
        };
        if size.parse::<u64>()? >= 1 << 20 {
            *line = format!(" Host.clear(mut m, {}i64, {size}i64)", place.parse::<u64>()?);
            found += 1;
        }
    }
    if found != 1 {
        return fail("__wasm_init_memory is not the function that blood-linux knows");
    }
    source.replace_range(at..end, &lines.join("\n"));
    Ok(())
}

/// Later in the boot, the kernel clears 9 MB of that again, for its emulator of the guest's processor. Most of it stays 0. This leaves
/// it to the host as well, in the function at `at`, which is `kw_cpu_setup`.
fn clears(source: &mut String, at: usize) -> Result<()> {
    let end = at + source[at..].find("\n}\n").ok_or("a function without an end")?;
    let body = &source[at..end];
    let begin = body.find("\n while true {\n").ok_or("kw_cpu_setup clears nothing")? + 1;
    let base: u64 = between(&body[begin..], " while true {\n  v1 = (v0 + ", "i64)\n")?.parse()?;
    let size: u64 = between(&body[begin..], "\n  if v0 != ", "i64 { continue }\n")?.parse()?;
    let place = |n: u64| match n {
        0 => "v1".to_string(),
        8 => "(v1 - (-64i64))".to_string(),
        _ => format!("(v1 + {}i64)", n * 8),
    };
    let stores: String = (0..9).map(|n| format!("  st64(mut m, {}.to_i32(), 0u64, 0i64)\n", place(n))).collect();
    let known = format!(" while true {{\n  v1 = (v0 + {base}i64)\n{stores}  v0 = (v0 + 72i64)\n  if v0 != {size}i64 {{ continue }}\n  break\n }}\n");
    // Before the loop, `v0` is only declared, as 0.
    if !body[begin..].starts_with(&known) || body[..begin].contains("\n v0 = ") || !body.contains("\n let v0 = 0i64\n") || size % 72 != 0 {
        return fail("kw_cpu_setup is not the function that blood-linux knows");
    }
    let new = format!(" Host.clear(mut m, {base}i64, {size}i64)\n v0 = {size}i64\n v1 = {}i64\n", base + size - 72);
    source.replace_range(at + begin..at + begin + known.len(), &new);
    Ok(())
}

/// Connects the translated kernel in `package` with `machine/`, which leads to the translator of the guest's code.
fn connect(package: &Path, machine: &Path, parts: &Parts) -> Result<()> {
    // Functions that get another body. What was `x12` is `o12` then.
    let calls = [
        ("kw_run", "Host.guest_run(mut w, mut g, p0, p1)"),
        // The emulator behind them need not know if translated code runs.
        ("kw_flush_tlb_range", "if Host.guest_flush(p1, p2) == 0i32 { o#(move w, mut g, p0, p1, p2) }"),
        ("kw_flush_tlb_all", "if Host.guest_flush(0i64, -1i64) == 0i32 { o#(move w, mut g) }"),
        ("kw_set_pgd", "if Host.guest_tables(mut w, p0) == 0i32 { o#(move w, mut g, p0) }"),
    ];
    let index = |name: &str| parts.functions.iter().find(|f| f.0 == name).map(|f| f.1).ok_or(format!("no {name}"));
    let resume = format!("priv fn x{}(", index("kw_resume")?);
    let (parkd, setup, first) = (index("kw_parkd_fn")?, index("kw_cpu_setup")?, index("__wasm_init_memory")?);
    let (mut reset, mut frozen, mut cleared) = (String::new(), 0, 0);
    let mut replaced = vec![];
    for (name, call) in calls {
        let index = index(name)?;
        replaced.push((index, call.replace('#', &index.to_string()), 0));
    }
    for entry in fs::read_dir(package)? {
        let path = entry?.path();
        if !path.file_name().is_some_and(|n| n.to_string_lossy().starts_with("code_")) {
            continue;
        }
        let mut source = needs_host(&fs::read_to_string(&path)?);
        for (index, call, found) in &mut replaced {
            let head = format!("priv fn x{index}(move w: [u8], mut g: G");
            let Some(start) = source.find(&head) else { continue };
            let line = source[start..].lines().next().filter(|l| l.ends_with(" needs { Host } {")).ok_or("a function of another shape")?;
            let new = format!("@inline(always) {line}\n  {call}\n}}\n");
            let end = start + source[start..].find("\n}\n").ok_or("a function without an end")? + 3;
            source.insert_str(end, &new);
            source.replace_range(start..start + "priv fn x".len(), "priv fn o");
            *found += 1;
        }
        if let Some(at) = source.find(&resume) {
            reset = without_reset(&mut source, at)?;
        }
        if let Some(at) = source.find(&format!("priv fn x{parkd}(")) {
            freezes(&mut source, at, parkd)?;
            frozen += 1;
        }
        if let Some(at) = source.find(&format!("priv fn x{setup}(")) {
            clears(&mut source, at)?;
            cleared += 1;
        }
        if let Some(at) = source.find(&format!("priv fn x{first}(")) {
            clears_first(&mut source, at)?;
            cleared += 1;
        }
        fs::write(path, source)?;
    }
    if frozen != 1 || cleared != 2 {
        return fail("kw_parkd_fn, kw_cpu_setup or __wasm_init_memory is not there");
    }
    if let Some(r) = replaced.iter().find(|r| r.2 != 1) {
        return fail(format!("function {} is there {} times", r.0, r.2));
    }
    let library = fs::read_to_string(package.join("lib.blood"))?;
    let entry = |name: &str| -> Result<String> {
        let line = between(&library, &format!("pub fn {name}("), "\n")?;
        Ok(between(line, "{ ", "(")?.to_string())
    };
    let host = fs::read_to_string(machine.join("host.blood"))?;
    let host = host.replace("FORK", &entry("ret_from_fork")?).replace("RESUME", &entry("kw_resume")?);
    let host = host.replace("RUN", &format!("o{}", index("kw_run")?)).replace("RESET", &reset).replace("TABLES", &format!("o{}", index("kw_set_pgd")?));
    fs::write(package.join("host.blood"), host)?;
    let id: String = Sha256::digest(&parts.wasm).iter().map(|b| format!("{b:02x}")).collect();
    fs::write(package.join("kernel_id.h"), format!("#define KERNEL_ID \"{id}\"\n#define GLOBALS {}\n", globals_size(&library)?))?;
    fs::write(package.join("lib.blood"), needs_host(&library).replace("pub struct G {", "@repr(C) @derive(Copy)\npub struct G {"))?;
    let source = fs::read_to_string(package.join("imports.blood"))?;
    fs::write(package.join("imports.blood"), imports(&source)?)?;
    // The C functions join it when the program is linked, so that a change there does not mean to compile the kernel again.
    let ffi = "ffi: Ffi { symbols: [\"wasm2blood_*\"] }";
    fs::write(package.join("package.blood"), format!("Package {{\n    name: \"kernel\"\n    version: \"0.1.0\"\n    caps: []\n    {ffi}\n}}\n"))?;
    Ok(())
}

/// The bytes of a string that wasm2blood has written: four characters for three of them.
fn unpack(text: &[u8], size: usize) -> Vec<u8> {
    let digit = |c: &u8| if *c == b'~' { 52 } else { u32::from(*c) - 40 };
    let words = text.chunks(4).map(|four| four.iter().rev().fold(0, |word, c| word << 6 | digit(c)));
    let mut bytes: Vec<u8> = words.flat_map(|word| word.to_le_bytes().into_iter().take(3)).collect();
    bytes.truncate(size);
    bytes
}

/// Takes the kernel's data out of its source, where it is text that a machine would have to read whenever it boots. The bytes go
/// into the file `to`, which becomes part of the program: how many pieces there are, the address and the size of each, and all
/// of them one after the other.
fn take_data(package: &Path, to: &Path) -> Result<()> {
    if package.join("data_1.blood").exists() {
        return fail("the kernel has more data than blood-linux knows");
    }
    let path = package.join("data_0.blood");
    let source = fs::read_to_string(&path)?;
    let (mut pieces, mut bytes, mut count) = (vec![], vec![], 0u64);
    for line in source.lines().filter(|l| l.contains("unpack(")) {
        let numbers = between(line, "unpack(mut m, ", "u64, b")?;
        let (at, size) = numbers.split_once("u64, ").ok_or("data of another shape")?;
        let (at, size): (u64, u64) = (at.parse()?, size.parse()?);
        let piece = unpack(between(line, "b\"", "\"")?.as_bytes(), size as usize);
        if piece.len() as u64 != size {
            return fail("a piece of the kernel's data has another size than it should");
        }
        pieces.extend([at, size].map(u64::to_le_bytes).concat());
        bytes.extend(piece);
        count += 1;
    }
    fs::write(to, [&count.to_le_bytes()[..], &pieces, &bytes].concat())?;
    Ok(fs::write(path, "namespace kernel\n\npriv fn data_0(mut m: [u8]) needs { Host } { Host.data(mut m) }\n")?)
}

/// Writes the package of the kernel, and its data and its initramfs next to the machine.
pub fn translate(tools: &Tools) -> Result<()> {
    let parts = prepare(&fs::read(tools.unkernel().join("dist/unkernel.wasm"))?, 4096)?;
    let work = tools.build();
    let package = work.join("kernel");
    // The package holds nothing but what this function writes, and old files would be compiled too.
    if package.exists() {
        fs::remove_dir_all(&package)?;
    }
    fs::create_dir_all(&work)?;
    fs::write(work.join("kernel.wasm"), &parts.wasm)?;
    let initramfs = parts.files.iter().find(|f| f.0 == "initrd").ok_or("the kernel carries no initramfs")?;
    fs::write(work.join("initrd"), &initramfs.1)?;
    run(std::process::Command::new(tools.wasm2blood()).arg(work.join("kernel.wasm")).arg("-o").arg(&package).args(["--name", "kernel"]))?;
    take_data(&package, &work.join("data"))?;
    connect(&package, &tools.root.join("machine"), &parts)
}
