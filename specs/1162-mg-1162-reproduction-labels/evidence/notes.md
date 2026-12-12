# MG-1162 implementation notes

- Exit codes follow the MG-1023 table (lead decision in the brief): 0 written, 7 refused, 2 usage, 3 write error. The
  contract table and research.md were changed from the earlier "exit 1" before the gate.
- Paths in `macos_build_log.path` and `macos_host_record.path` are read relative to the leg input's folder (or
  absolute).
- Besides the FR-019 holdout rule (`refusedPath`), `--out` is refused under a folder named `bin-root` or
  `freeze-mg769` or one holding `summary.json` or `journal.jsonl` (a run of record).
- `same-commit` is accepted as a claim only for an unpatched leg; any other claim must equal the derived origin.
- Fail-first: the planted legs and the driver were written before the expected records existed; the expected records
  were then produced with BLESS=ON and each one reviewed against the rules (origin, outcome, patch status, counts,
  conflict). A run against a binary without the command was not captured.
- T013 (for research, through the lead): field names are those of docs/cli/schema/evidence-reproduce-leg.schema.json;
  one written record of the planted W leg is tests/evidence/reproduce_labels/expected/w-same-host.json (`@SHA@` stands
  for the leg's source commit).
- T013 done 2026-12-12 (slot-6 group branch feat/mg-896-1196-1162): the handoff for research (RP-222 receipts) went to the
  lead in the slot report, for relay without editing research files: field names = the properties of
  docs/cli/schema/evidence-reproduce-leg.schema.json; origin_label one of same-host, WSL host and toolchain change,
  independent (verified), same-team cross-platform (independence not verified), patched, not_run; outcome_label one of
  exact, tolerance, failed, unavailable; one written record =
  tests/evidence/reproduce_labels/expected/w-same-host.json (`@SHA@` is the leg's source commit).
