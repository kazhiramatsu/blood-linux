//! Draws the README's charts as SVG, one file for light and one for dark backgrounds.

use crate::{
    history::Row,
    kpi::ratio,
    measure::{Results, STARTS, WORKLOADS},
};
use std::fmt::Write;

pub struct Theme {
    pub name: &'static str,
    surface: &'static str,
    ink: &'static str,
    quiet: &'static str,
    grid: &'static str,
    series: [&'static str; 3],
}

pub const THEMES: [Theme; 2] = [
    Theme { name: "light", surface: "#ffffff", ink: "#191919", quiet: "#666666", grid: "#e4e4e4", series: ["#257de0", "#f47230", "#00b894"] },
    Theme { name: "dark", surface: "#191919", ink: "#efefef", quiet: "#9c9c9c", grid: "#333333", series: ["#338ced", "#e76624", "#00a888"] },
];

const WIDTH: f64 = 780.0;

struct Svg(String);

impl Svg {
    fn new(theme: &Theme, height: f64, title: &str, subtitle: &str) -> Self {
        let mut svg = Svg(format!(
            "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 {WIDTH} {height}\" width=\"{WIDTH}\" height=\"{height}\" role=\"img\" aria-label=\"{title}\" font-family=\"system-ui, sans-serif\">\n<rect width=\"100%\" height=\"100%\" fill=\"{}\"/>\n",
            theme.surface
        ));
        svg.text(16.0, 26.0, 15, theme.ink, "start", title);
        svg.text(16.0, 45.0, 12, theme.quiet, "start", subtitle);
        svg
    }

    fn text(&mut self, x: f64, y: f64, size: u32, color: &str, anchor: &str, text: &str) {
        let weight = if size > 14 { " font-weight=\"600\"" } else { "" };
        writeln!(self.0, "<text x=\"{x:.1}\" y=\"{y:.1}\" font-size=\"{size}\" fill=\"{color}\" text-anchor=\"{anchor}\"{weight}>{text}</text>").unwrap();
    }

    fn line(&mut self, from: (f64, f64), to: (f64, f64), color: &str, style: &str) {
        writeln!(self.0, "<line x1=\"{:.1}\" y1=\"{:.1}\" x2=\"{:.1}\" y2=\"{:.1}\" stroke=\"{color}\" {style}/>", from.0, from.1, to.0, to.1).unwrap();
    }

    fn finish(mut self) -> String {
        self.0 += "</svg>\n";
        self.0
    }
}

const REFERENCE: &str = "stroke-width=\"1.5\" stroke-dasharray=\"6 4\"";

/// A bar that starts at `x`, with a rounded end.
fn bar(svg: &mut Svg, (x, y): (f64, f64), width: f64, color: &str, title: &str) {
    let w = width.max(4.0);
    writeln!(svg.0, "<path d=\"M{x:.1} {y:.1}h{:.1}a4 4 0 0 1 4 4v8a4 4 0 0 1 -4 4h{:.1}z\" fill=\"{color}\"><title>{title}</title></path>", w - 4.0, 4.0 - w)
        .unwrap();
}

/// Every workload in the latest commit, relative to unkernel, with marks for go-linux.
pub fn speed(theme: &Theme, results: &Results) -> Option<String> {
    let value = |tool: &str, workload: &str, what: &str| ratio(results, "run", (tool, "unkernel"), workload, what);
    let panels = [("Run time", "ms"), ("Peak memory", "peak_mb")];
    value("blood", WORKLOADS[0], "ms")?;
    let (top, row, left) = (84.0, 26.0, 76.0);
    let end = top + row * WORKLOADS.len() as f64;
    let subtitle = "Same kernel, same programs, one processor. Only unkernel translates the guest's code. Vertical marks: go-linux.";
    let mut svg = Svg::new(theme, end + 20.0, "blood-linux compared with unkernel (unkernel = 1.00, shorter is better)", subtitle);
    let width = (WIDTH - left - 16.0) / panels.len() as f64;
    let most = panels.iter().flat_map(|p| WORKLOADS.iter().flat_map(|w| [value("blood", w, p.1), value("golinux", w, p.1)])).flatten().fold(1.0, f64::max);
    for (i, workload) in WORKLOADS.iter().enumerate() {
        svg.text(left - 10.0, top + row * i as f64 + 15.0, 12, theme.ink, "end", workload);
    }
    for (p, (title, what)) in panels.iter().enumerate() {
        let x = left + width * p as f64;
        let scale = (width - 72.0) / most;
        svg.text(x, top - 14.0, 12, theme.quiet, "start", title);
        svg.line((x, top), (x, end), theme.grid, "stroke-width=\"1\"");
        svg.line((x + scale, top - 6.0), (x + scale, end), theme.quiet, REFERENCE);
        for (i, workload) in WORKLOADS.iter().enumerate() {
            let Some(blood) = value("blood", workload, what) else { continue };
            let y = top + row * i as f64 + 3.0;
            bar(&mut svg, (x, y), blood * scale, theme.series[0], &format!("{workload} {title}: {blood:.2}"));
            svg.text(x + width - 24.0, y + 12.0, 12, theme.ink, "end", &format!("{blood:.2}"));
            if let Some(other) = value("golinux", workload, what) {
                let at = x + other * scale;
                svg.line((at, y - 2.0), (at, y + 18.0), theme.surface, "stroke-width=\"6\"");
                svg.line((at, y - 2.0), (at, y + 18.0), theme.ink, "stroke-width=\"2.5\"");
            }
        }
    }
    Some(svg.finish())
}

/// How long it takes until a shell answers.
pub fn start(theme: &Theme, results: &Results) -> Option<String> {
    let rows: Vec<(&str, &str, f64)> =
        STARTS.iter().filter(|s| s.0 != "true").filter_map(|s| Some((s.0, s.1, *results.get(&format!("start.{}.answer", s.0))?))).collect();
    if rows.is_empty() {
        return None;
    }
    let (top, row, left) = (66.0, 26.0, 330.0);
    let subtitle = "Median time from starting the program until its shell has answered, in milliseconds.";
    let mut svg = Svg::new(theme, top + row * rows.len() as f64 + 16.0, "Starting a machine (shorter is better)", subtitle);
    let scale = (WIDTH - left - 90.0) / rows.iter().fold(0f64, |a, r| a.max(r.2));
    svg.line((left, top), (left, top + row * rows.len() as f64), theme.grid, "stroke-width=\"1\"");
    for (i, (name, title, ms)) in rows.iter().enumerate() {
        let y = top + row * i as f64 + 3.0;
        svg.text(left - 10.0, y + 12.0, 12, theme.ink, "end", title.split(':').next().unwrap_or(title));
        let ours = ["snapshot", "blood"].contains(name);
        bar(&mut svg, (left, y), ms * scale, if ours { theme.series[0] } else { theme.quiet }, &format!("{title}: {ms:.2} ms"));
        svg.text(left + (ms * scale).max(4.0) + 8.0, y + 12.0, 12, theme.ink, "start", &if *ms < 100.0 { format!("{ms:.1}") } else { format!("{ms:.0}") });
    }
    Some(svg.finish())
}

/// One part of the progress chart.
struct Panel {
    title: &'static str,
    /// The unit behind the numbers.
    unit: &'static str,
    series: [(&'static str, &'static str); 2],
    /// A value to compare with.
    reference: Option<(&'static str, f64)>,
}

/// The averages and the starting times from the first commit to the latest one.
pub fn progress(theme: &Theme, rows: &[Row]) -> String {
    let subtitle = match rows {
        [] => "No measurements yet".into(),
        [one] => format!("First commit {} ({})", one.commit, one.date),
        [first, .., last] => {
            format!("From the first commit {} ({}) to the latest {} ({}), {} measurements", first.commit, first.date, last.commit, last.date, rows.len())
        }
    };
    let mut svg = Svg::new(theme, 310.0, "Progress by commit (lower is better)", &subtitle);
    let panels = [
        Panel {
            title: "Compared with unkernel, mean",
            unit: "",
            series: [("Run time", "time.mean"), ("Peak memory", "memory.mean")],
            reference: Some(("unkernel 1.00", 1.0)),
        },
        Panel { title: "Until a shell answers, ms", unit: " ms", series: [("Boot", "boot.ms"), ("Snapshot", "start.ms")], reference: None },
    ];
    for (panel, left) in panels.iter().zip([48.0, 430.0]) {
        draw(&mut svg, theme, rows, panel, left);
    }
    svg.finish()
}

fn draw(svg: &mut Svg, theme: &Theme, rows: &[Row], panel: &Panel, left: f64) {
    let (right, top, bottom) = (left + 216.0, 86.0, 262.0);
    svg.text(left, 70.0, 12, theme.quiet, "start", panel.title);
    let values = rows.iter().flat_map(|r| panel.series.iter().filter_map(|s| r.get(s.1)));
    let most = values.chain(panel.reference.map(|r| r.1)).fold(0.0, f64::max).max(1e-3) * 1.05;
    // Steps of 1, 2 or 5 times a power of ten, about five of them.
    let power = 10f64.powf((most / 5.0).log10().floor());
    let step = [1.0, 2.0, 5.0, 10.0].into_iter().map(|s| s * power).find(|s| most / s <= 5.0).unwrap_or(10.0 * power);
    let ticks = (most / step).ceil() as u32;
    let digits = if step < 0.1 { 2 } else { usize::from(step < 1.0) };
    let y = |v: f64| bottom - (bottom - top) * v / (f64::from(ticks) * step);
    let x = |i: usize| if rows.len() < 2 { (left + right) / 2.0 } else { left + 10.0 + (right - left - 20.0) * i as f64 / (rows.len() - 1) as f64 };
    for tick in 0..=ticks {
        let v = f64::from(tick) * step;
        svg.text(left - 8.0, y(v) + 4.0, 11, theme.quiet, "end", &format!("{v:.digits$}"));
        svg.line((left, y(v)), (right, y(v)), theme.grid, "stroke-width=\"1\"");
    }
    if let Some((name, v)) = panel.reference {
        svg.line((left, y(v)), (right, y(v)), theme.quiet, REFERENCE);
        svg.text(right, y(v) - 6.0, 11, theme.quiet, "end", name);
    }
    // Labels under a readable number of commits, always with the first and the latest.
    let every = rows.len().div_ceil(4).max(1);
    for (i, row) in rows.iter().enumerate().filter(|(i, _)| *i == rows.len() - 1 || (i % every == 0 && i + every < rows.len())) {
        svg.text(x(i), bottom + 18.0, 11, theme.quiet, "middle", &row.commit);
        svg.text(x(i), bottom + 32.0, 11, theme.quiet, "middle", row.date.get(5..10).unwrap_or(""));
    }
    let mut labels = vec![];
    for ((name, id), color) in panel.series.iter().zip(theme.series) {
        let points: Vec<(f64, f64, f64)> = rows.iter().enumerate().filter_map(|(i, r)| r.get(id).map(|v| (x(i), y(v), v))).collect();
        let Some(&last) = points.last() else { continue };
        if points.len() > 1 {
            let path: Vec<String> = points.iter().map(|p| format!("{:.1},{:.1}", p.0, p.1)).collect();
            let style = "fill=\"none\" stroke-width=\"2\" stroke-linejoin=\"round\" stroke-linecap=\"round\"";
            writeln!(svg.0, "<polyline points=\"{}\" stroke=\"{color}\" {style}/>", path.join(" ")).unwrap();
        }
        let shown = if last.2 < 10.0 { format!("{:.2}{}", last.2, panel.unit) } else { format!("{:.0}{}", last.2, panel.unit) };
        writeln!(
            svg.0,
            "<circle cx=\"{:.1}\" cy=\"{:.1}\" r=\"4.5\" fill=\"{color}\" stroke=\"{}\" stroke-width=\"2\"><title>{name}: {shown}</title></circle>",
            last.0, last.1, theme.surface
        )
        .unwrap();
        labels.push((last, format!("{name} {shown}"), color));
    }
    // Names at the line ends, kept apart and tied to their line when they had to move.
    labels.sort_by(|a, b| a.0.1.total_cmp(&b.0.1));
    let mut lowest = top;
    for ((px, py, _), text, color) in labels {
        let at = py.max(lowest).min(bottom);
        lowest = at + 18.0;
        svg.line((px + 7.0, py), (right + 10.0, at), color, "stroke-width=\"1\"");
        svg.text(right + 14.0, at + 4.0, 12, theme.ink, "start", &text);
    }
}
