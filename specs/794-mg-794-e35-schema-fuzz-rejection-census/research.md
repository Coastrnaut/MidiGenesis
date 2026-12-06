# Research: E35

- Decision: one `studio toolsafety fuzz --tools all --per-tool 200 --seed 20261203` call. Rationale: the MG-698 command
  is the shipped fuzzer for both paths with the independent oracle; one in-process call is deterministic for a seed.
  Alternative: one call per tool (98 processes; a crash would be localised, but the generator stream per tool is the
  same either way); rejected for run time, kept as a possible follow-up if a crash occurs.
- Decision: the audited census from `studio toolsafety audit` (`mg.toolsafety.census`, 95 tools). Rationale: R6-113 is
  the entry's N. The fuzz report has 98 schema entries per path (second schemas `#2`, in-app `song_*` spellings).
- Decision: Wilson 95% via stats.wilson (validated parity with the C++ helpers); rule of three 3/n at zero.
- Decision: typed-error coverage and MG-199 baseline `not_estimable`. Rationale: the report has no error-code field and
  the 48 MG-199 cases run inside the core test binary; inventing them would be fabrication.
- Probe (main build, 2026-12-06, `--per-tool 3`): exit 0, 390 inputs, 0 false passes, 0 false rejects, outcome pass,
  776 tool x class x path combinations with nothing generated (classes not applicable to a schema at that budget).
