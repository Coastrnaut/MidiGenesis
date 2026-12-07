# Contract: `mg_repo_check track-b-runbook [--root DIR] [--runbook REL]`

- Default runbook: docs/lab/engineering/rounds/round7/track-b-runbook.md.
- Requirements: a relative link to reproduction-rules.md that resolves; every relative link on the page resolves;
  phrases (case-insensitive): `run of record is windows only`, `any patch invalidates`, `after the windows run of
  record`, `mg_evidence bundle compare`, `equiv compare`, `midigenesis-out`, `library_unspecified`.
- Exit 0, line `track b runbook: OK requirements=<n>`; exit 1 one DEFECT per unmet requirement; exit 2 unreadable page.
- `--self-test`: planted runbooks without the link, without the Windows-only statement, and with a broken link are
  refused; the complete planted runbook passes.
- CTest `docs.r7_track_b_runbook` (labels docs, timeout 300, judged by exit code): check plus self-test; prints
  `r7_track_b_runbook: OK ...`.
