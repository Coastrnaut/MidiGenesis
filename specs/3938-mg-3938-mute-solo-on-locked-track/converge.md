# MG-3938: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3938-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/gui/document.cpp:413` (bool StudioDocument::locksAllow) with the setting of the studio's bridge; `src/workspace/service.cpp:593` (const bool ownStep) | `tests/gui/test_classic_lock_rule.cpp:407` (listeningAidsOfALockedTrack): three edits, three versions, stored by the delay | met |
| FR-002 | the bridge passes the setting to undo, redo and restore | `listeningAidsOfALockedTrack`: back, forward and a restored version; after opening the folder again: `tests/gui/test_classic_lock_rule.cpp:466` (listeningAidsAfterReopening) | met |
| FR-003 | `src/workspace/lock_rule.cpp:121` (withListeningAidsOf(changed) takes only these three out of the comparison | `tests/gui/test_classic_lock_rule.cpp:489` (restOfALockedTrack): seven properties, alone and with a mute, both forms | met |
| FR-004 | `ownStep`: only the person, interactive, and five kinds of step | `tests/core_standalone/lock_rule_check.cpp:188` (int whoMayMute): person without the setting, approval, compiled plan, merge, command line, agent, bridge without the setting, and going back from the command line, each refused although most declare it | met |
| FR-005 | the store job carries the setting of the bridge | `listeningAidsOfALockedTrack`: nothing is taken back and no undo is refused | met |
| FR-006 | none, it is about the tests | `tests/gui/test_track_mixer.cpp:115` (void lockedTrack), `tests/gui/test_track_manager_panel.cpp:162` (void groupOfALockedTrack): both forms | met |
| SC-001 | as FR-001, FR-002 | same tests | met |
| SC-002 | as FR-003 | `restOfALockedTrack` | met |
| SC-003 | as FR-004 | `whoMayMute` | met |
| SC-004 | none, it is about the tests | planted faults 3938a and 3938b in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3938-results.md | met |
| AC-1 | as FR-001, FR-002 | `listeningAidsOfALockedTrack`, `listeningAidsAfterReopening` | met |
| AC-2 | as FR-003 | `restOfALockedTrack` | met |
| AC-3 | as FR-004 | `whoMayMute`; for MCP tools the check that they ask before they store a candidate is called directly | met |
| AC-4 | as FR-006 | same tests | met |
