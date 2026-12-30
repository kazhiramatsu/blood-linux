//! One command for everything: builds the machine, decides whether a change is good, keeps the history and draws the charts.

mod build;
mod cache;
mod chart;
mod check;
mod history;
mod kernel;
mod kpi;
mod measure;
mod order;
mod process;
mod profile;
mod release;
mod tools;

use std::{
    fs,
    path::{Path, PathBuf},
    process::{Command, ExitCode},
};
use tools::{Tools, output};

pub type Result<T> = std::result::Result<T, Box<dyn std::error::Error>>;

pub fn fail<T>(message: impl Into<String>) -> Result<T> {
    Err(message.into().into())
}

const USAGE: &str = "\
usage: cargo harness COMMAND

  setup                            download the pinned Blood, wasm2blood and unkernel into .tools
  build                            translate the kernel and build the machine into target/machine
  translator                       build only the translator of the guest's code
  run                              boot to a shell on this terminal
  check                            formatting, lints, and the guest's processor against the host's
  measure [--out DIR]              measure the KPIs, judge them, add this commit to the history, draw the charts
  record --results FILE --out DIR  add measured results to the history in DIR, draw the charts
  render --out DIR                 draw the charts again from the data in DIR
  definitions                      print what each KPI means
  blood [--update]                 is there a newer release of Blood? --update pins it
  profile starts|WORKLOAD          where the time goes (Linux with `perf`)

`build` takes several minutes and 11 GB of memory. The heavy commands are meant for GitHub Actions (.github/workflows/ci.yml).
";

fn main() -> ExitCode {
    match dispatch(std::env::args().skip(1).collect()) {
        Ok(code) => code,
        Err(e) => {
            eprintln!("error: {e}");
            ExitCode::FAILURE
        }
    }
}

fn dispatch(args: Vec<String>) -> Result<ExitCode> {
    let tools = Tools::new();
    cache::trim(&tools)?;
    let option = |name: &str| args.iter().position(|a| a == name).and_then(|i| args.get(i + 1));
    let out = option("--out").map_or(tools.root.join("target/kpi"), PathBuf::from);
    match args.first().map(String::as_str) {
        Some("setup") => tools.setup()?,
        Some("build") => {
            tools.require()?;
            build::all(&tools)?;
            println!("ready: {}", tools.machine().display());
        }
        Some("translate") => kernel::translate(&tools)?,
        Some("translator") => build::translator(&tools)?,
        Some("run") => {
            tools.require()?;
            build::all(&tools)?;
            let status = measure::machine(&tools).status()?;
            return Ok(if status.success() { ExitCode::SUCCESS } else { ExitCode::FAILURE });
        }
        Some("check") => return check(&tools),
        Some("measure") => return measure(&tools, &out),
        Some("record") => _ = record(&tools, &out, &read_results(Path::new(option("--results").ok_or("record needs --results FILE")?))?)?,
        Some("render") => render(&out)?,
        Some("profile") => match args.get(1).map(String::as_str) {
            Some("starts") => profile::starts(&tools)?,
            Some("order") => profile::order(&tools)?,
            name => profile::work(&tools, name.ok_or("profile what?")?)?,
        },
        // A step of `profile`, which watches it from outside.
        Some("repeat-starts") => {
            for _ in 0..args.get(1).map_or(Ok(100), |n| n.parse())? {
                measure::start(&tools, &tools.build().join("snapshot"))?;
            }
        }
        Some("blood") => release::check(&tools, args.iter().any(|a| a == "--update"))?,
        Some("definitions") => print!("{}", kpi::definitions()),
        _ => {
            print!("{USAGE}");
            return Ok(ExitCode::from(2));
        }
    }
    Ok(ExitCode::SUCCESS)
}

fn check(tools: &Tools) -> Result<ExitCode> {
    tools.require()?;
    let steps: [&[&str]; 2] = [&["fmt", "--all", "--check"], &["clippy", "--release", "--workspace", "--all-targets", "--", "-D", "warnings"]];
    let mut failed = vec![];
    for step in steps {
        println!("== cargo {}", step.join(" "));
        if !Command::new("cargo").args(step).current_dir(&tools.root).status()?.success() {
            failed.push(step[0]);
        }
    }
    if cfg!(target_arch = "aarch64") {
        kernel::translate(tools)?;
        let mut results = measure::Results::new();
        check::processor(tools, &mut results)?;
        if results.values().any(|failures| *failures > 0.0) {
            failed.push("processor");
        }
    }
    if failed.is_empty() { Ok(ExitCode::SUCCESS) } else { fail(format!("failed: {}", failed.join(", "))) }
}

fn measure(tools: &Tools, out: &Path) -> Result<ExitCode> {
    tools.require()?;
    fs::create_dir_all(out)?;
    let results = measure::all(tools)?;
    write_results(&tools.build().join("results.tsv"), &results)?;
    let (report, failures) = record(tools, out, &results)?;
    println!("{report}");
    if failures.is_empty() { Ok(ExitCode::SUCCESS) } else { fail(failures.join("\n       ")) }
}

/// Adds the results of the current commit to the history in `out`. Returns the report and the limits missed.
fn record(tools: &Tools, out: &Path, results: &measure::Results) -> Result<(String, Vec<String>)> {
    let git = |args: &[&str]| output(Command::new("git").args(args).current_dir(&tools.root)).unwrap_or_default();
    let commits = git(&["log", "--reverse", "--format=%h %cd", "--date=short"]);
    let commits: Vec<(&str, &str)> = commits.lines().filter_map(|l| l.split_once(' ')).collect();
    let (commit, date) = commits.last().copied().unwrap_or(("working-tree", ""));

    let path = out.join("history.tsv");
    let mut rows = history::read(&path)?;
    // Measuring a commit again replaces its row. Runs may finish in any order; unknown commits are newer ones.
    rows.retain(|r| r.commit != commit);
    rows.push(history::Row::new(commit.into(), date.into(), results));
    rows.sort_by_key(|r| commits.iter().position(|c| c.0 == r.commit).unwrap_or(usize::MAX));
    let at = rows.iter().position(|r| r.commit == commit).unwrap();
    let host = rows[at].get("host");
    let verdict = kpi::judge(results, &|kpi| {
        let mut earlier = rows[..at].iter().rev();
        if kpi.depends_on_host() { earlier.find(|r| host.is_some() && r.get("host") == host) } else { earlier.next() }
    });
    history::write(&path, &rows)?;

    let report = format!("# KPIs ({commit})\n\n{}\n## Details\n\n{}\n## How it is measured\n\n{}", verdict.markdown, kpi::details(results), kpi::definitions());
    // The program of an older commit may not know all that is in the results of the latest one, so it leaves them alone.
    if at + 1 == rows.len() {
        write_results(&out.join("results.tsv"), results)?;
        fs::write(out.join("KPI.md"), &report)?;
        render(out)?;
    } else {
        draw_progress(out, &rows)?;
    }
    Ok((report, verdict.failures))
}

fn write_results(path: &Path, results: &measure::Results) -> Result<()> {
    let text: String = results.iter().map(|(k, v)| format!("{k}\t{v:.4}\n")).collect();
    Ok(fs::write(path, text)?)
}

fn read_results(path: &Path) -> Result<measure::Results> {
    let text = fs::read_to_string(path)?;
    text.lines().filter_map(|l| l.split_once('\t')).map(|(k, v)| Ok((k.to_string(), v.parse()?))).collect()
}

fn draw_progress(out: &Path, rows: &[history::Row]) -> Result<()> {
    for theme in &chart::THEMES {
        fs::write(out.join(format!("progress-{}.svg", theme.name)), chart::progress(theme, rows))?;
    }
    Ok(())
}

fn render(out: &Path) -> Result<()> {
    draw_progress(out, &history::read(&out.join("history.tsv"))?)?;
    let results = read_results(&out.join("results.tsv"))?;
    for theme in &chart::THEMES {
        let charts = [("speed", chart::speed(theme, &results)), ("start", chart::start(theme, &results))];
        for (name, chart) in charts {
            if let Some(chart) = chart {
                fs::write(out.join(format!("{name}-{}.svg", theme.name)), chart)?;
            }
        }
    }
    Ok(())
}
