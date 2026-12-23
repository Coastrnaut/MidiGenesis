# Converge: MG-4064 (2026-12-22)

Code read on fix/recheck-import-1 (spec folder commit after d5a083e7d2). Tests ran from the shared build q-try-9ad061f557 and,
for the planted fault, from one slot-5 build of plant/recheck-import-1 92d62c1d3e (switch MG_PLANT_4064); logs
plant_none.log, plant_MG_PLANT_4064.log and q1.log in the slot 5 scratch folder. Outcome: tasks appended (T011, T012).

| Item | Met by (file:line or test, the assertion read) | Result |
|---|---|---|
| FR-001 octave word refused with the V: line, nothing written | src/mgl/abc_reader.cpp:393-398 (lower-case word ending +8/-8, bare or clef=, before the option checks); note_import_check.cpp checkOctaveClefAndHeaderPlace (a): six spellings, refusesOctave(r, "line 6") and !r.song; mgl_import_abc_clef.cmake:29-41 (exit 4, message, line 6, no .mgl) | met |
| FR-002 plain clef and layout words import as today | case (b): `treble`, `clef=bass` give the plan of `V:1`; mgl_import_abc_clef.cmake:43-50 (`V:1 treble` equals `V:1`) | partial: middle=, stafflines=, stem= and alto/tenor/perc/none not tested (T012) |
| FR-003 ABC header refusals name the line | abc_reader.cpp:269, :273, :277 (places set at M:, Q:, K:); note_import.cpp:108-117 placeHeader, applied at :126 and :132; case (d) M:4/3 "line 3,", (d2) Q:1/4=2 "line 4,"; cmake:53-62 | met for M: and Q:; K: untested (T012) |
| FR-003 note-list places | note_import.cpp:263-266 (labels /ppq, /meter, /tempo, /key); cases (e) "/meter: ", (e2) "/tempo: "; cmake:63-68 | partial: /key and /ppq untested (T012) |
| FR-004 size refusal before reading, exit 4, nothing written | src/cli/mgl_cli.cpp:1072-1084 (file_size before readInput, mgl.schema.too_large, cliExitCode = 4); cmake:70-76 (2 MiB: exit 4, message, no .mgl) | partial: the test cannot tell this check from importSong's later one with the same message (T011). The spec calls exit 4 "the validation exit code"; 4 is the Parse class (src/mgl/exit_codes.cpp), the number is what the spec and test require |
| FR-005 accepted imports keep their plan text | backlog.cap_0220.ac01 (all earlier ABC and note-list cases) and cli.mgl_import pass in q-try-9ad061f557 | met |
| FR-006 rules in docs and contract | docs/mgl/README.md:207-209; contracts/abc-clef-header-size.md | met |
| FR-007 offline, command-line test, planted bare-octave-ignored | cli.mgl_import_abc_clef_octave (tests/mgl/CMakeLists.txt:118-121); cmake:84-88 and case (c) | met |
| SC-001 5 of 5 spellings refused, 0 notes | case (a) (all five plus Treble-8); cmake for three of them | met |
| SC-002 2 of 2 plain clefs | case (b) | met |
| SC-003 M:4/3 line 3, meter [4,3] /meter | cases (d), (e); cmake:53-68 (exit 5: mgl.time.meter_range is the Validation class) | met |
| SC-004 2 MiB refused by size without reading; 1 MiB passes | cmake:70-82 | partial (T011) |
| SC-005 planted bare-octave-ignored refused | verdict cases; product fault in the planted build: backlog.cap_0220.ac01 failed ("V:1 treble-8 was not refused at line 6") and cli.mgl_import_abc_clef_octave failed; with no switch both passed | met |
| US1/AC1-AC4 | as FR-001, SC-001, SC-002 | met |
| US2/AC1, AC3 | as SC-003 | met |
| US2/AC2 Q: or K: | Q: met by (d2) and cmake:57-62; K: not tested | partial (T012) |
| US3/AC1, AC2 | as SC-004 | partial (T011) |
| Edges: Treble-8 | case (a) | met |
| Edges: K:C treble-8, JSON above the limit, missing file | not tested | gap (T012) |
| Constitution: Qt-free core, offline | src/mgl in mg_core, src/cli; no network | met |

The checklists of this id were ticked by script earlier on 22 December; a reader still has to judge them.
