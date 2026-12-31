# Tasks: Salvage restore in the window (MG-5385)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/salvage-window.md](contracts/salvage-window.md)

- [ ] T001 [US1] Test `backlog.mg_5385.refused_restore_offers_salvage` [red: today's restore message]
- [ ] T002 [US2] Test `backlog.mg_5385.report_names_what_was_lost`, the text by hand, twice [red: without the window]
- [ ] T003 [US3] Test `backlog.mg_5385.refused_salvage_leaves_nothing` [red: without the window]
- [ ] T004 [US2] Test `backlog.mg_5385.report_by_keyboard` [red: without the window]
- [ ] T005 Question, report text and report window in src/gui/salvage_dialog.cpp
- [ ] T006 [US1] `restoreInteractive`, `salvageInteractive` and File > Salvage Damaged Song in src/gui/mainwindow.cpp; the notice of a damaged song
- [ ] T007 [US2] `StudioDocument::salvageReport` and File > Salvage Report
- [ ] T008 The new actions in the two lists that name every action; docs/guides/professional.md
- [ ] T009 The tests of the restore, the backup and the damaged song run again (test_studio_backup, test_restore_upgrade_copy, test_mg4049_damaged_song_guard)
- [ ] T010 The planted faults of SC-004 as patches, not run
