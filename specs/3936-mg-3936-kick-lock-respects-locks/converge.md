# MG-3936: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3936-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/cli/main.cpp:2052` (int cmdKickLock): `refuseLocked` before the first write | `tests/core_standalone/locks_before_saving_check.cpp:673` (void kickLockCases): track, note, section and region, exit code 5 and the shared text. The command changes no chord, so a locked chord alone cannot be touched by it | met |
| FR-002 | same | `kickLockCases`: no project, MIDI file or chart; input and an earlier output keep their bytes; no JSON | met |
| FR-003 | same | `kickLockCases`: the same four kinds elsewhere, locked drums, and a locked bass on which nothing moves | met |
| FR-004 | without a lock the check returns at once | old and new program compared on 68 files, 0 different (C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3936-results.md); the older kick-lock tests | met |
| FR-005 | `tests/cli/song_writers.tsv:6` (cmdKickLock) | `tests/core_standalone/locks_before_saving_check.cpp:944` (void writerCases): the real sources, and planted ones for each of the rules | met |
| FR-006 | none, it is about the tests | `kickLockCases` runs in `cli.locks_before_saving_commands` | met |
| SC-001 | as FR-001 | `kickLockCases` | met |
| SC-002 | as FR-003 | `kickLockCases` | met |
| SC-003 | as FR-004 | comparison in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3936-results.md | met |
| SC-004 | none, it is about the tests | planted faults 3936a and 3936b in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3936-results.md | met |
| AC-1 | as FR-001, FR-002 | `kickLockCases` | met |
| AC-2 | as FR-003 | `kickLockCases` | met |
| AC-3 | as FR-003 | `kickLockCases`, the part with the drums | met |
| AC-4 | as FR-004 | comparison in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3936-results.md | met |
| AC-5 | as FR-005, FR-006 | `writerCases` | met |
