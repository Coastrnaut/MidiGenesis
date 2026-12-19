# Research: MG-3742

- Decision: the five codes `chart.control.outside`, `chart.control.ramp_past_end`, `chart.velocity.not_carried`,
  `chart.velocity.rest_only`, `chart.mark.short_ignored` are "unplayed authored controls".
  Rationale: these are the MG-3620 reader diagnostics that describe an authored mark the MIDI does not carry
  (chart_check.h). Music's finding F#9 lists exactly these (control.outside, velocity.not_carried, short_ignored,
  velocity.rest_only). Alternatives: count every warning (rejected: unused patterns are not unplayed controls);
  include `chart.directive.no_effect` (rejected: a preview setting, and MG-3747 now writes SOUND programs).
- Decision: refuse before writing under `--strict-warnings` (exit 5). Rationale: exit 5 is the CLI's "refused by a rule"
  code; writing nothing keeps a batch from mixing good and refused files. Alternative: write and exit non-zero
  (rejected: a half-done batch leaves files that look delivered).
- Decision: the summary goes to standard output, one line. Rationale: standard error keeps the diagnostics; scripts read
  one stable line. `--reader-check` keeps its JSON-only standard output.
- Decision: `chart lint` is a subcommand of the existing `chart` command. Rationale: no new top-level command; same
  option table (`--dialect`, `--json`).
