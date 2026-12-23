# Tasks: MG-4140 Key pressure follows the note map in the lane export

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/lane-pressure.md](contracts/lane-pressure.md)

**Tests**: requested (FR-005, SC-001..SC-003).

**CTest regex**:
`^(core\.lane_pressure_follows_map|mcp\.lanes_pressure|core\.lane_note_maps|core\.lane_export|cli\.lanes\.(export|layouts)|governance\.r6_test_honesty)$`

**Planted faults**:
- PF-1 (`core.lane_pressure_follows_map`): the real lane track with its key-pressure events on key 24 put back on 36 (today's order) is rejected by the checker.
- PF-2 (`mcp.lanes_pressure`): the file read back from the command with its pressure keys set back to 36 is rejected by the same read-back checker.
- PF-3 (`mcp.lanes_pressure`): the no-map export's SHA-256 is compared with the base build's; a changed byte fails (checked by flipping one byte of a copy).

## Phase 1: Setup

- [X] T001 Read src/export/lane_export.cpp:256-297, 402-432, 555-600; tests/core_standalone/lane_note_maps_check.cpp; tests/core_standalone/mcp_melody_harmonize_check.cpp:1-100; tests/cli/CMakeLists.txt:866-872; tests/generators/CMakeLists.txt:186-190

## Phase 2: Foundational

- [X] T002 Create tests/fixtures/lanes/pressure-kick.mgl: MGL 1, 2 bars, a drum track KIT (channel 10, role drums) with `PATCH TRACK KIT BARS 1..2 { NOTE C2 AT BAR 1 LENGTH 1/4; NOTE C2 AT BAR 2 LENGTH 1/4; PRESSURE C2 40 AT BAR 1; PRESSURE C2 90 AT BAR 1 BEAT 2; PRESSURE D2 70 AT BAR 2 }` and a guitar track with two notes (grammar of docs/mgl/README.md:361-363; no grammar change)

## Phase 3: User Story 1 - Pressure lands on the key that sounds (P1)

- [X] T003 [US1] In src/export/lane_export.cpp add `std::map<int, int> keyMapOf(const Composition& c, const Lane& lane, std::size_t part)` (the loop of lines 261-265, unchanged in effect) and use it in `mapKeys`
- [X] T004 [US1] Give `joinControls` a last parameter `const Lane* map`; when `map` and `!map->noteMap.empty()`, compute `keyMapOf(c, *map, s.part)` once per part and for each event with `e.type == ControlType::PolyPressure` and a key in the map write the copy with `a = to`; every other event unchanged; at line 590 pass `from`
- [X] T005 [P] [US1] Create tests/core_standalone/lane_pressure_check.cpp: compile the fixture (or build the same song in memory), export to `industrial-26` with the kick lane's map `{{36, 24}}`: pressure events (tick, value) on key 24 equal the part's events of key 36, none on 36, D2 (38) stays; a word-limited entry `{24, 12, "mute"}` leaves pressure of a part without that word on 24; two keys mapped to one keep all events; without a map the lane track's controls equal the part's controls (FR-003); PF-1: a checker `pressureFollows(song, lane, part, map)` passes on the real track and rejects the copy with 24 put back on 36; print "lane_pressure_check: OK"
- [X] T006 [US1] Register `core.lane_pressure_follows_map` in tests/generators/CMakeLists.txt (pattern 186-190); (no new honesty entry: the program key mg_core_tests.exe is covered by the reviewed entry test-runners)

## Phase 4: User Story 2 - The whole export path, read back (P1)

- [X] T007 [US2] Create tests/core_standalone/mcp_lanes_pressure_check.cpp (args: midigenesis path, work dir, fixture path): open the fixture in `McpWorkspaceFixture`; take `industrial-26`, find the kick lane and the guitar part's lane from a plain export's report; set the map 36=24, a range that leaves one guitar note outside and a key switch on the guitar lane; write it with `layoutText` to my.json; save the session's score with `saveProject` as song.mgproj (the command does not open .mgl, lanes_cli.cpp:290-294) and run `midigenesis lanes export song.mgproj --layout my.json --out cli.mid`; call `export.lanes` with `layout` = the layout text and export allowed; decode its `base64` (a small decoder in the test); both files are equal; `readSmf` of cli.mid: key-pressure events on 24 with values 40 and 90, none on 36, the key-switch note present; the report counts 1 note out of range; PF-2 rejected
- [X] T008 [US2] In the same program: `midigenesis lanes export song.mgproj --layout industrial-26 --out plain.mid`; its SHA-256 equals the constant recorded from the base build (T010); PF-3 (one byte flipped in a copy) is rejected; print "mcp_lanes_pressure_check: OK"
- [X] T009 [US2] Register `mcp.lanes_pressure` in tests/cli/CMakeLists.txt (pattern 866-872, links mg_mcp mg_core, support include dir, args `$<TARGET_FILE:midigenesis>`, work dir, fixture path) (honesty: covered by test-runners)

## Phase 5: User Story 3 - Nothing else changes (P1)

- [X] T010 [US3] After the gate ends: copy the batch P gate's `midigenesis.exe` (and its DLLs) out of the gate folder into the scratchpad, run `mgl compile tests/fixtures/lanes/pressure-kick.mgl` to a base.mgproj and `lanes export base.mgproj --layout industrial-26 --out base.mid`, and record its SHA-256 in T008's constant with a comment naming fb5dd0b012
- [X] T011 Build `mg_core_tests midigenesis` through the build token (`--target`, -j 5) and run the CTest regex through the test pool; existing lane tests unchanged (done: mg_core_tests and midigenesis built in the combined build of 04e0c32c4d; the 7 tests of the regex passed, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006; T007-T009 after T004; T010 after the gate, before T011; T011 last.

## Implementation Strategy

About 2 hours, no split. MVP = T003-T006.

## Notes

- T008 also exports the fixture without its pressure through the map layout (songs without pressure keep their bytes with a map too); both SHA-256 constants are recorded by T010. Until then the test fails with the message 'the base SHA-256 values are not recorded yet'.
- The guitar notes are D1 and E3 (range 28..76, D1 out) so that key 24 belongs only to the moved kick.

## Phase 6: Convergence

- [X] T012 Record the two base-build SHA-256 values in `kBaseNoMap` and `kBaseNoPressureMapped` of tests/core_standalone/mcp_lanes_pressure_check.cpp:31-32 (with T010) per FR-003, SC-003 (both constants are filled, mcp_lanes_pressure_check.cpp:32-33; the run of the regex is T011, which is open)

Read on 2026-12-22 at a59145430c+79381ca09b (written, not built or run):

| Item | Code | Assertion |
|------|------|-----------|
| FR-001 | src/export/lane_export.cpp:258-266 `keyMapOf` (word entries first); :421-424 pressure key rewritten per part; :602 passes `from` | lane_pressure_check.cpp:72 (36 -> 24 with 40, 90), :78 `pressureFollows`, :92-95 word entries |
| FR-002 | lane_export.cpp:424 rewrites only keys found in the map | lane_pressure_check.cpp:74 (38 stays), :77 channel pressure stays, :80 snare lane keeps keys |
| FR-003 | lane_export.cpp:421 empty map without a note map, so the events are copied as before | lane_pressure_check.cpp:104-106; mcp_lanes_pressure_check.cpp:177-178 (base SHA, recorded by T012; the run is open: T011) |
| FR-004 | lanes_cli.cpp and export_tools.cpp both call `buildLaneSong` (unchanged) | mcp_lanes_pressure_check.cpp:149 (tool bytes == command bytes), :153 read back |
| FR-005 / SC-002 | - | lane_pressure_check.cpp:86 (PF-1); mcp_lanes_pressure_check.cpp:177 (PF-2), :199 (PF-3) |
| SC-001 | as FR-001 | lane_pressure_check.cpp:72-73, :101 (merged keys keep 3 events); mcp_lanes_pressure_check.cpp:153 |
| SC-003 | as FR-003 | existing core.lane_note_maps, core.lane_export, cli.lanes.export, cli.lanes.layouts in the regex; mcp_lanes_pressure_check.cpp:177-178 |
| AC-1 | lane_export.cpp:421-424 | lane_pressure_check.cpp:72-73; planted :86 |
| AC-2 | map, range and key switch on one layout | mcp_lanes_pressure_check.cpp:131-134 layout, :149, :153, :156 (key switch), :160 (1 out of range) |
| AC-3 | lane_export.cpp:421 | mcp_lanes_pressure_check.cpp:194-195 (no map; no pressure with a map) |

Constitution III: the change is in mg_core (src/export) and adds no Qt or network use.

T010/T012 record (2026-12-22): the base programs of fb5dd0b012 (MidiGenesis-tmp/studio-fb5dd0b012/bin, read only) ran the test's own commands once: `mgl compile` of tests/fixtures/lanes/pressure-kick.mgl and pressure-kick-quiet.mgl, `lanes copy industrial-26`, `lanes set --lane 1 --map 36=24`, `lanes set --lane 12 --range E1-E5 --switches 14:normal:Open:`, then `lanes export`. No map: e9a42fe6...ff3b0c; no pressure with the map: ad2e5a79...68d0d8; with pressure and the map: 45e000e3...10b836, whose kick track (read back) presses key 36 while its notes are on 24: the fault, shown on the base build. The test now makes its projects and layout with these commands (the person's way) instead of saving the session's score.
Lines of mcp_lanes_pressure_check.cpp after T012 (they replace those in the table above): layout by command :120-121; tool bytes == command bytes :140; read back :144; key switch :147; out of range :151; differs from the base build's wrong file :152; PF-2 :169; base SHA no map :177 and no pressure with the map :178; PF-3 :182.
