# Tasks: MG-1618 MusicXML import never makes empty tracks

**CTest regex**: `^backlog\.cap_0220\.ac04_musicxml_import_round_trip$`
**Area regex**: `musicxml` (all MusicXML import and export tests, including `core.musicxml_import_foreign`, `_bad_files`, `_limits`,
`backlog.cap_0174.ac02_...`, `backlog.cap_0500b.ac01_...`). tests/ changes but no CMake file, so `ctest --preset agent-ninja-product` is also
run (rule 2c).

**Planted faults** (local, uncommitted, reverted before any commit; each must make the test fail):
- `planted-empty-tracks` (ledger fail text): in src/export/musicxml_import.cpp `readPart` remove `if (t.notes.empty()) return;` (line 528)
  -> the two-part scores import as two tracks, one without notes; checks (b), (c) and (d) fail.
- `planted-export-empty-part`: in src/export/package.cpp remove `if (t.notes.empty()) continue;` (line 424) together with
  `planted-empty-tracks` -> check (a) finds four tracks. (Alone it is caught by the import guard, which is the point of FR-001.)
- `planted-no-pitch`: make `readPart` skip every pitched note -> every part is empty, the import refuses with `musicxml.no_notes` and the
  MG-1603 round trip fails (FR-003 still refuses; FR-004 sees it).

## Phase 1: Setup

- [X] T001 Merge main into the slot branch; build Release with the build token (integ/rolling 8d6b3e0d23 merged in 6412f0231a; slot-6 build b2.log/b3.log, 2026-12-24)

## Phase 2: User Story 1 - Every imported track has notes (P1)

**Independent test**: the ledger test passes with the new checks; the planted faults make it fail.

- [X] T002 [US1] tests/core_standalone/musicxml_import_check.cpp: after `note()` (line 132) add `twoPartScore(first, second)`: the `scoreOf` header with `<score-part id="P1"><part-name>Horn</part-name></score-part><score-part id="P2"><part-name>Tacet</part-name></score-part>`, then `<part id="P1"><measure number="1"><attributes><divisions>1</divisions></attributes>` + first + `</measure></part>` and the same for P2 with second
- [X] T003 [US1] Same file, inside the anonymous namespace (before its closing brace at line 341): add `int emptyParts()` with (a) `gridSong()` plus a fourth track "Empty" (role Lead, channel 3, no notes): export, import, 3 tracks named Lead, Chords, Drums in order, each with notes; (b) `twoPartScore(note("C5", 4), "<note><rest/><duration>4</duration></note>")`: ok, 1 track, 1 note of pitch 72; (c) `twoPartScore(rest, note("D5", 4))`: ok, 1 track, its note pitch 74; (d) for every song read in (a)-(c), no track with `notes.empty()`; return 0 when all CHECKs pass (the file's CHECK macro returns 1 on failure)
- [X] T004 [US1] Same file, mode dispatch (line 345): `mode == "round_trip" ? roundTrip() + emptyParts() : ...`; update the header comment's `round_trip` line with "and no track without notes (MG-1618)"
- [X] T005 [US1] FR-003 (all-rests score refused with `musicxml.no_notes`) is already proven by `core.musicxml_import_bad_files` (line 209), which the area regex runs; no new check. If a check fails on main, fix src/export/musicxml_import.cpp in this feature (spec Assumptions) and report it (T002-T005: backlog.cap_0220.ac04_musicxml_import_round_trip and the musicxml area tests Passed in slot-6 at c93af93fd8, C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log; no fix needed)

## Phase 3: Polish

- [x] T006 Run the CTest regex, the area regex and `ctest --preset agent-ninja-product` through the test token; apply each planted fault, confirm the test fails, revert (ticked 2026-12-26 from the logs: the product guards in gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log (4909 passed, none failed, the feature's tests #212 and #3365 among them); each planted fault red as T008 records; green again after the plants: p32-clean "100% tests passed out of 6")
- [x] T007 Report (ticked 2026-12-26 with T008, as the outside closeout read of 2026-12-26 asked: the report is T008's record of the three plant logs)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007.

## Strategy

MVP is US1 (the whole feature). About 45 min; no split. Coverage only; Qt-free; offline; no provider, spend or metric rows; stored songs
unchanged.

## Gate 4c review (2026-12-25)

- T006 open: the regexes passed in gate 4c, but the planted faults were never run (no line in plants-results.txt; converge.md SC-002 gap). T007 open: no report recorded.

## Phase 4: Convergence

- [x] T008 Run planted-empty-tracks, planted-export-empty-part and planted-no-pitch against backlog.cap_0220.ac04_musicxml_import_round_trip and record each red result in plants-results.txt per SC-002 (missing) (ticked 2026-12-26 from the logs, recorded here instead of plants-results.txt: empty-tracks, spec-handover/MG-1618-plants-run-2026-12-24/planted-MG-1618-empty-tracks-ctest.log: "Test #202: backlog.cap_0220.ac04_musicxml_import_round_trip ...***Failed  Required regular expression not found"; export-empty-part, planted-MG-1618-export-empty-part-ctest.log: "Test #202: backlog.cap_0220.ac04_musicxml_import_round_trip ...***Exception: SegFault"; no-pitch, integration check join-r2/g8b at c2fe184ad3, 2026-12-26, p32-1618-pitch.log: "Test #212: backlog.cap_0220.ac04_musicxml_import_round_trip ...***Failed  Required regular expression not found. Regex=[musicxml_import_check round_trip: OK"; green again after the plants: p32-clean "100% tests passed out of 6")
- [x] T009 `midigenesis_ws reimport DIR two-part.musicxml` with a rest-only second part, on the real program: one version with one track of notes, once also when the program is killed right after the write (tests/cli/reimport_score_check.cpp, cli.mg1618_reimport_rest_only_part) per US1/AC1 (missing) (ticked 2026-12-26 from the log: cli.mg1618_reimport_rest_only_part "Passed", #3365, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; the test ends the real program after its write and finds one version; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T010 A rest-only part between two parts with notes keeps the other two in order (`emptyParts`, tests/core_standalone/musicxml_import_check.cpp) per Edge Cases (partial) (ticked 2026-12-26 from the log: backlog.cap_0220.ac04_musicxml_import_round_trip "Passed", #212, gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; the Horn, rest, Cello case is in emptyParts; confirmed by the outside closeout read of 2026-12-26, section B)
