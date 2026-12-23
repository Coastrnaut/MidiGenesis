# MG-3928: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3928-results.md. The table in tasks.md is the one of the first
convergence; its line numbers are older.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/pianoroll/edit.cpp:226` (Status applyEdit(Composition& song): the edit is made on a copy and refused when `regionLockViolations` finds something | `tests/gui/test_roll_region_lock.cpp:260` (rollEditsHonourRegionLocksClassic) (backlog.mg_3928.ac01), `tests/cli/studio/edit/test_r6_studio_edit.cpp:201` (regionLockRefusedByStudioEdit) (ac04_cli) | met |
| FR-002 | `src/pianoroll/edit.cpp:231` (pianoroll.region_locked) with `describeLockViolations` | `tests/gui/test_roll_region_lock.cpp:224` (o.lockNamed = ): id, reason and, for time and edit locks, the kind; a refusal without them counts as wrong | met |
| FR-003 | the song is replaced only after the check, `src/pianoroll/edit.cpp:232` (song = std::move(next);) | `tests/gui/test_roll_region_lock.cpp:247` (should be refused: ): nothing stored, nothing shown; `tests/gui/test_roll_region_lock.cpp:249` (a refused edit added an undo step) | met |
| FR-004 | no other branch in `applyEdit` | the 6 allowed cases of the same matrix are stored; the roll's own suites in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3928-results.md | met |
| FR-005 | `src/cli/studio/studio_edit.cpp:122` (pianoroll.region_locked): told as `ws.service.locked` like the other locks | `tests/gui/test_roll_region_lock.cpp:264` (rollEditsHonourRegionLocksSongFolder) (ac02); ac04_cli: exit 7, the lock and the reason named, the file unchanged | met |
| FR-006 | none, it is about the tests | `tests/gui/test_roll_region_lock.cpp:272` (rollEditsHonourRegionLocksPlanted) (ac03_planted): each protected edit refused by the edit step; without the locks at least one goes through | met |
| FR-007 | none added | no menu, shortcut or format in the diff; `cli.r6_studio_edit` and the replay tests in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3928-results.md | met |
| SC-001 | as FR-001 | ac01: 24 cases, 18 refused and 6 allowed | met |
| SC-002 | as FR-005 | ac02: the same 24 cases | met |
| SC-003 | as FR-006 | ac03_planted | met |
| SC-004 | as FR-004 | C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3928-results.md: the suites of the roll, the region locks and `studio edit` | met |
