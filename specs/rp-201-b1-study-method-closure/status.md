# Status: RP-201 B1 closure

Date: 2026-12-10 (EST). Doc-only; not committed by the feature agent (the research lead commits).

## Done
- ST re-run (item 2): `docs/lab/research-review-audit/rp-201/st_dstar_exact.py`, `st_dstar_exact_output.txt`,
  `st-dstar-rerun.md`. Lemma 120/120; G1 bound PASS (0.04451); literal 0.005 per scenario 117/120 (FAIL as written,
  b103 MC error) -> item 2 OPEN, handoff to RP-190.
- Closure table `docs/lab/research-review-audit/rp-201/b1-closure.md`: 0 of 5 closed.
- Handoffs: `handoff-engineering.md` (MG-1152, MG-1147), `handoff-rp190.md` (literal).

## Quickstart results (T015)
1. Script ran with `python -I` (about 3 s); 120 row lines; all summary labels present.
2. self-check: 8.2e-14 and 2.2e-13 (<= 1e-9).
3. lemma holds 120/120.
4. Report verdict lines equal the summary numbers (117/120, 0.04451, 120/120).
5. Imports: hashlib, math, os only (hashlib for the input hash, os for the path); b103/b98/b113 names appear only as
   the data-file path and in the docstring's independence statement.
6. sha256 of the output equals the item-2 value in b1-closure.md (ef395dc7...e51).
7. b1-closure.md: 5 rows, 0 CLOSED.
- FR-009: inputs read were b103 output/code (code read only to confirm the model and loops, not copied), b113 §4-5,
  design v6.5, steer.md at 844e3741f, b136, b147, the ledger entry and alloc-research.md; no cells file, MidiGenesis-out,
  rulings file, RC1 result or holdout path. SC-005: new files only under docs/lab/research-review-audit/rp-201/ and
  this spec folder.

## Blocked
T007 (RT review of the re-run), T009 (MG-1152 + price receipt + RT), T010 (MG-1147 + RT), T011 (RP-190 H1 lock after
RP-196), T012 (RP-191 record + F0b-4 timestamp).
