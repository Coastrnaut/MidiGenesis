# Contract: fallback notice wording (MG-1696 AC-1)

`shell::fallbackNoticeLines(report)` returns one line per `report.fallbacks` entry, in order:

- played: `Section <section>, track <track>: <requested> was asked for, <used> played instead.`
- silent: `Section <section>, track <track>: <requested> was asked for; no engine could write it, so it is left silent.`

Empty report -> empty list.

Window, after a compose job ends `done`:
- `MainWindow::fallbackNotices()` returns the lines (empty when none).
- each line is posted as one notice; the status line reads `Compose done ... - <N> section(s) fell back to another
  engine (see notices)` when N > 0; unchanged otherwise.
- failed or cancelled job: lines cleared, nothing posted.

ProofEPanel offline Write: the result text contains each line after the brief mismatch lines.
