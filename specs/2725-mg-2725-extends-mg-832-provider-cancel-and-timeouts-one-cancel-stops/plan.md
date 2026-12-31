# Implementation Plan: Cancel aftermath - round changes shown, uncertain calls verified, mute answered (MG-2725)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three Qt-free additions around the MG-832 cancel path:

1. **Round change summary (AC-1)**. `CritiqueRoundRecord` (include/midigenesis/orchestration/durable_critique.h:56)
   gains three optional members: `revisionCount`, `noteDiff` (bounded list built from the MG-498 `orch::diffNotes`,
   candidate_note_diff.h:50) and `renderedChange` (SHA-256 via `sha256Hex` of `writeSmf(compositionToSmf(...))`,
   midi/smf.h:73/141, of the version the round was evaluated on and of the evaluated revision). They are filled where the
   record is built in `DurableCritiqueLoop::run` (src/orchestration/durable_critique.cpp:348-413): for a kept round the
   evaluated revision is `*next`; for a rolled-back round it is `current` with `ir.transaction` applied to a copy (when
   the transaction does not apply, the note diff is empty and the rendered change names `orch.critique.render`).
   `critiqueRoundToJson` (line 156) writes `revision_count`, `note_diff`, `rendered_change` only when present (as
   MG-2301 does for `exceptions`), so MG-374-era records keep their bytes; `critiqueRoundFromJson` reads them as
   optional. The replay check (lines 296-313) compares only `revisionAfter` and the patch, so older records resume
   unchanged. A cancelled round writes no record (existing behaviour, now tested).
2. **Uncertain-call verification (AC-2)**. New `ProviderBudgetLedger::verifyUncertain(sessionLabel, actor)` in
   include/midigenesis/workspace/provider_budget.h. In one write transaction it reads every `Uncertain` attempt of the
   session (provider_budget.cpp:361/382 set them) and the request-journal entry that links it
   (`JournalEntry.providerAttempt`, migration 0006; the read helper mirrors `linkedProviderAttempt`,
   request_journal.cpp:358, in reverse). Proof rules: journal attempt committed with a receipt (`DispatchState`
   completed and a candidate) → ledger attempt `Completed` with the journal attempt's `Usage` (cost unknown → charged
   at reservation); journal attempt still at `intent` with no dispatch → `FailedUnsent`, charge released; anything else
   stays `Uncertain`. Each change writes one `budget.attempt_reconciled` event (subject = attempt id, payload = from,
   to, proof kind, journal attempt id, actor). This is the only path that changes a settled (`Uncertain`) attempt;
   `settle()` keeps refusing settled attempts with `ws.budget.state` (line 270). Nothing is sent: the ledger has no
   provider. The studio CLI (rows `budget show|check|set` in studio_provider.cpp near line 920) gains a person-invoked
   `budget verify` row that runs verification and prints the verdicts and the calls still held for a decision; the
   studio window's pending-decisions view runs the same call first (GUI split).
3. **Mute during generation (AC-3)**. No product change is expected: provider sends do not hold a workspace write
   transaction. The test proves it: a `SlowScriptedProvider` (tests/r6/provider_cancel/slow_provider.h) blocks a
   generation send on a worker thread while the person's thread applies `exporter::setTrackMute`
   (include/midigenesis/export/mixer.h:30) through `DocumentBridge::edit` (workspace/document_bridge.h) and measures the
   commit with a steady clock (< 100 ms, 50 repetitions). After release the result is stored as a candidate on its
   base (`storeIngestedCandidate`) and main keeps the mute. If the test finds a lock held across the send, the fix is to
   move that send outside the transaction (named in tasks as a conditional task).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core orchestration (`durable_critique.h/.cpp`, `candidate_note_diff.h`), midi (`smf.h`),
workspace (`provider_budget.h/.cpp`, `request_journal.h/.cpp`, `store.h`, `document_bridge.h`), export (`mixer.h`);
studio CLI `src/cli/studio/studio_provider.cpp`
**Storage**: no migration: the attempt `state` column already holds `completed`/`failed_unsent`; reconciliation is an
event. Round fields live in the existing `critique.round` event payload JSON
**Testing**: new program `cancel_aftermath_check` (tests/core_standalone/) registered in tests/privacy_provider.cmake as
`backlog.r8_452.ac01` (round summary), `backlog.r8_452.ac02` (verification), `backlog.r8_452.ac03` (mute timing); CLI
test `cli.r8_452_budget_verify`; existing `core.durable_critique_standalone`, `core.r6_cancel_is_per_request`,
`core.r6_role_late_answer_kept`, `core.provider_budget_standalone` unchanged and passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: mute commit < 100 ms in 50/50 runs; note diff bounded at 64 entries per round
**Constraints**: mg_core Qt-free and network-free; zero outbound connections in tests (MemoryWorkspaceStore, scripted
providers labelled mock); no prompt, response, credential or path in any record; no automatic resend or switch
**Scale/Scope**: about 120 lines in durable_critique.cpp, 100 in provider_budget.cpp, one CLI row, one test program

## Constitution Check

- I/II Qt-free, offline core: all changes in mg_core; CLI in the studio CLI. PASS
- III Safe optional integrations: verification never sends, retries or switches; mute never cancels or resends. PASS
- V Proportionate verification: one test program with planted fault cases (reverting to MG-832 behaviour fails each
  AC), the existing MG-374/MG-832/MG-485 tests as regression. PASS
- VI Honest quality: the rendered fingerprint identifies, never judges; records keep `aesthetic_judgement: false`. PASS
- VII Privacy: new fields are counts, note values, hashes and codes. PASS
- Studio 2.0: reconciliation durable in one transaction with an event; stale or missing fields take the old route. PASS

Post-design re-check: PASS (no new dependency, no migration, no golden rewritten: old records keep their bytes).

## Project Structure

### Documentation (this feature)

```text
specs/2725-mg-2725-extends-mg-832-provider-cancel-and-timeouts-one-cancel-stops/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/cancel-aftermath.md
└── checklists/requirements.md, checklists/cancel-aftermath.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/durable_critique.h   # RoundNoteChange, RoundRenderedChange, CritiqueRoundRecord fields
src/orchestration/durable_critique.cpp                 # fill fields in run(); JSON write/read (optional)
include/midigenesis/workspace/provider_budget.h        # ReconcileVerdict, VerifyReport, verifyUncertain()
src/workspace/provider_budget.cpp                      # verifyUncertain (one write transaction, events)
src/cli/studio/studio_provider.cpp                     # `budget verify` row (person; writes reconciliations only)
tests/core_standalone/cancel_aftermath_check.cpp       # backlog.r8_452.ac01..ac03
tests/cli/studio/budget_verify/                        # cli.r8_452_budget_verify
tests/privacy_provider.cmake, tests/cli/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated for the new CLI row
```

**Structure Decision**: extend the existing critique record, ledger and CLI rows; no new library, no migration.

## Splits

- GUI split (studio window slot, new id needed): acknowledge a mute during generation on screen (button state and
  status text, src/gui/track_mixer.cpp) and show the new round fields and verification verdicts in the studio
  (src/gui/agent_findings_panel.cpp, src/gui/provider_studio.cpp).

## Complexity Tracking

None.

### Converge table (read 2026-12-22, slot 1)

DC = src/orchestration/durable_critique.cpp; PB = src/workspace/provider_budget.cpp; CA = tests/core_standalone/cancel_aftermath_check.cpp (ac01 rounds, ac02 verify, ac03 mute); BV = tests/cli/studio/budget_verify/budget_verify_check.cpp. "pending run" = written after converge, not built yet.

| Item | Met by | Verdict |
|---|---|---|
| FR-001 | DC:526 revisionCount; CA ac01 roundShowsChange | met |
| FR-002 | DC:527 roundNoteDiff (64 notes, cut flag); CA ac01 independent diff | met for loops under 64 changes. Partial: no case forces more than 64 changed notes, so the cut path (US1 AC4) is checked only by the verdict's formula |
| FR-003 | DC:190-203 roundRenderedChange; CA ac01 fingerprints and velocity-only change; rendering-failure case through the fingerprint argument (pending run) | met by reading, run pending |
| FR-004 | DC:332-357 optional read; CA ac01 stripped MG-374 record keeps its bytes and resumes | met |
| FR-005 | CA ac01 cancel before round 1, and after round 1 is stored (pending run) | partial: the cancel is seen only at the start of a round (src/orchestration/critique_iteration.cpp:197). A Cancel pressed while a round is being evaluated lets that round finish, and its record is written (US1 AC6) |
| FR-006 | PB:595 verifyUncertain reads ledger and journal only; CA ac02 0 sends | met |
| FR-007 | PB:628 completed only with a committed receipt; CA ac02 | met |
| FR-008 | PB:634 not sent only when the journal attempt is still at intent; CA ac02 | met |
| FR-009 | the rest stays uncertain and charged; existing retry (acknowledgement) and abandon choices unchanged | met |
| FR-010 | PB:650 one budget.attempt_reconciled event per change in one transaction; PB:653 nothing changed writes nothing; CA ac02 second run | met |
| FR-011 | CLI `budget verify` (src/cli/studio/studio_provider.cpp:801, row :1142); BV | met for the CLI. The studio-window trigger is the GUI split for slot 8 |
| FR-012 | CA ac03 50 of 50 mutes < 100 ms while a send is blocked; planted held transaction fails | met |
| FR-013 | CA ac03 (1 send, 0 cancels, late result stored, mute kept) | met |
| FR-014 | core.durable_critique_standalone, core.r6_cancel_is_per_request, core.r6_role_late_answer_kept pass | met |
| FR-015 | CA planted cases in ac01, ac02, ac03 | met |
| SC-001 | CA ac01 3-round loop | met |
| SC-002 | CA ac01 stripped record | met |
| SC-003, SC-004 | CA ac02 | met |
| SC-005 | CA ac03 | met |
| SC-006 | MG-832 and MG-374 tests pass | met |
| US2 AC6 | verify never resends; the person's new request is a new attempt | met by reading (no dedicated case) |

Gaps to carry (new ids): cancel observed inside a round's evaluation, so a stopped round writes no record (FR-005, US1 AC6); a case with more than 64 changed notes; the studio-window verify trigger (GUI split).

Prepared T016 (final run, after the next build): build mg_core_tests and mg_studio_cli targets, then run
`^(backlog\.r8_452\.ac0[1-3]|cli\.r8_452_budget_verify|core\.(durable_critique_standalone|r6_cancel_is_per_request|r6_role_late_answer_kept|provider_budget_standalone)|governance\.(interface_index|r6_test_honesty))$`,
fill the counts here, then converge again.

## Results

Results: backlog.r8_452.ac01 to ac03 (nos. 6221 to 6223) and cli.r8_452_budget_verify (4489) passed in gate 32 (cd0451833d). (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log; boxes left open for a re-read)
