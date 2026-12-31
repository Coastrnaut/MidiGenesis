# Tasks: Every studio window keeps its unsaved song in a recovery file of its own

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: test_mg4877_window_journals no. 1975, test_recovery_journal_kept no. 2053 and test_other_song_asks no. 2015 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

- [x] T001 (gate 32; g34d) [US1] Tests in `tests/gui/test_mg4877_window_journals.cpp`: `twoProgramsKilled`, `eachWindowWritesItsOwn`, `aWindowWithASongFolderHoldsNoFile` (FR-001 to FR-003, FR-005, FR-006, SC-001, SC-002)
- [x] T002 (gate 32; g34d) [US2] Tests in the same file: `autosaveWhileTheQuestionIsOpen`, `aRestoredFileThatIsReadOnly`, `dontSaveWhenAnotherSongIsOpened` (FR-004, FR-006, FR-007, FR-008, SC-003, SC-004)
- [x] T003 (gate 32; g34d) [US1] The start in `src/gui/mainwindow.cpp` and the song folder in `src/gui/document.cpp` (FR-001, FR-002, FR-005)
- [x] T004 (gate 32; g34d) [US2] The autosave while the question is open, and beside a restored file, in `src/gui/mainwindow.cpp` and `src/gui/document.cpp` (FR-004, FR-006, FR-007)
- [x] T005 (text: docs/guides/troubleshooting.md:68 and :282; g34d; the owner's yes to the sentence: owner-decisions-1229.md row 17) The windows' files in `docs/guides/troubleshooting.md`; the sentence is for the owner's yes
- [x] T006 (gate 32; g34d) Build; run the tests of quickstart.md; name the log
- [ ] T007 The tests of T001 and T002 red at 24c25eabc0, except `aWindowWithASongFolderHoldsNoFile`; that one with plant P2
