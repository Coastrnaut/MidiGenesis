# Equivalence log: `mg_evidence freeze check|write|result-p` (MG-914)

Research equivalence-checklist section 1 (D/S/P inputs only). The Python the commands replace,
scripts/experiments/freeze.py, is unchanged in this branch. The oracle is freeze.py itself: tests/evidence/freeze/freeze.cmake
runs it (`python -I scripts/experiments/freeze.py --check|--write --root <copy>`) and `freeze.result_p_problems` (through a
seven-line helper the script writes into its work folder) on its own copy of every planted root. On 2026-12-07, with
Python 3.12.10, `-DMODE=live -DUPDATE=ON` pinned the records into tests/evidence/freeze/expected/ (39 files).
evidence.r7_freeze compares against those pins without Python. governance.r7_freeze_parity runs freeze.py live (41 cases)
whenever Python is found, so a later freeze.py change cannot leave the pins stale unnoticed.

A record is the exit code and stdout with CRLF turned into LF (Python's print on Windows writes CRLF). For write it
also holds the sha256 of frozen.json and multiplicity_registry.json afterwards, or `unchanged` when the file kept its
planted bytes. Planted frozen.json files come from CMake's JSON writer, so their absolute hash is not pinned.

## Inputs by class

| class | inputs | used for |
|---|---|---|
| S | tests/evidence/freeze/fixture/: a two-entry synthetic experiments file (E01 check census, E02 contrast in family C02-R1 with a margin behind an em dash and a non-ASCII support rule), its claim-table rules, and the frozen.json and multiplicity registry freeze.py wrote for it | every case |
| P | planted edits of fixture copies: changed byte, removed entry, entry without an Index row, rules edit, rules removed, registry edit, registry removed, deviation entry naming the regenerated hash, deviation entry not naming it, registry record removed, frozen.json removed; for write: fresh root, Index mismatch, changed hash with a matching Index, rules change, registry change without deviation, registry change with deviation, hand-edited row and family member with a new entry | check (12), write (9) |
| S | tests/evidence/freeze/new/*.md: synthetic E03 entries (adequate n 24, underpowered n 8, precision-only, family none, family not a Cxx-Rn id, family not among moves, family on a check entry, two p-values in the predicate, null branch without margin, `MARGIN` after six two-byte characters, `margin 0` before `margin: 0.3`, null branch `N/A`) | write (12) |
| P | tests/evidence/freeze/results/*.json: result objects (registered keys, unkeyed entry, two primary p, secondary without id, adjusted keys, a `catalog:` arm, nested p words) | result-p (6) |
| D | the repository's own experiments file, frozen.json, registry and rules: `freeze check` read-only, `freeze write` on a copy of the four files | live only (2) |

None of these is out/r6-holdout, its backup or a registered entry run; no entry is run and no provider is called.

## Verdicts

| case group | result |
|---|---|
| check: problem text, order (ids by number, rules, registry), exit 0/7 | equal (12/12) |
| write: messages, single refusal line, exit, frozen.json and registry bytes | equal (21/21), add-only refusals leave both files unchanged |
| new-entry refusals: family x4, two p-values, margin, power via MG-903's C++ entry sizing | equal (power message `power 0.152 < 0.8 at n = 8 ...` byte-identical) |
| result_p_problems: paths, texts, primary count, secondary id | equal (6/6) |
| repository check (read-only) and repository copy write | equal (live) |
| `--json` envelope result (schema mg.evidence.freeze/1, outcome, problems), missing root, unreadable experiments file (exit 3) | checked in freeze.cmake |

## Known differences

- Problem order from result_p_problems follows key order (mg::Json maps). Python follows insertion order. The results
  the pipeline writes are dumped with sort_keys, so read-back order is the same; the planted results are key-sorted
  (research D3).
- An unreadable experiments file exits 3 and an invalid frozen.json or registry exits 5 with a message. freeze.py stops
  with a traceback (exit 1) in both cases.
- Regular-expression classes are ASCII. Python's `\w`, `\d` and `\s` also match non-ASCII letters, digits and spaces
  (for example a configuration word next to an accented letter). The margin scan counts code points, as Python does
  (the `MARGIN` case above). No such text is in the experiments file.
- Pending chore C30(a): slot-5 narrows freeze.py's CATALOG_ARM exemption (freeze.py:62, 260) to dict values, and only
  in the entry that registers catalog arms (E15). C30 was not on main when this branch last merged main, so this port
  keeps today's rule: any key matching `^catalog:[a-z][a-z0-9 -]*$` is exempt anywhere. Once C30 lands, port the narrowed
  rule in freeze.cpp resultPProblems (one condition). Add its two planted refusals (a numeric value directly under a
  catalog key; a catalog key in another entry) to tests/evidence/freeze/results/ and re-pin with `-DMODE=live -DUPDATE=ON`.
  governance.r7_freeze_parity fails until both sides agree.

## Path-map row proposals

| old path | new command | commit | tests |
|---|---|---|---|
| scripts/experiments/freeze.py --check | `mg_evidence freeze check` | (this branch) | evidence.r7_freeze, governance.r7_freeze_parity |
| scripts/experiments/freeze.py --write | `mg_evidence freeze write` | (this branch) | evidence.r7_freeze, governance.r7_freeze_parity |
| freeze.result_p_problems (used by run_experiment.validate) | `mg_evidence freeze result-p`, library resultPProblems (MG-915 result check) | (this branch) | evidence.r7_freeze |
