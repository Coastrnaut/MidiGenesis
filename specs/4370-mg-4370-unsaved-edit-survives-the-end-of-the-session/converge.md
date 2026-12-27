# Converge MG-4370
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: converged
Reader: outside converge reader, batch 05

Paths are under `src/` unless named otherwise. Every test named below is registered with the label `tier_gate` and Passed in
`.autonomy/evidence/MG-1807/20261224T082002Z/test-product.log`; none is in the gate's skip list. `ac..` = `backlog.mg4370.ac..`;
`qt` = `test_mg4370_unsaved_edit_survives`; `core` = `core.mg4370_kept_edits`.
Entry points: the studio window (edits, File > Close, the end of the Windows session `QGuiApplication::commitDataRequest`) and every door that
opens a song (`gui/mainwindow.cpp:169`, :1922 → `afterSongAttached` :1929).

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | edit in the window → `StudioDocument::saveStateChanged` → `followUnsavedEdits` `gui/document.cpp:1875-1878` → 250 ms timer :132-135 → `keepUnsavedEdits` → `workspace/kept_edits.cpp` `writeKeptEdit` | `ac01_crash_kept`, `ac01_refused_edit_kept`, `qt` (tier_gate, Passed) | - | - |
| FR-002 | session end `gui/mainwindow.cpp:852-856` → `StudioDocument::shutdown` `gui/document.cpp:912-940` (`setKeepOnRefusal(true)` :921, `keepUnsaved` hook :934); later close without a question `gui/mainwindow.cpp:3632-3636` (`unsavedEditsKeptAtSessionEnd`, `gui/document.h:356`) | `ac01_refused_edit_kept`, `ac01_waiting_edit_kept`, `ac01_failed_save_kept` (tier_gate, Passed) | none shown (no question by design) | - |
| FR-003 | `workspace/kept_edits.cpp:94-117` (steps, reason without raw path :106, version/branch, time, hash) | `core` (tier_gate, Passed) | - | - |
| FR-004 | song folder `kept-edits` (`include/midigenesis/workspace/kept_edits.h:19`); second folder `gui/mainwindow.cpp:505` (`setSecondKeptEditsFolder`) | `ac01_failed_save_kept`, `core` (tier_gate, Passed) | - | - |
| FR-005 | close → `gui/document.cpp:935` `ws::gracefulShutdown` → `workspace/shutdown.cpp:33` (`editsKept`), :71 (`clean`), :78-80 (report) | `core`, `ac01_failed_save_kept`, `ac03_normal_close` (tier_gate, Passed) | "Closed normally." / "Closed normally: all edits and drafts are saved." / "Edits that could not be saved are kept and offered when the song is opened again." (`core`) | - |
| FR-006 | every door → `gui/mainwindow.cpp:1952` `offerKeptEdits` :1955-1990 (oldest first, `gui/document.cpp:1937`); no-question window → status :1960-1963 | `ac02_offer_every_door` (tier_gate, Passed) | "%n kept edit(s) of an earlier session wait; they are offered when the song is opened in the studio." (`ac02_offer_every_door`) | - |
| FR-007 | attach → `gui/document.cpp:1585` `readKeptEdits` → :1590 reason added → "Recover song" `gui/mainwindow.cpp:1849` | `ac01_failed_save_kept` (tier_gate, Passed) | "edits were not saved and are kept: <names>" (`ac01_failed_save_kept`) | - |
| FR-008 | `gui/mainwindow.cpp:1973` → `askKeptEdit` `gui/recovery_prompt.cpp:24-56`; second question `confirmKeptEditDiscard` :58-72 (Keep default) | `ac02_choices`, `ac01_*` (tier_gate, Passed) | "An earlier session of this song ended with edits that could not be saved."; "Put them back stores them as a new version. Undo takes them out again." / "... on a new branch; the song as it is now does not change."; buttons "Put them back", "Save as a file...", "Keep for later", "Discard..."; "Discard these edits? They are in no version of the song, and this cannot be undone." (`ac02_choices`) | - |
| FR-009 | `gui/mainwindow.cpp:1976` → `StudioDocument::putBackKeptEdit` `gui/document.cpp:1965` | `ac02_newer_version_untouched`, `ac01_failed_save_kept` (tier_gate, Passed) | as FR-008 | - |
| FR-010 | deletion only in `followUnsavedEdits` (stored or undone, `gui/document.cpp:1877`), `removeStoredKeptEdits` :1942 (called :1667), Discard confirm `gui/mainwindow.cpp:1987-1988` | `ac02_choices`, `ac03_normal_close` (tier_gate, Passed) | "The unsaved edits were discarded." (`ac02_choices`) | - |
| FR-011 | read-only opening → `gui/document.cpp:1585` `readKeptEdits` returns at :1929 (`bridge->readOnly()`): no offer, change or delete | `ac02_choices` (tier_gate, Passed) | - | - |
| FR-012 | keep/offer code has no network call (`workspace/kept_edits.cpp`, `gui/recovery_prompt.cpp`, the MG-4370 parts of `gui/document.cpp`) | by reading; `governance.architecture` keeps network objects in the transport (tier_gate, Passed) | - | - |
| FR-013 | `docs/guides/professional.md:224-231`, `docs/guides/troubleshooting.md:58-59`, :211-212, `docs/guides/privacy-security.md:168`, :588 | docs checks (CI); reader | "The edits are in the folder `kept-edits` of the song. ..." (reader) | - |
| SC-001 | as FR-001, FR-002 | `ac01_refused_edit_kept`, `ac01_waiting_edit_kept`, `ac01_failed_save_kept`, `ac01_crash_kept` (tier_gate, Passed) | - | - |
| SC-002 | as FR-009 | `ac02_newer_version_untouched` (tier_gate, Passed) | - | - |
| SC-003 | as FR-001 | `ac01_refused_edit_kept` (tier_gate, Passed) | - | - |
| SC-004 | as FR-006 | `ac02_offer_every_door` (tier_gate, Passed) | - | - |
| SC-005 | as FR-005 | `ac03_normal_close` (tier_gate, Passed) | - | - |
| SC-006 | as FR-010 | `ac02_choices` (tier_gate, Passed) | - | - |
| SC-007 | planted faults of quickstart.md, each naming its test | the tests above (tier_gate, Passed on the real code) | - | - |
| SC-008 | as FR-013 and FR-012 | reader; as there | - | - |

## Gaps
None
