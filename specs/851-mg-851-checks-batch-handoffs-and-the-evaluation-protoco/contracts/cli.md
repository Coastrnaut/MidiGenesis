# CLI contract: mg_repo_check subcommands of MG-851

Exit codes for all: 0 pass, 1 defects (or a failed self-test case), 2 missing or unreadable input.

## handoff
`mg_repo_check handoff [--root DIR] [--ledger PATH] [--self-test] [--plant DIR]`
- Output: `info: ...` lines, then `ERROR H<n> ...` lines; `handoff: N violation(s)` (exit 1) or `handoff: OK (open work and
  owner actions complete against the ledger, limitations cite evidence, checkpoint current; N item(s) passed since)`.
- Missing handoff or ledger: `handoff: missing input <path>` (exit 2).
- `--self-test`: `handoff selftest: all N defects detected` (exit 0) or `handoff selftest: K of N defects missed:`.

## round5-handoff
`mg_repo_check round5-handoff [--root DIR] [--ledger PATH] [--self-test] [--plant DIR]`
- Output: `info: ...`, `ERROR R5H<n> ...`; `round5 handoff: N violation(s)` or `round5 handoff: OK (IDs: n; <status>: n...)`
  or `round5 handoff: OK (not checked: the ledger does not declare Round 5)`.
- Missing/unreadable ledger: `round5 handoff: missing input ...` (exit 2).
- `--self-test`: `round5 handoff selftest: all 18 defects detected`.

## evaluation-protocol
`mg_repo_check evaluation-protocol [--root DIR] [--self-test] [--plant DIR]`
- Output: `ERROR <file>: ...` lines and `FAIL: N defect(s)` (exit 1) or `evaluation protocol: OK (W walkthroughs, R records,
  A accessibility checks)`.
- Unreadable protocol/register: `ERROR cannot read inputs: ...` (exit 2).
- `--self-test`: `evaluation protocol selftest: all 25 defects detected`.

## --plant DIR (all three)
Writes each planted root to DIR/<case>/ and prints `<sub>: N planted cases written`.
