# Converge (first look, the builder's own): MG-4465

Date 2026-12-24. Commit: feat/t1-parts-b 755f93ebdc (built and run in slot-4, Qt offscreen). Outcome: every FR and SC has code and a passing
test; planted faults C:/GIT/MidiGenesis-tmp/spec-handover/planted-4465-*.patch turn their test red (spec-handover/4465-plants-run-2026-12-24/).

| Item | Entry point | Test (exact ctest name) | State |
|---|---|---|---|
| FR-001 | src/gui/document.cpp:815 (`detachPath` keeps the Undo position), called from src/gui/composer_session.cpp:826 | `backlog.mg_4465.ac01` | passes; red with planted-4465-path-kept |
| FR-002 | document.cpp:821 (`dropFileAtBoundary`), from Undo :835 and Redo :844 | `backlog.mg_4465.ac01` (Save asks, the suggestion is neither file; Save to a third file; close) | passes; red with path-kept |
| FR-003 | document.cpp:827 (only a crossing drops the file) | `backlog.mg_4465.ac02` (edit, Undo, Redo keep new.mgproj) | passes; red with planted-4465-dropped-every-undo |
| FR-004 | as FR-002 (no write without a chosen file) | `backlog.mg_4465.ac01` (old.mgproj and new.mgproj byte for byte unchanged) | passes |
| FR-005 | document.cpp:816 (`!ws_`: song folder mode unchanged) | `backlog.mg_4465.ac02` (workspace mode part) | passes |
| FR-006 | no AI path touched | review of the diff | holds |
| FR-007 | document.cpp:559, :885 (boundary forgotten on take and load only) | `backlog.mg_4465.ac01` (Redo after the crossing still asks) | passes |
| FR-008 | docs/guides/quickstart.md, "Compose and the file of your song" | `docs.mg_4465_quickstart_text` | passes |
| SC-001 / SC-002 | as FR-002 / FR-003 | `backlog.mg_4465.ac01` / `backlog.mg_4465.ac02` | pass |

User path (B13.6), as built:
```
PATH      studio (offscreen) > open old.mgproj > Composer, offline engine, Approve > Save As new.mgproj
INPUT     Undo crosses the first approval
SEES      Save asks for a place; the suggested name is neither file
STORED    old.mgproj and new.mgproj byte for byte unchanged; save to a third file writes only that file
KILL      close at the place window: both files unchanged
NOT       Undo of an edit after the approval: Save writes new.mgproj without a question
TEST      backlog.mg_4465.ac01, backlog.mg_4465.ac02
```
Reading noted: the check is made at the document level (an empty document path means Save asks), through the test's own Save calls, not by
clicking a real file dialog. Not tested: the recovery journal content at KILL (unchanged code path).
