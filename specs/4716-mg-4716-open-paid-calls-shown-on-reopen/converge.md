# Converge: MG-4716

Date 2026-12-25 (speckit-converge, first run, after implement). Branch feat/mg-4716-open-calls in slot-3, from origin/main plus the
spec branch (b2732d09d5). Scripted mock providers and the offscreen platform only; no network, no real model. Logs in
MidiGenesis-tmp/spec-handover/mg-4716/ (red-direct.log, green-direct.log, green2-direct.log, plant-G*.log); plant patches in
MidiGenesis-tmp/spec-handover/mg-4716-P*.patch.

## Owner wording (OD-2)

The reopen notice text is owner wording, used unchanged from contracts/reopen-notice-and-journals.md (OD-2, decided with its
default by the lead at the outside review; the owner may change it). It lives in one place, `reopenNoticeText`
(src/ai/api_verb_route.cpp), and the test `core.api_verb_route` case `reopen_notice_text` compares it byte for byte:

- title: "Claude API requests with no known outcome"
- body: "The studio closed while these requests for this song were being sent. They may have been charged. Their reserved amount
  still counts against your cost limit. They were not sent again, and they will not be sent again by themselves."
- per call: "`<yyyy-MM-dd HH:mm UTC>` - `<model>` (key `<key label>`), reserved `<amount> USD`[, mock]" or "..., reserved amount unknown"
- "and N more", "Some lines could not be read.", "The record of earlier Claude API requests can't be read."

## State per requirement

| Item | Entry point | Test | State |
|---|---|---|---|
| FR-001 | src/gui/mainwindow.cpp `afterSongAttached` (every workspace door), `openProject` ("studio-song") | `test_api_verb_route` openCallsShownAtReopen | passes |
| FR-002 | src/ai/api_verb_route.cpp `reopenNoticeText` (owner wording) | `core.api_verb_route` reopen_notice_text | passes |
| FR-003 | `MainWindow::showOpenApiCalls`, `openCallsOf` (read only) | openCallsShownAtReopen (hashes, provider 0), open_calls_of (no file made) | passes |
| FR-004 | same | openCallsShownAtReopen (shown at each of 3 openings) | passes |
| FR-005 | src/cli/studio/studio_proof_d.cpp (`checkArmsNotPooled`), studio_core.cpp (exit 4) | `cli.proof_d_record` | passes |
| FR-006 | `ApiVerbRoute::sendImpl` project journal | project_journal | passes |
| FR-007 | open line `journal`, `journalPathFor`, `BudgetJournal::readTotalsNoWrite` | project_journal, limit_over_all_journals, `core.budget_journal_faults` read_totals_no_write | passes |
| FR-008 | named limit lock, sum of every other journal, room as `potCapMicros` | limit_over_all_journals | passes; T025 (projects folder not listable) and T026 (lock timeout test) appended |
| FR-009 | no settle, close or resend added | code review; openCallsShownAtReopen (0 sends) | passes |
| FR-010 | scripted mock, offscreen | all of the above | passes |

## Findings of this run (appended to tasks.md as Phase 7)

| ID | Gap | Severity | Source | Task |
|---|---|---|---|---|
| F1 | contradicts | HIGH | FR-008: a projects folder that cannot be listed counted the other journals as zero | T025 |
| F2 | partial | MEDIUM | FR-008: `journal.lock_timeout` had no test and no settable wait | T026 |
| F3 | partial | LOW | T002: `openCalls` did not fill the new `OpenCall` fields | T027 |

Lead notes: the MG-4303 earlier-sends list does not list API route calls (src/workspace/private_present.cpp:155-180), reported to
the lead and not fixed here (spec Assumptions).
