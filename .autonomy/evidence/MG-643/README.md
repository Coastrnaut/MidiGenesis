# MG-643 Round 5 integration and reconciliation - agent evidence

Prepared by a worktree agent on 2026-12-03 (base `679a2d61`, main). Documentation and governance tooling only: no C++
change, no native build (a CMake configure was run in the worktree only to register and run the new CTests). The agent
recorded nothing in the ledger; the lead owns every ledger write, the gate and the records.

## What was built

- `scripts/final_reconcile.py`: Round 5 summary (`round5` key, `## Round 5 summary` section, console line, owner next
  actions) built with the same helper as the Round 4 summary; `ROUND5_OWNER_CHECKS` REAL-SONG-R5 (MG-642),
  BLIND-LISTENING-R5 and PROMPT-AB-R5 (no ledger sub-gate, always owner-pending). R13 now attributes an owner-check
  finding to its own round's result only. Round 1..4 output unchanged (regression suites below).
- `scripts/round5_handoff_check.py`: rules R5H1..R5H8 (contract in
  `specs/643-mg-643-round-5-integration-and-reconciliation/contracts/round5-handoff-check.md`), 18-defect self-test.
- `docs/lab/engineering/rounds/round5/handoff.md`: per-feature status for MG-612..MG-643 as of `679a2d61` (24 merged and awaiting records,
  MG-621 held, 7 pending merge, MG-643 in progress), owner holds, follow-ups, resume, one-shot prompt.
- `tests/round5_handoff.cmake` (+ one include in `tests/CMakeLists.txt`): `docs.round5_handoff`,
  `docs.round5_handoff_negative`, `governance.final_reconcile_round5_negative`.
- `tests/scripts/test_final_reconcile_round5.py`: 11 cases on synthetic 643-ID repositories.

## Logs

| Log | What |
|---|---|
| `red-final-reconcile-round5.log` | new unit tests before the Round 5 summary existed: 6 failures, 2 errors, 3 pass (exit 1) |
| `green-final-reconcile-round5.log` | same tests after implementation: 11/11 OK |
| `red-handoff-check.log` | checker with `check()` stubbed: self-test 20 failures (exit 1) |
| `green-handoff-check.log` | live handoff OK (32 IDs) and self-test 18/18 defects detected |
| `regression-final-reconcile.log` | Round 4, Round 3, MG-301, release readiness and Round 5 ledger-extend suites: all OK |
| `regression-governance.log` | handoff_check (+ self-test 28/28), final_reconcile verify (incomplete, 0 errors), round5 migration OK, release readiness integrity OK |
| `ctest-governance-docs.log` | `ctest --preset windows-msvc-release -j 8 -R "^(governance/docs)\."` in the worktree after a configure only (no build): 105/110 pass including the 3 new tests; the 5 failures (`governance.workspace_fault_oracle`, `workspace_sqlite_oracle`, `workspace_envelope_oracle`, `docs.check`, `docs.check_negative`) need built binaries (FileNotFoundError / "tool not found: ...midigenesis.exe"), not run here by the no-native-build rule; the lead gate runs them |

## Close-out update (2026-12-04, base `67d3a1d2`)

The owner froze the Round 5 scope on 2026-12-04: MG-643 closes on what is merged. At base `67d3a1d2` the ledger
records MG-612..MG-642 as pass (31 of 32); MG-643 is the only open Round 5 record. This update:

- brought `docs/lab/engineering/rounds/round5/handoff.md` current (status revision `67d3a1d2`, 31 of 32 pass, the owner
  holds table repaired: MG-642 done under the 91.711733 USD cap, MG-621 hold released, MG-609 owner sub-gate pending,
  REAL-SONG-R5 derived passed, BLIND-LISTENING-R5 and PROMPT-AB-R5 owner-pending; current gate steps in the one-shot
  prompt);
- moved the spec artifacts' paths to `docs/lab/engineering/` and updated the spec facts (31 of 32 pass, frozen scope);
- ticked both checklists after review;
- after merging main (no new commits; base `67d3a1d2`) and re-running `cmake --preset windows-msvc` (the slot's
  configuration predated a new core source file from main), built Release and ran the full Release ctest
  (`-j 8`, below-normal): 1178/1178 passed (`closeout-ctest-release.log`);
- proved with a scratch ledger copy (MG-643 set to pass with a gate-shaped record, live ledger untouched) that
  `final_reconcile.py` then reports `result: complete` with 0 errors and the Round 5 summary `complete` (32 of 32),
  and that `round5_handoff_check.py --ledger <copy>` stays OK with one info line for the MG-643 row until it says
  `pass` (`closeout-scratch-complete.log`).

## What the lead does at record time (exact commands)

On clean main with this branch merged:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-643 -Steps "configure,build-debug,build-release,test-release,core-configure,core-build-release,core-test-release"
python scripts/ledger.py record MG-643 .autonomy/evidence/MG-643/<RunId>/manifest.json
python scripts/ledger.py set MG-643 pass
python scripts/ledger.py validate
python -I scripts/feature_evidence.py
python scripts/ledger.py owner-review --write
python -I scripts/final_reconcile.py verify            # expect: final reconciliation: complete
python -I scripts/final_reconcile.py write
python -I scripts/release_readiness.py write           # expect: no-go; release: HOLD (OD-4) (owner sub-gates pending)
python -I scripts/final_reconcile.py check
```

Then change the MG-643 row of `docs/lab/engineering/rounds/round5/handoff.md` from `in progress` to `pass` (summary:
recorded on the final batch gate RunId), run `python -I scripts/round5_handoff_check.py` (no info line left), write a
Round 5 checkpoint under `.autonomy/checkpoints/` linking the handoff with `git pull --ff-only origin main`, commit and
push. No tag, release or publication (OD-4).

## Limitations

- The handoff statuses are a snapshot of `67d3a1d2` (31 of 32 pass); the MG-643 row says `in progress` until the lead
  records it. The first version (base `679a2d61`) had no Round 5 record and no `pass` row.
- The committed `docs/lab/engineering/release/final-reconciliation.md` is not regenerated here (lead step after the records);
  `final_reconcile.py check` reports it STALE (exit 0; it was already stale against the pending Round 5 records) until
  the lead runs `write`.
- Checker run time measured on this host: well under 10 s (see `green-handoff-check.log`); the host was shared with
  other agents' builds.
