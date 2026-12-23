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

- [ ] T010 [US3] After the gate ends: copy the batch P gate's `midigenesis.exe` (and its DLLs) out of the gate folder into the scratchpad, run `mgl compile tests/fixtures/lanes/pressure-kick.mgl` to a base.mgproj and `lanes export base.mgproj --layout industrial-26 --out base.mid`, and record its SHA-256 in T008's constant with a comment naming fb5dd0b012
- [ ] T011 Build `mg_core_tests midigenesis` through the build token (`--target`, -j 5) and run the CTest regex through the test pool; existing lane tests unchanged

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006; T007-T009 after T004; T010 after the gate, before T011; T011 last.

## Implementation Strategy

About 2 hours, no split. MVP = T003-T006.

## Notes

- T008 also exports the fixture without its pressure through the map layout (songs without pressure keep their bytes with a map too); both SHA-256 constants are recorded by T010. Until then the test fails with the message 'the base SHA-256 values are not recorded yet'.
- The guitar notes are D1 and E3 (range 28..76, D1 out) so that key 24 belongs only to the moved kick.
