# Research: MG-1124

## R1 Registration identity after the fold
- Decision: keep the historical paths as the registration identity; resolve absent paths through locator rows.
- Rationale: frozen records (`scripts/experiments/frozen.json`) name the historical path and must stay byte-unchanged.
- Alternatives: `mg_ledger repath` to new paths (rejected: would need frozen.json edits, which the owner forbids).

## R2 Test copies
- Decision: `.frozen` suffix fixture copies.
- Rationale: counting rule v1 counts any tracked `.md`/`.txt`; tests must run without git history.
- Alternatives: git reads in tests (rejected: shallow local trees); `.md` copies (rejected: count).

## R3 freeze.py parity
- Decision: freeze.py resolves an absent rules path through the locator row with a few lines of plain parsing.
- Rationale: `governance.r7_freeze_parity` compares freeze.py with `mg_evidence freeze`; both must behave the same.
