# Implementation Plan: Round 5 integration and reconciliation (MG-643)

**Branch**: `643-mg-643-round-5-integration-and-reconciliation` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/643-mg-643-round-5-integration-and-reconciliation/spec.md`

## Summary

Close Round 5 (MG-612..MG-643) the way MG-610 closed Round 4: a Round 5 handoff (`docs/lab/engineering/rounds/round5/handoff.md`), a Round 5
summary with owner hands-on checks in the final reconciliation (`scripts/final_reconcile.py`), and a new offline
checker (`scripts/round5_handoff_check.py`) that refuses pass claims the ledger does not hold. Ledger writes, the
batch gate, the MG-642 real run and every record stay with the lead; this feature ends with the exact lead commands.

## Technical Context

**Language/Version**: Python 3 standard library (governance tools); Markdown documents; CMake test registration only
**Primary Dependencies**: existing `scripts/final_reconcile.py`, `scripts/ledger.py` (`REAL_GATES`),
`scripts/quality_gate.py` (`ATTRIBUTION`), `tests/scripts/test_final_reconcile_round4.py` fixtures
**Storage**: read-only `.autonomy/ledger.json`; the reconciliation writes only its own report files on `write`
**Testing**: `unittest` on synthetic temporary git repositories (643 IDs); checker `--self-test` mutations; CTest
`docs.round5_handoff`, `docs.round5_handoff_negative`, `governance.final_reconcile_round5_negative`
**Target Platform**: Windows x64 developer host and the hosted CI runner (Python 3)
**Project Type**: governance tooling and documentation (no product code)
**Performance Goals**: checker under 10 s on the live tree
**Constraints**: offline; never edits the ledger, never tags; no attribution text; no user-profile paths or e-mail
addresses; Round 1..4 reconciliation output unchanged
**Scale/Scope**: 32 Round 5 IDs; 643 cumulative IDs

## Constitution Check

| Principle | Status |
|---|---|
| I. Native Windows toolchain | Pass: no toolchain change; CTest registration in a new `tests/round5_handoff.cmake`. |
| II. Local-first, offline core | Pass: tools are offline and read-only; no core change. |
| V. Test-first, evidence-backed | Pass: red-phase log of the new unit tests and checker self-test before implementation, stored in `.autonomy/evidence/MG-643/`. |
| VI. Honest quality, no unsupported claims | Pass: the checker forbids pass claims the ledger lacks; the handoff makes no musical-quality claim; MG-642 results are not invented. |
| VII. Provenance, privacy | Pass: no secrets, no profile paths, no e-mail addresses; checker enforces it. |
| Workflow gates | Divergence (resolved): MG-643 was prepared before its predecessor MG-642 was recorded (lead rule: predecessors never block); MG-642 is recorded pass since 2026-12-03. The native Debug/Release gate is the lead's single batch gate. |

Post-design re-check: unchanged, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/643-mg-643-round-5-integration-and-reconciliation/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/round5-handoff-check.md
├── checklists/requirements.md  checklists/reconciliation.md
└── tasks.md
```

### Source Code (repository root)

```text
scripts/final_reconcile.py                  # + ROUND5_OWNER_CHECKS, round5_summary, render, next actions
scripts/round5_handoff_check.py             # new checker with --self-test
tests/scripts/test_final_reconcile_round5.py  # new unit tests (synthetic 643-ID repos)
tests/round5_handoff.cmake                  # new CTest registrations
tests/CMakeLists.txt                        # one include line
docs/lab/engineering/rounds/round5/handoff.md                      # new Round 5 handoff
.autonomy/evidence/MG-643/                  # red/green logs, README with lead commands
```

**Structure Decision**: mirror the MG-610 Round 4 pattern (summary inside the reconciliation, handoff under the round
folder); a separate Round 5 checker instead of growing `handoff_check.py` (clarification 1).

## Design

1. `final_reconcile.py`: add `ROUND5_OWNER_CHECKS` (REAL-SONG-R5 -> MG-642; BLIND-LISTENING-R5 and PROMPT-AB-R5 with no
   sub-gate). Generalise the Round 4 summary body into a helper taking span and check list; `round5_summary` spans
   MG-612..last when `self.plan5` and `self.last >= ROUND5_FIRST`. Result `fail` on errors inside the span or R13,
   else `incomplete`/`complete`. Render `## Round 5 summary (MG-612..MG-643)` after the Round 4 section; one-line
   console summary `round 5 summary ...`; next actions `Owner: Round 5 owner check KEY ...`. Round 4 output unchanged.
2. `round5_handoff_check.py`: rules R5H1..R5H8 in the contract; activates only when the ledger declares `round5`;
   `--root`, `--ledger`, `--self-test`; prints `round5 handoff: OK (...)` or `ERROR R5H<n> ...`.
3. `docs/lab/engineering/rounds/round5/handoff.md`: sections per FR-001; statuses from the ledger and the merged history at writing time.

4. Close-out (2026-12-04, base `67d3a1d2`, Round 5 scope frozen by the owner): bring the handoff current (31 of 32
   pass, owner holds, current gate steps), move paths to `docs/lab/engineering/`, and prove with a scratch ledger copy
   that the reconciliation reports `complete` and the checker stays OK once MG-643 is pass; no tool change needed.
   Evidence and the lead's record-time commands: `.autonomy/evidence/MG-643/README.md`.

## Complexity Tracking

None.
