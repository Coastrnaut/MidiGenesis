# Tasks: Every studio window keeps its unsaved song in a recovery file of its own

- [x] T001 [US1] Tests in `tests/gui/test_mg4877_window_journals.cpp`: `twoProgramsKilled`, `eachWindowWritesItsOwn`, `aWindowWithASongFolderHoldsNoFile` (FR-001 to FR-003, FR-005, FR-006, SC-001, SC-002) (read by a23c at da567d882a, closeout/reads-g18-group4.md)
- [ ] T002 [US2] Tests in the same file: `autosaveWhileTheQuestionIsOpen`, `aRestoredFileThatIsReadOnly`, `dontSaveWhenAnotherSongIsOpened` (FR-004, FR-006, FR-007, FR-008, SC-003, SC-004)
- [x] T003 [US1] The start in `src/gui/mainwindow.cpp` and the song folder in `src/gui/document.cpp` (FR-001, FR-002, FR-005) (read by a23c at da567d882a, closeout/reads-g18-group4.md)
- [x] T004 [US2] The autosave while the question is open, and beside a restored file, in `src/gui/mainwindow.cpp` and `src/gui/document.cpp` (FR-004, FR-006, FR-007) (read by a23c at da567d882a, closeout/reads-g18-group4.md)
- [ ] T005 The windows' files in `docs/guides/troubleshooting.md`; the sentence is for the owner's yes
- [ ] T006 Build; run the tests of quickstart.md; name the log
- [ ] T007 The tests of T001 and T002 red at 24c25eabc0, except `aWindowWithASongFolderHoldsNoFile`; that one with plant P2
