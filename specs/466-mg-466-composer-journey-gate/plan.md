# Implementation Plan: MG-466 Composer journey gate

**Branch**: `worktree-agent-a417727c7a80cfd3a` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

One offscreen QtTest, `tests/gui/test_composer_journey.cpp`, registered RUN_SERIAL. It opens the Studio 2.0 window on a
real song workspace folder and walks the journey through the durable services that the composer panels use:

1. **Brief and full draft**: `composer::saveForDispatch(main, brief)` (saved before the run), then the MG-375 offline
   `runFullSongWorkflow` (critique off). Checks: brief reloads, full song (7 tracks, 160 bars) on a draft branch, main
   unchanged. The window's Brief tab reloads the saved brief text.
2. **Review and approve**: `diffVersions(main, finalRevision)` reports changes; the person approves through
   `StudioDocument::acceptStoredCandidate` (stale-token refusal checked once); main's content hash equals the draft's.
3. **Switch provider**: a guided session on main; two role tasks assigned to remote profile A fail (scripted ledger rows
   for their attempts under one budget period). `applyHandoff` moves the first to profile B with consent confirmed;
   `OfflineFallback::chooseOffline` moves the second to offline. Zero provider audit rows (nothing sent).
4. **Revise region**: `saveRegionInstruction(main, bars and one track)`, then a scripted candidate for a session task
   whose region contains those bars (`checkNotePatch` + `storeIngestedCandidate`), approved with `approveCandidate`;
   every note outside the region is unchanged.
5. **Close/reopen**: fingerprint (main token, branch heads, decision count, candidate hashes, assignments, brief draft,
   instruction hashes, cost-view totals) before closing the window; destroy it; open a new window on the same folder;
   fingerprint equal; resume overview has no unresolved item; still zero provider audit rows.
6. **Export**: MIDI (`writeSmf(compositionToSmf(main))`, read back, note count equal) and portable archive
   (`StudioDocument::exportArchive`, `inspectArchive` verifies).
7. **Window parts**: offline-fallback tab lists the remaining failed remote task at profile B; cost tab shows the two
   scripted attempts and "unknown" where unpriced; approvals tab constructs over the reopened workspace.
8. **Report**: JSON with steps, fingerprint, `mock: scripted ledger rows, no provider constructed`, real API check and
   listening `owner-pending`, divergences; written to `MG_ARTIFACT_DIR/composer-journey/report.json`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt Test offscreen
**Primary Dependencies**: mg_gui (MainWindow, StudioDocument, composer tabs), mg_core (composer brief, full-song workflow,
version diff, sessions, assignment, handoff, offline fallback, region instructions, candidate store, ledger, cost view,
SMF), mg_workspace_qt (SQLite, archive opener)
**Testing**: the journey test plus regressions of the touched composer suites
**Constraints**: no provider object is created; no network; one run under 300 s

## Constitution Check

| Principle | Status |
|---|---|
| V Test-first / evidence | Pass: red log (test fails before the gate's final wiring is present), raw logs |
| VI Honest | Pass: mocks and scripted rows labelled; real API and listening owner-pending |
| Studio 2.0 durability and control | Pass: every decision is the person's; reopen sends nothing |

Post-design re-check: pass.

## Project Structure

```text
tests/gui/test_composer_journey.cpp, tests/composer_controls.cmake (RUN_SERIAL, timeout)
.autonomy/evidence/MG-466/ (logs, report.json copy)
```

## Complexity Tracking

None (no production code is required by the gate unless a step exposes a defect).
