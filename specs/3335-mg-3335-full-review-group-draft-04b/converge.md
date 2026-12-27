# Converge: MG-3335 (2026-12-24)

Code read on feat/group-5-midi-export at 92af56082b: first look by the group 5 agent (step 5); the counting converge is another agent's.
Test runs: C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log (the 12 backlog.mg3335.* cases, cli.r7_smf and cli.group5_midi_export_e2e
Passed). Planted faults: plants-results.txt in the same folder; all four (rename-as-sound, pedal-hidden, marker-as-sound,
bytes-as-change) turned the cases RED. Outcome: gaps listed.

Entry point for every row (P): `midigenesis_ws studio smf diff --a A.mid --b B.mid --what layers --json`:
src/cli_ws/main.cpp:62 -> src/cli_ws/ws_cli.cpp:2752 studio::run -> src/cli/studio/studio_commands.cpp:292 addMusicInputCommands
-> src/cli/studio/studio_music_inputs.cpp:595 row "smf diff" -> :126 cmdSmfDiff -> :155-158 layers() -> src/midi/smf_layers.cpp:139.
Core tests (C) are `backlog.mg3335.<case>`, registered at tests/core/CMakeLists.txt:699-702, file tests/core_standalone/smf_layers_check.cpp.
They call doc::layers directly, not P; only cli.r7_smf (tests/cli/CMakeLists.txt:2744-2753, tests/cli/studio/smf/smf_cli.cmake) and
cli.group5_midi_export_e2e step 3 (tests/cli/group5_midi_export_e2e.cmake:50-55) run P itself.

| Item | (a) Entry point, code | (b) Registered test, assertion | (c) Result |
|---|---|---|---|
| FR-001 six layers | P; smf_layers.cpp:39-59 layerOf | C ac04_heard_seen :192-193 (every layer has a change); sequence number, channel prefix, port, SMPTE and sequencer meta types are not planted | met; other meta types untested |
| FR-002 layer outcome and outcome | P; smf_layers.cpp:279; studio_music_inputs.cpp:158, :178-179 | C ac01 :147, ac02 :157, ac05 :206; smf_cli.cmake:174-179 (outcome identical at P) | met |
| FR-003 all changes, stable order, bar and beat, scope file | P; smf_layers.cpp:271-276 sort, :125 placeTick, :305 scope | C ac01 :149 (bar 0 for names), ac04 :194-195 (bar, beat >= 1); the order itself is not asserted | met; order untested |
| FR-004 notes by (channel, pitch, start); length or velocity alone is changed | P; smf_layers.cpp:173-217 | C ac02_pitch :164 (1 lost + 1 added), ac08_transpose :227; no case changes only length or velocity | gap: `changed` note never tested |
| FR-005 bytes_identical, no file time | P; studio_music_inputs.cpp:156 (ba == bb), :60-65 fileRecord (name, sha256 only); smf_layers.cpp:287 | C ac05 :206; cli.r7_smf smf_cli.cmake:180-187 (no mtime key) | met |
| FR-006 other --what values unchanged | P with events, notes, maps | cli.r7_smf smf_cli.cmake:110-117 compares them as a subset of the MG-917 expected files, not byte for byte against a pre-change capture; `--what bogus` refused by the parameter check, :188-193 | gap: byte identity not proven |
| FR-007 no provider, no file written, Qt-free | row writesFiles false, studio_music_inputs.cpp:597; code in src/midi (mg_core) | no test asserts it for this command; the gate's Qt-free guards cover mg_core | met |
| SC-001 10 fixture pairs, planted counts | as above | C, 12 cases (ac01..ac10; ac06 is in cli.r7_smf); t2.log all Passed | met |
| SC-002 0 sounding for rename and marker loss | as above | C ac01 :147, ac03_markers_lost :171 | met |
| SC-003 MG-917 and MG-3334 outputs byte-identical | as FR-006 | cli.r7_smf subset only; test_smf_located (tests/qt/CMakeLists.txt:17-20 glob) is not in t2.log | gap: as FR-006; T001 box open |
| US1/AC1 rename and order | P | C ac01_rename :141-150 | met |
| US1/AC2 key and metre | P | C ac02_key_metre :151-158 (bar 1 beat 1) | met |
| US1/AC3 markers lost | P | C ac03_markers_lost :166-173 | met |
| US2/AC1 one pitch | P | C ac02_pitch :159-165; counts 2 changes (FR-004), the scenario says 1 | met by FR-004 |
| US2/AC2 pedal moved, transpose | P | C ac08_pedal :214-222, ac08_transpose :223-227 | met |
| US2/AC3 program names channel and both | P | C ac03_program :174-181, ac09 :228-235 | met |
| US2/AC4 tempo apart | P | C ac10_separate :236-243 | met |
| US3/AC1 heard and seen labels | P; smf_layers.cpp:142 | C ac04_heard_seen :182-198 | met |
| US4/AC1 re-encoded identical | P | C ac05_reencoded :199-207; at P: e2e step 3, group5_midi_export_e2e.cmake:50-55 | met |
| US4/AC2 file time | P | cli.r7_smf smf_cli.cmake:180-187 (ac06_file_time) | met |
| Edge: PPQ scaling, `exact: false` | P; smf_layers.cpp:102, :183 | no case uses another PPQ | gap: untested |
| Edge: mg:chord, mg:role, mg:key as notation | smf_layers.cpp:47-49 | no case | gap: untested |
| Edge: SysEx heard | smf_layers.cpp:56 | no case | gap: untested |
| Edge: one file unreadable | studio_music_inputs.cpp:133-136 | catalogue example :614 (exit 3) only; no layers case | gap: untested with layers |
| T009 catalogue | the row text names layers (:596, :599) | tests/resources/generated/reference/cli/command-catalog.md:25393 still lacks layers; interface-index.json not renewed | gap: T009 open |

Nothing is stored (FR-007), so no PATH/INPUT/SEES/STORED/KILL/NOT/TEST block applies. The step 6 kill of the group test is part-clip and covers nothing here.
The tasks T001, T009 and T010 are open.
