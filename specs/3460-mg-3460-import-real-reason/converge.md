# Outside converge: MG-3460

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **gaps**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

| Item | (a) Product caller | (b) Registered gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 status names file, reader code, text, song unchanged | File > Import MIDI (src/gui/mainwindow.cpp:960 actionImportMidi) -> importMidiFileCommand :2619 -> importMidiFile :2793 -> refuse lambda :2796-2799 -> :2816-2817 | backlog.mg_3460.import_message_gives_real_reason (tier_gate) Passed; test_import_damaged (tier_gate) Passed | "Not imported: <name> was refused by the MIDI reader: <code>: <text>. The song is unchanged." checked (test_import_damaged.cpp:199-200) |
| FR-002 code import.refused | mainwindow.cpp:2816 | same, Passed | code asserted (:197) |
| FR-003 non-MIDI says "is not a standard MIDI file" | mainwindow.cpp:2814-2815 | same, Passed | checked (:205-208) |
| FR-004 song, revision, unsaved unchanged | refusals return before any document edit (mainwindow.cpp:2796-2821) | same, Passed | **gap (low)**: the MG-3460 slot asserts only the canonical hash (:201, :209); revision token and unsaved state are not asserted there (the older MG-1604 slot checks the revision for its own cases, :117/:140) |
| FR-005 other paths unchanged | mainwindow.cpp:2801-2821 unchanged branches | backlog.mg_1604.studio_asks_before_opening_damaged_file, backlog.mg_1604.release_velocity_is_named (tier_gate) Passed | - |
| SC-001 2/2 fixtures show reader code | as FR-001 | Passed (SMPTE, format 2) | checked |
| SC-002 1/1 non-MIDI | as FR-003 | Passed | checked |
| SC-003 0 refusals change the song | as FR-004 | Passed (hash only) | see FR-004 |

Gaps: 1 (low, test strength): FR-004 revision and unsaved state not asserted. Task appended to tasks.md Phase 4.
No money, consent, egress or lost-work path is touched.
