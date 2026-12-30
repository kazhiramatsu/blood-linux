//! The KPIs: what each one means, its limit, and how a run is judged.

use crate::{
    history::Row,
    measure::{ENGINES, Results, STARTS, WORKLOADS},
};
use std::fmt::Write;

#[derive(Clone, Copy, PartialEq)]
pub enum Kind {
    /// Must hold. The harness fails otherwise.
    Must,
    /// A goal. Missing it is reported, not failed; getting worse than the previous commit fails.
    Goal,
    /// Written down only.
    Record,
}

#[derive(Clone, Copy)]
pub enum Limit {
    Below(f64),
    AtMost(f64),
    AtLeast(f64),
}

pub struct Kpi {
    pub id: &'static str,
    pub title: &'static str,
    pub kind: Kind,
    pub limit: Limit,
    /// How much worse than the previous commit still counts as noise, as a fraction.
    pub noise: f64,
    pub how: &'static str,
    value: fn(&Results) -> Option<f64>,
}

fn get(results: &Results, key: &str) -> Option<f64> {
    results.get(key).copied()
}

/// One tool divided by another, so below 1 is better.
pub fn ratio(results: &Results, group: &str, (tool, base): (&str, &str), name: &str, what: &str) -> Option<f64> {
    Some(get(results, &format!("{group}.{tool}.{name}.{what}"))? / get(results, &format!("{group}.{base}.{name}.{what}"))?)
}

const UNKERNEL: (&str, &str) = ("blood", "unkernel");
const GOLINUX: (&str, &str) = ("blood", "golinux");
const INTERPRETED: (&str, &str) = ("blood0", "unkernel0");

fn worst(results: &Results, group: &str, pair: (&str, &str), names: &[&str], what: &str) -> Option<f64> {
    names.iter().map(|n| ratio(results, group, pair, n, what)).try_fold(0f64, |a, b| Some(a.max(b?)))
}

pub fn mean(results: &Results, group: &str, pair: (&str, &str), names: &[&str], what: &str) -> Option<f64> {
    let sum = names.iter().map(|n| ratio(results, group, pair, n, what)).try_fold(0f64, |a, b| Some(a + b?.ln()))?;
    Some((sum / names.len() as f64).exp())
}

const TIME: f64 = 0.15;
const COUNT: f64 = 0.05;
const MEMORY: f64 = 0.10;
/// Most of what a machine from a snapshot takes are pages of files. How many the system maps along with a page that is needed depends
/// on how they lie in its cache: one and the same commit took 8.2 MB in one run and 8.6 in the next.
const FILES: f64 = 0.15;

/// Whether a KPI sums up all workloads, so that adding one changes it.
fn covers_workloads(id: &str) -> bool {
    id.ends_with(".worst") || id.ends_with(".mean")
}

pub const KPIS: [Kpi; 22] = [
    Kpi {
        id: "workloads",
        title: "Workloads",
        kind: Kind::Record,
        limit: Limit::AtLeast(6.0),
        noise: 0.0,
        how: "Number of workloads that the KPIs for speed cover. When it changes, those are not compared with the previous commit",
        value: |_| Some(WORKLOADS.len() as f64),
    },
    Kpi {
        id: "host",
        title: "Processor of the host",
        kind: Kind::Record,
        limit: Limit::AtLeast(0.0),
        noise: 0.0,
        how: "The part number that Linux reports. GitHub's hosts differ in speed, so times are compared with the latest earlier commit measured on the same processor",
        value: |r| get(r, "host.cpu"),
    },
    Kpi {
        id: "correct",
        title: "Wrong results",
        kind: Kind::Must,
        limit: Limit::AtMost(0.0),
        noise: 0.0,
        how: "How often the output of a workload differs between blood-linux, unkernel and go-linux",
        value: |r| get(r, "mismatches"),
    },
    Kpi {
        id: "boots",
        title: "Failed boots",
        kind: Kind::Must,
        limit: Limit::AtMost(0.0),
        noise: 0.0,
        how: "Of 40 boots, half of them with random addresses and every other one with code from an earlier boot, those that did not get to a shell and a clean end. One more machine has to show what is typed, and what a program writes, before the line ends",
        value: |r| get(r, "boots.failed"),
    },
    Kpi {
        id: "cpu",
        title: "Failed processor tests",
        kind: Kind::Must,
        limit: Limit::AtMost(0.0),
        noise: 0.0,
        how: "Of 5 tests that compare translated code with the processor itself: every instruction on registers, every load and store, random sequences, compiled functions, and whole programs whose pages move while they run",
        value: |r| get(r, "cpu.failed"),
    },
    Kpi {
        id: "time.worst",
        title: "Run time vs unkernel (worst)",
        kind: Kind::Must,
        limit: Limit::Below(1.0),
        noise: TIME,
        how: "Worst time ratio among the workloads. Both sides translate the guest's code at run time",
        value: |r| worst(r, "run", UNKERNEL, &WORKLOADS, "ms"),
    },
    Kpi {
        id: "time.mean",
        title: "Run time vs unkernel (mean)",
        kind: Kind::Goal,
        limit: Limit::AtMost(0.25),
        noise: TIME,
        how: "Geometric mean of the same ratios",
        value: |r| mean(r, "run", UNKERNEL, &WORKLOADS, "ms"),
    },
    Kpi {
        id: "golinux.time.worst",
        title: "Run time vs go-linux (worst)",
        kind: Kind::Must,
        limit: Limit::Below(1.0),
        noise: TIME,
        how: "Worst time ratio among the workloads to go-linux with its JIT for basic blocks. Below 1, blood-linux is faster in every one of them",
        value: |r| worst(r, "run", GOLINUX, &WORKLOADS, "ms"),
    },
    Kpi {
        id: "golinux.time.mean",
        title: "Run time vs go-linux (mean)",
        kind: Kind::Goal,
        limit: Limit::AtMost(0.70),
        noise: TIME,
        how: "Geometric mean of the same ratios",
        value: |r| mean(r, "run", GOLINUX, &WORKLOADS, "ms"),
    },
    Kpi {
        id: "emulator.time.worst",
        title: "Run time vs unkernel, both interpreting (worst)",
        kind: Kind::Must,
        limit: Limit::Below(1.0),
        noise: TIME,
        how: "Worst time ratio when neither side translates the guest's code. This compares the code of wasm2blood with that of V8",
        value: |r| worst(r, "run", INTERPRETED, &WORKLOADS, "ms"),
    },
    Kpi {
        id: "emulator.time.mean",
        title: "Run time vs unkernel, both interpreting (mean)",
        kind: Kind::Goal,
        limit: Limit::AtMost(0.60),
        noise: TIME,
        how: "Geometric mean of the same ratios",
        value: |r| mean(r, "run", INTERPRETED, &WORKLOADS, "ms"),
    },
    Kpi {
        id: "memory.worst",
        title: "Peak memory vs unkernel (worst)",
        kind: Kind::Must,
        limit: Limit::Below(1.0),
        noise: MEMORY,
        how: "Worst ratio of the maximum RSS of the process that holds the machine",
        value: |r| worst(r, "run", UNKERNEL, &WORKLOADS, "peak_mb"),
    },
    Kpi {
        id: "memory.mean",
        title: "Peak memory vs unkernel (mean)",
        kind: Kind::Goal,
        limit: Limit::AtMost(0.50),
        noise: MEMORY,
        how: "Geometric mean of the same ratios",
        value: |r| mean(r, "run", UNKERNEL, &WORKLOADS, "peak_mb"),
    },
    Kpi {
        id: "instructions.mean",
        title: "Instructions vs unkernel (mean)",
        kind: Kind::Goal,
        limit: Limit::AtMost(0.40),
        noise: COUNT,
        how: "Geometric mean of the ratios of instructions in user mode, boot not included",
        value: |r| mean(r, "run", UNKERNEL, &WORKLOADS, "minstr"),
    },
    Kpi {
        id: "start.ratio",
        title: "Start from a snapshot vs a native process",
        kind: Kind::Goal,
        limit: Limit::AtMost(2.5),
        noise: TIME,
        how: "Time from starting blood-linux until its shell has answered, divided by the same for BusyBox sh as a native process. Medians of 200, taken by turns",
        value: |r| Some(get(r, "start.snapshot.answer")? / get(r, "start.sh.answer")?),
    },
    Kpi {
        id: "start.ms",
        title: "Start from a snapshot (ms)",
        kind: Kind::Goal,
        limit: Limit::AtMost(2.0),
        noise: TIME,
        how: "The same time for blood-linux alone",
        value: |r| get(r, "start.snapshot.answer"),
    },
    Kpi {
        id: "start.mb",
        title: "Peak memory of a machine from a snapshot (MB)",
        kind: Kind::Goal,
        limit: Limit::AtMost(16.0),
        noise: FILES,
        how: "Maximum RSS of that process, which includes pages that machines share",
        value: |r| get(r, "start.snapshot.peak_mb"),
    },
    Kpi {
        id: "boot.ratio",
        title: "Boot vs unkernel",
        kind: Kind::Must,
        limit: Limit::Below(1.0),
        noise: TIME,
        how: "Time from starting the program until the shell of a machine that boots has answered, divided by the same for unkernel",
        value: |r| Some(get(r, "start.blood.answer")? / get(r, "start.unkernel.answer")?),
    },
    Kpi {
        id: "boot.ms",
        title: "Boot (ms)",
        kind: Kind::Goal,
        limit: Limit::AtMost(20.0),
        noise: TIME,
        how: "The same time for blood-linux alone. The code that the first machine has translated is kept for the others",
        value: |r| get(r, "start.blood.answer"),
    },
    Kpi {
        id: "boot.first.ms",
        title: "First boot (ms)",
        kind: Kind::Record,
        limit: Limit::AtMost(20.0),
        noise: TIME,
        how: "The same time for a machine that finds no code from an earlier one and translates all of it",
        value: |r| get(r, "start.first.answer"),
    },
    Kpi {
        id: "snapshot.mb",
        title: "Size of a snapshot (MB)",
        kind: Kind::Record,
        limit: Limit::AtMost(16.0),
        noise: MEMORY,
        how: "The file with a machine whose shell waits for its first command",
        value: |r| get(r, "snapshot.mb"),
    },
    Kpi {
        id: "snapshot.disk.mb",
        title: "Room for a snapshot on the disk (MB)",
        kind: Kind::Record,
        limit: Limit::AtMost(16.0),
        noise: MEMORY,
        how: "What that file takes there. Long parts of it that are 0 are not stored",
        value: |r| get(r, "snapshot.disk.mb"),
    },
];

impl Kpi {
    pub fn value(&self, results: &Results) -> Option<f64> {
        (self.value)(results)
    }

    fn met(&self, value: f64) -> bool {
        match self.limit {
            Limit::Below(l) => value < l,
            Limit::AtMost(l) => value <= l,
            Limit::AtLeast(l) => value >= l,
        }
    }

    /// Whether the value depends on how fast the host is.
    pub fn depends_on_host(&self) -> bool {
        self.noise == TIME
    }

    fn worse(&self, value: f64, before: f64) -> bool {
        // The history keeps four digits.
        let value = (value * 1e4).round() / 1e4;
        match self.limit {
            Limit::AtLeast(_) => value < before * (1.0 - self.noise) - 1e-9,
            _ => value > before * (1.0 + self.noise) + 1e-9,
        }
    }
}

pub fn number(value: f64) -> String {
    if value == value.trunc() || value.abs() >= 100.0 { format!("{value:.0}") } else { format!("{value:.2}") }
}

pub struct Verdict {
    pub markdown: String,
    pub failures: Vec<String>,
}

/// Judges a run against the limits and against the earlier commit that `earlier` finds for a KPI.
pub fn judge<'a>(results: &Results, earlier: &dyn Fn(&Kpi) -> Option<&'a Row>) -> Verdict {
    let mut failures = vec![];
    let mut out = String::from("| Kind | KPI | Limit | Before | Now | Verdict |\n|---|---|---|---|---|---|\n");
    for kpi in &KPIS {
        let limit = match kpi.limit {
            Limit::Below(l) => format!("below {}", number(l)),
            Limit::AtMost(l) => format!("at most {}", number(l)),
            Limit::AtLeast(l) => format!("at least {}", number(l)),
        };
        let kind = match kpi.kind {
            Kind::Must => "**must**",
            Kind::Goal => "goal",
            Kind::Record => "record",
        };
        let earlier = earlier(kpi);
        let (value, before) = (kpi.value(results), earlier.and_then(|r| r.get(kpi.id)));
        let same_workloads = earlier.and_then(|r| r.get("workloads")) == Some(WORKLOADS.len() as f64);
        let comparable = same_workloads || !covers_workloads(kpi.id);
        let worse = comparable && value.zip(before).is_some_and(|(v, b)| kpi.worse(v, b));
        let state = match value {
            None if kpi.kind == Kind::Must => "❌ could not be measured",
            None => "— not measured",
            Some(_) if kpi.kind == Kind::Record => "—",
            Some(v) if !kpi.met(v) && kpi.kind == Kind::Must => "❌ required, but missed",
            Some(_) if worse => "❌ worse than before",
            Some(v) if !kpi.met(v) => "⚠️ not reached yet",
            Some(_) => "✅",
        };
        let show = |v: Option<f64>| v.map_or("—".into(), number);
        if state.starts_with('❌') {
            failures.push(format!("{}: {} ({state}, limit: {limit}, before: {})", kpi.title, show(value), show(before)));
        }
        writeln!(out, "| {kind} | {} | {limit} | {} | {} | {state} |", kpi.title, show(before), show(value)).unwrap();
    }
    Verdict { markdown: out, failures }
}

pub fn definitions() -> String {
    let mut out = String::from("| ID | KPI | How it is measured |\n|---|---|---|\n");
    KPIS.iter().for_each(|k| writeln!(out, "| `{}` | {} | {} |", k.id, k.title, k.how).unwrap());
    out
}

/// Raw numbers side by side, for reading a KPI's cause.
pub fn details(results: &Results) -> String {
    let show = |key: String, digits: usize| get(results, &key).map_or("—".into(), |v| format!("{v:.digits$}"));
    let mut out = String::from("**Run time compared with others**, below 1 is faster\n\n| Compared with |");
    WORKLOADS.iter().for_each(|w| write!(out, " {w} |").unwrap());
    out += "\n|---|";
    WORKLOADS.iter().for_each(|_| out += "---:|");
    for (title, pair) in [("unkernel", UNKERNEL), ("go-linux", GOLINUX)] {
        write!(out, "\n| {title} |").unwrap();
        for w in WORKLOADS {
            match ratio(results, "run", pair, w, "ms") {
                Some(r) if r < 1.0 => write!(out, " {r:.2} |").unwrap(),
                Some(r) => write!(out, " **{r:.2}** ❌ |").unwrap(),
                None => out += " — |",
            }
        }
    }
    out += "\n\n";
    for (what, title) in [("ms", "Run time, ms"), ("peak_mb", "Peak memory of the process, MB"), ("minstr", "Million instructions, boot not included")] {
        write!(out, "**{title}**\n\n| Engine |").unwrap();
        WORKLOADS.iter().for_each(|w| write!(out, " {w} |").unwrap());
        out += "\n|---|";
        WORKLOADS.iter().for_each(|_| out += "---:|");
        for (engine, title) in ENGINES {
            write!(out, "\n| {title} |").unwrap();
            WORKLOADS.iter().for_each(|w| write!(out, " {} |", show(format!("run.{engine}.{w}.{what}"), 1)).unwrap());
        }
        out += "\n\n";
    }
    out += "**Starting**, medians\n\n| What | Answer, ms | End, ms | Peak, MB |\n|---|---:|---:|---:|\n";
    for (name, title) in STARTS {
        let value = |what: &str| show(format!("start.{name}.{what}"), 2);
        writeln!(out, "| {title} | {} | {} | {} |", value("answer"), value("end"), value("peak_mb")).unwrap();
    }
    out
}
