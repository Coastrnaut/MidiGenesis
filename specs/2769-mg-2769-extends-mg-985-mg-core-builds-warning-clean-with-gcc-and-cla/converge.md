# Converge: MG-2769 (2026-12-24)

Code read on feat/group-5-midi-export at 92af56082b: first look by the group 5 agent (step 5); the counting converge is
another agent's. Tests from the slot-6 Windows run C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log (158/159, the failing
cli.preview_response is not this id's). plants-results.txt in that folder holds no plant for this id. Outcome: gaps listed.

This id changes build settings, test programs and CI files only. It adds no CLI command, MCP tool or window action, and
nothing a person runs stores anything, so no seven-field block applies; cli.group5_midi_export_e2e does not cover it. Its
entry points are the build (`cmake --preset linux-gcc`) and developer commands; a check that lives only inside a test
program is written "not reached" below and counted as a gap, as the brief asks.

| Item | (a) Entry point, file:line | (b) Registered test, assertion | (c) Result |
|---|---|---|---|
| FR-001 core 0 GCC warnings, fatal in the Linux presets | build: CMakeLists.txt:70 (option, default OFF); CMakePresets.json:158 (linux-base ON); cmake/MidiGenesisCompilerFlags.cmake:96-100 (-Werror on GCC/Clang); src/CMakeLists.txt:75 (mg_platform), :93 (mg_core) | governance.r7_linux_presets (tests/governance/CMakeLists.txt:495-498); linux_presets_test.cmake:156-158 expects ON; Passed, t2.log:44 | met for the settings; 0 warnings: see SC-001 |
| FR-002 only -Wno-missing-field-initializers, now for GCC too | build: MidiGenesisCompilerFlags.cmake:61-65 (comment and flag) | build.core_warnings_fatal (tests/build.cmake:119-123); planted_clean case (core_warnings_fatal_test.cmake:69) | met |
| FR-003 the 8 other sites fixed, output unchanged | build: commit 8a1a58130b edits listening_draw.cpp, package.cpp, production_midi.cpp, utc_time.cpp, rhythm_grammar.cpp (size guard, :131), contextual_actions.cpp | output: core.r7_note_identity (tests/core/CMakeLists.txt:2331), regression.x1_census; Passed, t2.log:184, :36. That GCC no longer warns there is shown only by commit ad211f72b4 (a local WSL GCC 13.3 build), not by CI | met for output; warning count: see SC-001 |
| FR-004 warnings outside the core stay non-fatal | CMakePresets.json:157 keeps MIDIGENESIS_WARNINGS_AS_ERRORS OFF | governance.r7_linux_presets (as FR-001) | met |
| FR-005 every unlisted unstable sort, heap, priority_queue or unordered container reported | not reached: the rule lives in tests/core_standalone/r7_portable_source.h:620-757 and runs only in mg_core_tests (r7_linux_build_check.cpp:269) | core.unspecified_order (tests/core/CMakeLists.txt:2588-2589); planted cases r7_linux_build_check.cpp:136-141 (sort, push_heap, bare sort, unordered_map); Passed, t2.log:16 | gap: test-only by design (no product path) |
| FR-006 rows hold file, line, count and one of four reasons | as FR-005; list tests/core_standalone/order_sites.tsv | r7_portable_source.h:685-717 (reader, four reasons); r7_linux_build_check.cpp:145 (listed row passes) | met as a test; same entry gap as FR-005 |
| FR-007 malformed row, unknown reason, open-tie without id, stale row fail | as FR-005 | r7_linux_build_check.cpp:148 (stale), :149 (unknown reason), :150 (open-tie without id), :151 (missing column), :146 (count too small) | met as a test; same entry gap |
| FR-008 core.r7_note_identity writes a receipt, also on a mismatch | not reached: only the test program writes it (r7_note_identity_check.cpp:245, after the hashes and before the verdict) | core.r7_note_identity passes the receipt path (tests/core/CMakeLists.txt:2331); Passed, t2.log:184. No test reads the receipt that this run wrote | gap: test-only; receipt content not checked by a test |
| FR-009 comparison says "same" only for equal hashes, one commit, two or more platforms | developer command `cmake "-DRECEIPTS=a;b" -P tests/core_standalone/note_identity_receipts.cmake` (:59-96) | core.note_identity_receipts (tests/core/CMakeLists.txt:2598-2601); note_identity_receipts.cmake:175-176 (same), :177-178 (DIFF names cell and kind), :180-182 (one receipt, one platform, two commits refused), :183-188; Passed, t2.log:132 | met |
| FR-010 the three CI workflows keep the receipt | .github/workflows/linux-ci.yml:232, windows-ci.yml:353-358, macos-ci.yml:272-277 | no test; no CI run of this commit cited | gap: not shown in a CI run |
| FR-011 one real three-platform comparison kept as evidence | specs/2769-*/evidence/ does not exist; tasks.md T013 open ("pending") | none | gap: T013, comparison pending |
| FR-012 Windows outputs byte-identical | as FR-003 (output) | core.r7_note_identity, regression.x1_census (as FR-003) | met |
| SC-001 0 core warnings in the Linux CI build | the linux-gcc build | tasks.md T012 open; no evidence/linux-core-warnings.txt | gap: T012, no Linux CI log saved |
| SC-002 every found site has a reason; planted sites reported | as FR-005 | as FR-005 and FR-007 | met as a test; same entry gap |
| SC-003 3 receipts of one commit compared | as FR-011 | none | gap: as FR-011 |
| SC-004 0 pins and 0 goldens changed | as FR-012 | as FR-012 | met |
| US1/AC1 | as SC-001 | as SC-001 | gap: as SC-001 |
| US1/AC2 planted unused function fails and names the file | build: the flag functions of MidiGenesisCompilerFlags.cmake, used by a planted project (core_warnings_fatal_test.cmake:57, :113-116) | build.core_warnings_fatal; Passed on Windows (t2.log:26), where MSVC /WX makes it fail either way (:8, :113); the GCC branch runs only on Linux, and no run is cited | gap: GCC branch not shown |
| US1/AC3 | as FR-003 and FR-012 | as FR-012 | met |
| US2/AC1, US2/AC2, US2/AC3 | as FR-005, FR-007 | r7_linux_build_check.cpp:136-141, :148; core.unspecified_order Passed | met as a test; same entry gap |
| US3/AC1, AC2, AC3 | as FR-009 | note_identity_receipts.cmake:175-188 | met |
| US3/AC4 | as FR-011 | none | gap: as FR-011 |

Note: the spec says 40 hashes; since MG-1733 a receipt has 60 rows (note_identity_receipts.cmake:1-2, :96).
