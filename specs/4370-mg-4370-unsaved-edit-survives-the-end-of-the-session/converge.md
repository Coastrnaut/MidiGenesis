# Converge: MG-4370 (an unsaved edit survives the end of the session)

Assessed by reading the code at 6bd66aea96 (2026-12-23). **Nothing is built or run yet**: "written" means that the code and its test are
there and pass the compiler's syntax check. The red run, the green run and the planted faults are T005, T010 and T025 to T027.

Tests: `core` = `core.mg4370_kept_edits`; the others are `backlog.mg4370.<name>`.

| Item | Code | Test | State |
|---|---|---|---|
| AC-1 | src/workspace/shutdown.cpp:31, src/gui/document.cpp:1758 | core, ac01_* | written |
| AC-2 | src/gui/mainwindow.cpp:1777, src/gui/document.cpp:1788 | ac02_* | written |
| AC-3 | src/gui/document.cpp:1740, :1746, :1753 | ac03_normal_close | written |
| FR-001 on the disk within a second | src/gui/document.cpp:1740 (a quarter of a second after the change) | ac01_crash_kept | written |
| FR-002 session end: tried, not taken back, kept, no question | src/gui/document.cpp:835, src/gui/mainwindow.cpp:3260 | ac01_refused_edit_kept, ac01_waiting_edit_kept, ac01_failed_save_kept | written |
| FR-003 what a kept edit holds | src/workspace/kept_edits.cpp:94, src/gui/document.cpp:1758 | core | written |
| FR-004 the song's folder, else the studio's own | src/gui/document.cpp:1758, src/gui/mainwindow.cpp:366 | ac01_failed_save_kept (second round), core (another song's file) | written |
| FR-005 normal only when nothing is unsaved or a refused edit is kept | src/workspace/shutdown.cpp:31 | core, ac01_failed_save_kept, ac03_normal_close | written |
| FR-006 every opening offers | src/gui/mainwindow.cpp:1777, last step of afterSongAttached | ac02_offer_every_door | written |
| FR-007 "Recover song" names them | src/gui/document.cpp, attachImpl before the scan is shown | ac01_failed_save_kept | written |
| FR-008 the offer's words and choices | src/gui/recovery_prompt.cpp:24, :54 | ac01_*, ac02_choices | written |
| FR-009 put back: same branch or a new one, nothing replaced | src/gui/document.cpp:1830 | ac01_failed_save_kept, ac02_newer_version_untouched | written |
| FR-010 deleted only when stored, undone, given up or confirmed | src/gui/document.cpp:1746, :1753, :1807, :1830, :1889 | ac02_choices, ac03_normal_close | written |
| FR-011 read-only | src/gui/document.cpp:1788 | ac02_choices | written |
| FR-012 nothing is sent | no network code is touched | by reading | written |
| FR-013 public pages | docs/guides/professional.md, troubleshooting.md, privacy-security.md, docs/architecture/README.md | docs checks | written |
| SC-001, SC-003 | as FR-001, FR-002 | ac01_* | open: needs a run |
| SC-002 | as FR-009 | ac02_newer_version_untouched | open: needs a run |
| SC-004 | as FR-006 | ac02_offer_every_door | open: needs a run |
| SC-005 | as FR-005 | ac03_normal_close | open: needs a run |
| SC-006 | as FR-010 | ac02_choices | open: needs a run |
| SC-007 | 8 planted faults, quickstart.md | each names its tests | open: needs a run |

No missing work was found besides those open tasks, so no task was added. Known limits, all stated in the spec or its research:

- An edit made in the last moment before a crash (before its first save, or within a quarter of a second after it) is lost.
- When neither folder can be written, the edits are lost; the close is then not normal and names the reason.
- A classic `.mgproj` project keeps its recovery journal and is unchanged.
- That Qt closes the windows after the end-of-session signal is from its documentation, not measured.
