# Outside converge: MG-4405 (Save & close really closes)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (4)
The button now pauses the run, writes a `stage` record that keeps the typed text, and closes the window through its own close; when the window stays open the bar says so, and the three window tests and core.session_controls passed in the gate. Missing: while the window waits for a stopped AI request, Run controls say "the studio stayed open" instead of "closes when the request has ended" (FR-005), no test reads the guide text (FR-008, SC-005), and the planted faults (SC-004) are proven only by logs outside the gate.

Entry point: the studio window's Run controls tab (src/gui/studio_shell.cpp:1444-1446 makes `SessionControlsBar`), button "Save & close" `sessionSaveClose` src/gui/session_controls_bar.cpp:39-40, clicked :74 -> `SessionControlsBar::saveAndClose` :207 -> `SessionControls::saveAndClose` src/orchestration/session_controls.cpp:269 -> `emit closeRequested` session_controls_bar.cpp:222 -> studio_shell.cpp:1454-1455 `w_->close()` (the window's own close) or `closeRefused` session_controls_bar.cpp:226. Window tests: tests/gui/test_save_and_close_closes.cpp (T below; the button is clicked T:120), registered tests/qt/CMakeLists.txt:2163-2164; core test tests/core_standalone/session_controls_check.cpp (C below) as core.session_controls (tests/composer_controls.cmake:27). All tier_gate.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | studio_shell.cpp:1455 calls `w_->close()`, the same close as the window's own (questions, saving, close record) | backlog.mg4405.ac01_closes_the_studio (Passed): window gone T:240, close record T:242, no question T:246; backlog.mg4405.ac02_stays_open: the close's own question comes T:283 | "Saved. The studio closes now." session_controls_bar.cpp:216; not checked by a test | none |
| FR-002 | session_controls.cpp:306 writes `CheckpointReason::Stage`, not Close | core.session_controls (Passed) C:164; ac02_stays_open T:288 (no close record when the window stays open) | none | none |
| FR-003 | session_controls.cpp:281-297 pauses an active run (`requestPause`, `settle`) and counts running tasks and decisions | core.session_controls C:160 (running task listed); ac01_closes_the_studio T:251-252 (paused, Resume on at reopen) Passed | "%1 task(s) were still running ..." session_controls_bar.cpp:218; not checked | none |
| FR-004 | session_controls.cpp:278, :301-306 keep the newest checkpoint's draft when of the same version | core.session_controls C:158-164 (Passed); ac02_stays_open T:297 | none | none |
| FR-005 | `closeRefused` session_controls_bar.cpp:226-230: "Saved, but the studio stayed open." plus "The run is paused; Resume goes on." only when paused :229. The AI-request wait (mainwindow.cpp:3527-3569, `close()` returns false) also reaches `closeRefused`, so the bar says "stayed open" there too | ac02_stays_open (both rows, Passed): T:284, T:287 (paused said only when true); no test of the AI-request wait | "Saved, but the studio stayed open." checked T:284; "closes when the request has ended" in Run controls: not said, not tested | contradicts: AI-request wait says "stayed open" |
| FR-006 | session_controls_bar.cpp:209-213: on failure `refresh` then "Not closed: %1", no `closeRequested` | backlog.mg4405.ac03_not_saved (Passed): T:311-312 | "Not closed: ..." checked T:311 | none |
| FR-007 | `saveAndClose` writes only to the song store; no provider call in session_controls.cpp | core.session_controls (Passed): request census unchanged C:157, C:174 | none | none |
| FR-008 | doc: docs/guides/ai-composer.md:205, :364, :509 (closes the studio; Run controls say it stayed open when it can't) | none: no registered test reads these sentences | guide text; not checked | missing test of the guide text |
| SC-001 | as FR-001 | ac01_closes_the_studio (rows: run in progress, cancelled, not started, two presses; Passed) T:201-252 | as FR-001 | none |
| SC-002 | as FR-002 | ac02_stays_open (Passed) T:288 | none | none |
| SC-003 | as FR-004; recovery at reopen | ac02_stays_open (Passed): recovery question T:296, typed text back T:297 | none | none |
| SC-004 | planted faults of quickstart.md (spec-handover patches, never committed) | none in the gate; only logs (kept-answers/plants-table.txt, plants-table-2.txt, task T011) | n/a | not in the gate (log evidence only) |
| SC-005 | as FR-008 | none | as FR-008 | missing test of the guide text |

## Gaps
- FR-005: while the window waits for a stopped AI request to end, Run controls say "Saved, but the studio stayed open." instead of saying that the studio closes when the request has ended; no test covers this case.
- FR-008: the guide text is there, but no gate test checks it.
- SC-004: the planted faults are proven only by logs outside the gate.
- SC-005: as FR-008.
