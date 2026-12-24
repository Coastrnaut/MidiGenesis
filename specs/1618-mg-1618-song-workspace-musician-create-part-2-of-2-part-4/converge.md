# Converge: MG-1618 (2026-12-24)

Code read on feat/group-5-midi-export at 92af56082b: first look by the group 5 agent (step 5); the counting converge is another agent's.
Test runs: C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log (backlog.cap_0220.ac04_musicxml_import_round_trip and the musicxml area tests
Passed; the two XSD tests Skipped). The feature changed only tests/core_standalone/musicxml_import_check.cpp (commit 24962d46ff); no
product file. Planted faults: planted-MG-1618-empty-tracks and -export-empty-part are listed in plants.tsv:39-40 and
plants-rest.tsv:38-39 but have no line in plants-results.txt, so they were not run. Outcome: gaps listed.

Entry points (P), both reach the import reader:
- read only: `midigenesis validate SCORE.musicxml` prints `tracks=N`: src/cli/main.cpp:3922 -> :948 cmdValidate -> :951 loadScoreFile
  -> src/export/musicxml_import.cpp:922 -> :907 readMusicXml -> :339 readPart per part -> :543 `if (t.notes.empty()) return;`, :340 no_notes.
- stores a revision: `midigenesis_ws reimport DIR SCORE.musicxml`: src/cli_ws/ws_cli.cpp:2797 -> :1504 reimportMidi ->
  src/workspace/midi_reimport.cpp:73 readLegacy -> src/workspace/legacy_import.cpp:272 readMusicXml -> the same reader.
- export side of (a): src/export/package.cpp:530 `if (t.notes.empty()) continue;`.
Test (T): backlog.cap_0220.ac04_musicxml_import_round_trip, registered at tests/core/CMakeLists.txt:726 (function :715-718), mode
round_trip = roundTrip() + emptyParts() at musicxml_import_check.cpp:393. It calls readMusicXml directly, never P.

| Item | (a) Entry point, code | (b) Registered test, assertion | (c) Result |
|---|---|---|---|
| FR-001 no track without notes | P; musicxml_import_check.cpp is the only change; guard musicxml_import.cpp:543 | T :372, :379, :384 noEmptyTrack (:354-356) | met in the core; P not tested |
| FR-002 rest-only part left out, part order kept | P; :339, :543 | T (b) :374-379, (c) :380-384 (pitches 72 and 74); a rest-only part between two parts with notes is not tested | met; middle case untested |
| FR-003 all rests refused with musicxml.no_notes | P; musicxml_import.cpp:340 | core.musicxml_import_bad_files (CMakeLists.txt:728), musicxml_import_check.cpp:220, checked at :222-224; one part only, not several rest-only parts | met |
| FR-004 MG-1603 results unchanged (F1 >= 0.99, ties joined) | P | T roundTrip() :70-90 (:78 F1, :80 no tied note read as two) | met |
| FR-005 stored songs untouched | no product change (commit 24962d46ff touches one test file) | none needed | met |
| SC-001 0 empty tracks in both scores | as FR-001 | T (a)-(c), t2.log Passed | met |
| SC-002 planted fault makes the test fail | the plants of tasks.md | listed, not run (no line in plants-results.txt); tasks.md T006 open | gap: plants not run |
| SC-003 other MusicXML tests pass | P | core.musicxml_import_foreign, _bad_files, _limits, backlog.cap_0174.ac02_..., backlog.cap_0500b.ac01_... Passed in t2.log | met |
| US1/AC1 own export, 3 of 4 tracks back | export package.cpp:530, import :543 | T (a) :358-372 (names Lead, Chords, Drums) | met in the core; P not tested |
| US1/AC2 second part rests only | P | T (b) :374-379 | met in the core; P not tested |
| US1/AC3 every part rests only refused | P; :340 | as FR-003 | met |
| Edge: tie-joined part kept | musicxml_import.cpp:542 joinTies before :543 | T :80 (ties joined, track kept) | met |
| Edge: rest-only part first or in the middle | P | first: T (c) :380-384; middle: no case | gap: middle untested |

US1/AC1 and US1/AC2 store a song when the score is read through reimport:
```
PATH   command: midigenesis_ws reimport DIR two-part.musicxml (ws_cli.cpp:2797)
INPUT  a two-part score whose second part holds only rests
SEES   exit 0 and the reply with the new revision (ws_cli.cpp:1507-1512); the track count is not shown or checked by any test
STORED one new version of the song on the branch (the one before stays in history), with one track of notes
KILL   not tested: no kill after the revision is written; the group test's step 6 kills part-clip, not reimport
NOT    the same score with the rest-only part kept as a silent track (planted-MG-1618-empty-tracks, not run)
TEST   none through PATH; T (gate tier) calls readMusicXml directly
```
Result of the block: gap (no PATH test, no kill test, plant not run).

Tasks T006 (run the regexes and the plants) and T007 (report) are open.
