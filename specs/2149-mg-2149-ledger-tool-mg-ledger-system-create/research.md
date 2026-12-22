# Research: MG-2149

- Decision: extend `research-records --part ledger`. Rationale: one reader of the research ledger. Alternative: an
  mg_ledger subcommand (rejected: mg_ledger owns the engineering ledger; two readers would drift).
- Decision: prose-only evidence passes. Rationale: 29 of 526 texts by the plan's word rule are prose only (measured
  2026-12-21 on main's copy); research owns them. Alternative: fail them (rejected: the research file would fail at once).
- Decision: CTest runs only the planted cases. Rationale: Phase 2 D3 removed the tests that read research files from
  ordinary CI; synthetic ledgers keep the check proven without depending on research's edits.
- Measured on the current research ledger with the plan's rules: 526 entries, 497 with a pointer (798 paths, 49
  commits), 29 text only, 0 malformed pointers.
