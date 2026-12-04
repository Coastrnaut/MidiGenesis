# Contract: mg_ledger commands added by MG-838

All commands: `mg_ledger [--root DIR] <command> ...`; environment `MG_LEDGER_PATH`, `MG_PLAN_PATH`, `MG_ID_MAP_PATH`
as in ledger.py, plus `MG_LEDGER_NOW` (test clock). stdout, exit code and written ledger bytes equal ledger.py's.
Exit codes: 0 done / clean; 1 refused, findings, or an error where ledger.py raises (nothing further on stdout, reason
on stderr); 2 usage error (and `lint`'s unreadable input, `extend`'s unsupported round). No new exit codes or
diagnostic codes are introduced: the lint finding codes and every message are ledger.py's own.

| Command | stdout on success | Writes |
|---|---|---|
| `record ID MANIFEST [--tests REGEX] [--replace]` | `recorded N checks for ID` | ledger |
| `set ID STATE [--blocker T] [--next T] [--divergence T] [--note T] [--reopen-owner R]` | `ID: OLD -> NEW`; refusals `REFUSED <msg>` | ledger unless refused |
| `wording ID --note TEXT` | `ID: wording note recorded for spec.md/plan.md at gated revision <rev10>`; refusals `REFUSED ID: ...` | ledger unless refused |
| `lint [--before FILE \| --base REV] [--from N] [--no-frozen]` | `CODE ID PATH (DETAIL)` lines, then `ledger lint: OK\|FAIL (n finding(s))` | nothing |
| `extend --round N [--dry-run] [--baseline-rev REV] [--manifest P] [--write-manifest \| --check-manifest]` | as ledger.py (`manifest up to date (n records)`, `wrote P (n records)`, `extended round N: ...`, `REFUSED ...`) | ledger, or the manifest with `--write-manifest` |
