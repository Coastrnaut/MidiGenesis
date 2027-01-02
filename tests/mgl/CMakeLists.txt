# Per-area test list: mgl (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# ---- MG-161 MGL CLI (headless; exact exit codes via tests/cli/mgl_expect.cmake; core-only builds run these too) ----
set(MG_MGL_OUT "${MG_CLI_OUT}/mgl")
file(MAKE_DIRECTORY "${MG_MGL_OUT}")
set(MG_MGL_FX "${MG_FIXTURE_DIR}/mgl")
function(mg_mgl_cli name expect args)
    add_test(NAME cli.mgl_${name} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DARGS=${args}" "-DEXPECT=${expect}" ${ARGN}
             -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
endfunction()
mg_mgl_cli(validate_ok 0 "mgl|validate|${MG_MGL_FX}/compile/reference.mgl" "-DREGEX=ok .*warnings=")
mg_mgl_cli(validate_json_ok 0 "mgl|validate|${MG_MGL_FX}/valid/reference_plan.json")
# MG-619: `mgl validate --lint` (exit 5 on lint errors, 0 with warnings only; plain validate unchanged).
mg_mgl_cli(lint_p0_round0 5 "mgl|validate|${MG_MGL_FX}/lint/p0/r0_01_ignition.mgl|--lint" "-DREGEX=lint.range.role_gate.*fix: ")
mg_mgl_cli(lint_p0_final 0 "mgl|validate|${MG_MGL_FX}/lint/p0/final_01_ignition.mgl|--lint" "-DREGEX=lint .* errors=0 warnings=0")
mg_mgl_cli(lint_warnings_only 0 "mgl|validate|${MG_MGL_FX}/lint/p1a/no_register_leads.mgl|--lint" "-DREGEX=lint.register.missing")
# MG-1258: this plan's KEYS register (B2..E4) is narrower than gv_ghost_variation needs, so validation's engine stage now
# refuses it (mgl.compile.engine_failed); the worst exit class wins: 6 (generation). The lint finding is still reported.
mg_mgl_cli(lint_json 6 "mgl|validate|${MG_MGL_FX}/lint/p0/r0_02_long_watch.mgl|--lint|--json" "-DREGEX=lint.register.engine_minimum.*rulesRun")
mg_mgl_cli(lint_invalid_plan 5 "mgl|validate|${MG_MGL_FX}/lint/p1a/duplicate_names.mgl|--lint" "-DREGEX=lint.names.duplicate")
mg_mgl_cli(lint_off_unchanged 0 "mgl|validate|${MG_MGL_FX}/lint/p0/r0_01_ignition.mgl" "-DREGEX=ok .*warnings=")
# MG-637: no-effect directives warn in `mgl validate` (exit 0) and in `mgl validate --lint` (lint.directive.no_effect).
mg_mgl_cli(directive_no_effect 0 "mgl|validate|${MG_MGL_FX}/directives/no_effect.mgl" "-DREGEX=warning mgl.compile.no_effect: harmony main: VOICING has no effect")
mg_mgl_cli(directive_no_effect_lint 0 "mgl|validate|${MG_MGL_FX}/directives/no_effect.mgl|--lint" "-DREGEX=warning lint.directive.no_effect: harmony main: CADENCE")
mg_mgl_cli(validate_parse_error 4 "mgl|validate|${MG_MGL_FX}/cli/parse_error.mgl" "-DREGEX=mgl.parse.")
mg_mgl_cli(validate_semantic_error 5 "mgl|validate|${MG_MGL_FX}/cli/semantic_error.mgl" "-DREGEX=mgl.sem.unknown_engine")
mg_mgl_cli(validate_missing_file 3 "mgl|validate|${MG_MGL_OUT}/does-not-exist.mgl")
mg_mgl_cli(usage_no_subcommand 2 "mgl")
mg_mgl_cli(usage_unknown_subcommand 2 "mgl|frobnicate")
mg_mgl_cli(usage_unknown_option 2 "mgl|validate|${MG_MGL_FX}/compile/reference.mgl|--frob")
mg_mgl_cli(format_check_canonical 0 "mgl|format|${MG_MGL_FX}/format/reference_plan.canonical.mgl|--check")
mg_mgl_cli(format_check_loose 5 "mgl|format|${MG_MGL_FX}/cli/loose.mgl|--check" "-DREGEX=not canonical")
mg_mgl_cli(format_json 0 "mgl|format|${MG_MGL_FX}/compile/reference.mgl|--json" "-DREGEX=mgl_version.: 1")
mg_mgl_cli(format_parse_error 4 "mgl|format|${MG_MGL_FX}/cli/parse_error.mgl")
mg_mgl_cli(format_out 0 "mgl|format|${MG_MGL_FX}/cli/loose.mgl|--out|${MG_MGL_OUT}/loose.canonical.mgl")
mg_mgl_cli(format_check_written 0 "mgl|format|${MG_MGL_OUT}/loose.canonical.mgl|--check")
set_tests_properties(cli.mgl_format_out PROPERTIES FIXTURES_SETUP mgl_formatted)
set_tests_properties(cli.mgl_format_check_written PROPERTIES FIXTURES_REQUIRED mgl_formatted)
mg_mgl_cli(compile_a 0 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl|--seed|7|--out|${MG_MGL_OUT}/a.mid|--project|${MG_MGL_OUT}/a.mgproj|--source-map|${MG_MGL_OUT}/a.map.json"
           "-DREGEX=wrote .* tracks=3 .* seed=7")
mg_mgl_cli(compile_b 0 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl|--seed|7|--out|${MG_MGL_OUT}/b.mid|--project|${MG_MGL_OUT}/b.mgproj")
set_tests_properties(cli.mgl_compile_a cli.mgl_compile_b PROPERTIES FIXTURES_SETUP mgl_compiled)
add_test(NAME cli.mgl_compile_deterministic_midi COMMAND ${CMAKE_COMMAND} -E compare_files "${MG_MGL_OUT}/a.mid" "${MG_MGL_OUT}/b.mid")
add_test(NAME cli.mgl_compile_deterministic_project COMMAND ${CMAKE_COMMAND} -E compare_files "${MG_MGL_OUT}/a.mgproj" "${MG_MGL_OUT}/b.mgproj")
set_tests_properties(cli.mgl_compile_deterministic_midi cli.mgl_compile_deterministic_project PROPERTIES FIXTURES_REQUIRED mgl_compiled)
mg_mgl_cli(compile_validates_midi 0 "validate|${MG_MGL_OUT}/a.mid")
mg_mgl_cli(decompile_midi 0 "mgl|decompile|${MG_MGL_OUT}/a.mid|--out|${MG_MGL_OUT}/a.decompiled.mgl")
mg_mgl_cli(decompile_project 0 "mgl|decompile|${MG_MGL_OUT}/a.mgproj|--notes|--json" "-DREGEX=patches")
set_tests_properties(cli.mgl_compile_validates_midi cli.mgl_decompile_midi cli.mgl_decompile_project PROPERTIES FIXTURES_REQUIRED mgl_compiled)
set_tests_properties(cli.mgl_decompile_midi PROPERTIES FIXTURES_SETUP mgl_decompiled)
mg_mgl_cli(validate_decompiled 0 "mgl|validate|${MG_MGL_OUT}/a.decompiled.mgl")
set_tests_properties(cli.mgl_validate_decompiled PROPERTIES FIXTURES_REQUIRED mgl_decompiled)
mg_mgl_cli(decompile_bad_midi 4 "mgl|decompile|${MG_MGL_FX}/cli/parse_error.mgl" "-DREGEX=mgl.decompile.midi")
mg_mgl_cli(compile_bad_seed 2 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl|--seed|abc|--out|${MG_MGL_OUT}/x.mid" "-DABSENT=${MG_MGL_OUT}/x.mid")
mg_mgl_cli(compile_missing_out 2 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl")
mg_mgl_cli(compile_semantic_error 5 "mgl|compile|${MG_MGL_FX}/cli/semantic_error.mgl|--out|${MG_MGL_OUT}/sem.mid" "-DABSENT=${MG_MGL_OUT}/sem.mid")
mg_mgl_cli(compile_refused_score 6 "mgl|compile|${MG_MGL_FX}/cli/refused_compile.mgl|--out|${MG_MGL_OUT}/refused.mid"
           "-DREGEX=mgl.compile.invalid_score" "-DABSENT=${MG_MGL_OUT}/refused.mid")
mg_mgl_cli(compile_unwritable 3 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl|--out|${MG_MGL_OUT}/no/such/dir/x.mid")
mg_mgl_cli(inspect 0 "mgl|inspect|${MG_MGL_FX}/transaction/project.mgl" "-DREGEX=engineCells.: 3")
mg_mgl_cli(inspect_semantic_error 5 "mgl|inspect|${MG_MGL_FX}/cli/semantic_error.mgl")
mg_mgl_cli(compile_with_base 0 "mgl|compile|${MG_MGL_FX}/compile/reference.mgl|--seed|8|--base|${MG_MGL_OUT}/a.mgproj|--out|${MG_MGL_OUT}/c.mid")
# MG-618: a failed hard gate lists its reasons and names the instrument range it used (D1 bass, PROGRAM 38: 28..67).
mg_mgl_cli(gate_d1_compile 0 "mgl|compile|${MG_MGL_FX}/gate/bass_d1.mgl|--out|${MG_MGL_OUT}/gate_d1.mid|--project|${MG_MGL_OUT}/gate_d1.mgproj"
           "-DREGEX=gate: fail .[0-9]+ reasons?.*gate.range.*BASS: note D1 .26.*synth_bass range E1..G4 .28..67, from PROGRAM 38.. REGISTER D1..D3")
mg_mgl_cli(gate_d1_analyze 0 "analyze|${MG_MGL_OUT}/gate_d1.mgproj" "-DREGEX=hardGatePassed.: false.*hardGateReasons.*28..67")
mg_mgl_cli(gate_e1_compile 0 "mgl|compile|${MG_MGL_FX}/gate/bass_e1.mgl|--out|${MG_MGL_OUT}/gate_e1.mid|--project|${MG_MGL_OUT}/gate_e1.mgproj"
           "-DREGEX=wrote " "-DNOTREGEX=gate: fail")
mg_mgl_cli(gate_e1_analyze 0 "analyze|${MG_MGL_OUT}/gate_e1.mgproj" "-DREGEX=hardGatePassed.: true" "-DNOTREGEX=hardGateReasons")
set_tests_properties(cli.mgl_gate_d1_compile PROPERTIES FIXTURES_SETUP mgl_gate_d1)
set_tests_properties(cli.mgl_gate_d1_analyze PROPERTIES FIXTURES_REQUIRED mgl_gate_d1)
set_tests_properties(cli.mgl_gate_e1_compile PROPERTIES FIXTURES_SETUP mgl_gate_e1)
set_tests_properties(cli.mgl_gate_e1_analyze PROPERTIES FIXTURES_REQUIRED mgl_gate_e1)
mg_mgl_cli(inspect_with_base 0 "mgl|inspect|${MG_MGL_FX}/compile/reference.mgl|--base|${MG_MGL_OUT}/a.mgproj" "-DREGEX=regenerate")
set_tests_properties(cli.mgl_compile_with_base cli.mgl_inspect_with_base PROPERTIES FIXTURES_REQUIRED mgl_compiled)
mg_mgl_cli(revision_missing_project 3 "mgl|revision|${MG_MGL_FX}/compile/reference.mgl|${MG_MGL_OUT}/no-such.mgproj")
# ---- MG-163 schema tooling: export, drift against the checked-in copies (line endings ignored), usage/I-O errors ----
mg_mgl_cli(schema_out 0 "mgl|schema|--out|${MG_MGL_OUT}/mgl-1.schema.json")
mg_mgl_cli(examples_out 0 "mgl|examples|--out|${MG_MGL_OUT}/model-reference.md")
set_tests_properties(cli.mgl_schema_out cli.mgl_examples_out PROPERTIES FIXTURES_SETUP mgl_schema_export)
add_test(NAME cli.mgl_schema_drift COMMAND ${CMAKE_COMMAND} -E compare_files --ignore-eol "${MG_MGL_OUT}/mgl-1.schema.json" "${PROJECT_SOURCE_DIR}/docs/mgl/mgl-1.schema.json")
add_test(NAME cli.mgl_examples_drift COMMAND ${CMAKE_COMMAND} -E compare_files --ignore-eol "${MG_MGL_OUT}/model-reference.md" "${PROJECT_SOURCE_DIR}/tests/resources/generated/reference/mgl/model-reference.md")
set_tests_properties(cli.mgl_schema_drift cli.mgl_examples_drift PROPERTIES FIXTURES_REQUIRED mgl_schema_export)
mg_mgl_cli(schema_stdout 0 "mgl|schema" "-DREGEX=urn:midigenesis:mgl:1")
mg_mgl_cli(schema_usage 2 "mgl|schema|extra")
mg_mgl_cli(examples_flag_usage 2 "mgl|examples|--json")
mg_mgl_cli(examples_unwritable 3 "mgl|examples|--out|${MG_MGL_OUT}/no/such/dir/reference.md")
# ---- MG-164 coverage matrix: export and drift against the checked-in copy ----
mg_mgl_cli(coverage_out 0 "mgl|coverage|--out|${MG_MGL_OUT}/coverage-matrix.md")
set_tests_properties(cli.mgl_coverage_out PROPERTIES FIXTURES_SETUP mgl_coverage_export)
add_test(NAME cli.mgl_coverage_drift COMMAND ${CMAKE_COMMAND} -E compare_files --ignore-eol "${MG_MGL_OUT}/coverage-matrix.md" "${PROJECT_SOURCE_DIR}/tests/resources/generated/reference/mgl/coverage-matrix.md")
set_tests_properties(cli.mgl_coverage_drift PROPERTIES FIXTURES_REQUIRED mgl_coverage_export)
mg_mgl_cli(coverage_usage 2 "mgl|coverage|extra")
# ---- MG-165 corpus: one five-minute song reproduced through the shipped executable (also in the core-only build) ----
mg_mgl_cli(corpus_validate_song 0 "mgl|validate|${MG_MGL_FX}/corpus/songs/jazz_late_set.mgl" "-DREGEX=warnings=0")
mg_mgl_cli(corpus_song_a 0 "mgl|compile|${MG_MGL_FX}/corpus/songs/jazz_late_set.mgl|--seed|1|--out|${MG_MGL_OUT}/corpus_a.mid")
mg_mgl_cli(corpus_song_b 0 "mgl|compile|${MG_MGL_FX}/corpus/songs/jazz_late_set.mgl|--seed|1|--out|${MG_MGL_OUT}/corpus_b.mid")
set_tests_properties(cli.mgl_corpus_song_a cli.mgl_corpus_song_b PROPERTIES FIXTURES_SETUP mgl_corpus_song)
add_test(NAME cli.mgl_corpus_reproduce COMMAND ${CMAKE_COMMAND} -E compare_files "${MG_MGL_OUT}/corpus_a.mid" "${MG_MGL_OUT}/corpus_b.mid")
set_tests_properties(cli.mgl_corpus_reproduce PROPERTIES FIXTURES_REQUIRED mgl_corpus_song)
# ---- MG-166 robustness: CLI fuzz campaign over corpus exercises (seeded; zero findings), usage and I/O errors ----
mg_mgl_cli(fuzz_corpus 0 "mgl|fuzz|--seed|5|--iterations|80|${MG_MGL_FX}/corpus/exercises/ex02_chord_loop.mgl|${MG_MGL_FX}/corpus/exercises/ex08_phrase_track.mgl|${MG_MGL_FX}/valid/reference_plan.json"
           "-DREGEX=\"findings\": 0")
mg_mgl_cli(fuzz_usage 2 "mgl|fuzz")
mg_mgl_cli(fuzz_bad_iterations 2 "mgl|fuzz|--iterations|lots|${MG_MGL_FX}/corpus/exercises/ex02_chord_loop.mgl")
mg_mgl_cli(fuzz_missing_input 3 "mgl|fuzz|${MG_MGL_OUT}/no-such-plan.mgl")
add_test(NAME cli.mgl_patch_flow COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DPLAN=${MG_MGL_FX}/compile/reference.mgl"
         "-DDIR=${MG_MGL_OUT}/patch_flow" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_patch_flow.cmake")
# MG-1600: ABC tunes and JSON note lists import through the MGL loader and compiler; refused values keep the MGL code.
add_test(NAME cli.mgl_import COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${MG_MGL_OUT}/import"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_import.cmake")
# MG-4063: the first empty line after K: ends an ABC tune; text after it is named, never read; a second X: is refused.
add_test(NAME cli.mgl_import_abc_text_after_tune COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
         "-DDIR=${MG_MGL_OUT}/import_abc_end" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_import_abc_end.cmake")
set_tests_properties(cli.mgl_import_abc_text_after_tune PROPERTIES PASS_REGULAR_EXPRESSION "mgl_import_abc_end: OK" TIMEOUT 120)
# MG-4064: ABC octave clefs refused in both spellings, header refusals with their place, the size checked before reading.
add_test(NAME cli.mgl_import_abc_clef_octave COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
         "-DDIR=${MG_MGL_OUT}/import_abc_clef" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_import_abc_clef.cmake")
set_tests_properties(cli.mgl_import_abc_clef_octave PROPERTIES PASS_REGULAR_EXPRESSION "mgl_import_abc_clef: OK" TIMEOUT 120)
# MG-3764: `mgl decompile` keeps one track per song track; --overlap-lanes gives the MG-665 lanes, named (specs/3764-*).
add_test(NAME cli.mgl_decompile_overlap COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${MG_MGL_OUT}/decompile_overlap"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_decompile_overlap.cmake")
set_tests_properties(cli.mgl_decompile_overlap PROPERTIES PASS_REGULAR_EXPRESSION "cli.mgl_decompile_overlap: OK" TIMEOUT 300)
# MG-2628: a plan compiled with a PICKUP decompiles back to PICKUP, from the project and the MIDI file, losslessly.
add_test(NAME backlog.r8_355.ac02 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${MG_MGL_OUT}/decompile_pickup_mg2628"
         "-DPLAN=${MG_FIXTURE_DIR}/r6_decompile_overlap/pickup.mgl" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_decompile_pickup_mg2628.cmake")
set_tests_properties(backlog.r8_355.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "backlog.r8_355.ac02: OK" TIMEOUT 300)
mg_test_program(mg_core_tests note_import_check core_standalone/note_import_check.cpp)
target_link_libraries(note_import_check PRIVATE mg_core)
mg_apply_flags(note_import_check)
add_test(NAME backlog.cap_0220.ac01_abc_json_import_via_mgl COMMAND mg_core_tests note_import_check)
set_tests_properties(backlog.cap_0220.ac01_abc_json_import_via_mgl PROPERTIES PASS_REGULAR_EXPRESSION "note_import_check: OK")
# MG-1398: a project compiled from a plan decompiles to that plan; --notes and edited songs give the exact-note plan.
add_test(NAME mgl.decompile.plan_level_roundtrip COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
         "-DPLAN=${MG_MGL_FX}/compile/reference.mgl" "-DDIR=${MG_MGL_OUT}/plan_level" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_plan_level_roundtrip.cmake")
# MG-1396: the genre of a plan is checked, recorded in the project and compared with a brief; MG-3763: it fills open tracks.
add_test(NAME mgl.genre.kept_and_checked COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${MG_MGL_OUT}/genre"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_genre.cmake")
# MG-1959: STYLE is recorded; `mgl validate --brief` refuses a GENRE or STYLE that contradicts the brief genre.
add_test(NAME mgl.genre_style_field COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFX=${MG_MGL_FX}/mg1959"
         "-DDIR=${MG_MGL_OUT}/genre_style" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_genre_style.cmake")
set_tests_properties(mgl.genre_style_field PROPERTIES PASS_REGULAR_EXPRESSION "mgl_genre_style: OK" TIMEOUT 300)
# MG-1978: `mgl validate --brief` warns when the plan length is outside the brief duration tolerance.
add_test(NAME cli.mgl_validate_brief_duration COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFX=${MG_MGL_FX}/mg1978"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_validate_brief_duration.cmake")
set_tests_properties(cli.mgl_validate_brief_duration PROPERTIES PASS_REGULAR_EXPRESSION "mgl_validate_brief_duration: OK" TIMEOUT 300)
# MG-2238: the text output and the lint JSON quote the offending text; the plain JSON stays equal to MCP (MG-2369).
add_test(NAME cli.mgl_validate_quote COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFX=${MG_MGL_FX}/mg2238"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_validate_quote.cmake")
set_tests_properties(cli.mgl_validate_quote PROPERTIES PASS_REGULAR_EXPRESSION "mgl_validate_quote: OK" TIMEOUT 300)
# MG-1424: TUNING names a tuning table; the exported MIDI plays it with pitch bends (Qt-free).
mg_test_program(mg_core_tests tuning_table_check core_standalone/tuning_table_check.cpp)
target_link_libraries(tuning_table_check PRIVATE mg_core)
mg_apply_flags(tuning_table_check)
add_test(NAME mgl.tuning_table.realised COMMAND mg_core_tests tuning_table_check realised "${MG_MGL_FX}/mg1424/edo19.mgl")
set_tests_properties(mgl.tuning_table.realised PROPERTIES PASS_REGULAR_EXPRESSION "tuning_table_check realised: OK")
add_test(NAME mgl.tuning_table.refused COMMAND mg_core_tests tuning_table_check refused)
set_tests_properties(mgl.tuning_table.refused PROPERTIES PASS_REGULAR_EXPRESSION "tuning_table_check refused: OK")
add_test(NAME mgl.tuning_table.no_table_same_bytes COMMAND mg_core_tests tuning_table_check same_bytes "${CMAKE_CURRENT_SOURCE_DIR}/r6/mgl/versions-v3/manifest.json")
set_tests_properties(mgl.tuning_table.no_table_same_bytes PROPERTIES PASS_REGULAR_EXPRESSION "tuning_table_check same_bytes: OK")
# MG-3763: GENRE fills the engine and instrument of open tracks, with one note per fill (Qt-free).
mg_test_program(mg_core_tests mgl_genre_defaults_check core_standalone/mgl_genre_defaults_check.cpp)
target_link_libraries(mgl_genre_defaults_check PRIVATE mg_core)
mg_apply_flags(mgl_genre_defaults_check)
add_test(NAME core.mgl_genre_defaults_mg3763 COMMAND mg_core_tests mgl_genre_defaults_check)
set_tests_properties(core.mgl_genre_defaults_mg3763 PROPERTIES PASS_REGULAR_EXPRESSION "mgl_genre_defaults_check: OK")
# MG-1401: no plan construct is accepted with a note-level report only (FOLLOW, THEME beside ENGINE, unplaced PHRASE warn).
mg_test_program(mg_core_tests no_silent_recorded_only_check core_standalone/no_silent_recorded_only_check.cpp)
target_link_libraries(no_silent_recorded_only_check PRIVATE mg_core)
mg_apply_flags(no_silent_recorded_only_check)
add_test(NAME mgl.compile.no_silent_recorded_only COMMAND mg_core_tests no_silent_recorded_only_check)
set_tests_properties(mgl.compile.no_silent_recorded_only PROPERTIES PASS_REGULAR_EXPRESSION "no_silent_recorded_only_check: OK" TIMEOUT 300)
# MG-1393: channel pressure, poly pressure and an MPE part of a plan in the written MIDI file, and their report.
mg_test_program(mg_core_tests mgl_pressure_check core_standalone/mgl_pressure_check.cpp)
target_link_libraries(mgl_pressure_check PRIVATE mg_core mg_test_harness)
target_include_directories(mgl_pressure_check PRIVATE "${MG_TEST_HARNESS_DIR}")
mg_apply_flags(mgl_pressure_check)
add_test(NAME backlog.cap_0103.ac01_express_pressure_mpe_mgl COMMAND mg_core_tests mgl_pressure_check "${CMAKE_SOURCE_DIR}/docs/mgl/README.md")
set_tests_properties(backlog.cap_0103.ac01_express_pressure_mpe_mgl PROPERTIES PASS_REGULAR_EXPRESSION "mgl_pressure_check: OK")
# MG-1518, MG-1409, MG-1478: words of a plan that are heard. Written and compiled, not run.
# MG-5166: bIII, bVI and bVII in a minor key are warned of, with the numeral that is probably meant.
mg_test_program(mg_core_tests mg5166_lowered_numeral_check core_standalone/mg5166_lowered_numeral_check.cpp)
target_link_libraries(mg5166_lowered_numeral_check PRIVATE mg_core)
mg_apply_flags(mg5166_lowered_numeral_check)
add_test(NAME mgl.harm.flat_on_lowered COMMAND mg_core_tests mg5166_lowered_numeral_check)
set_tests_properties(mgl.harm.flat_on_lowered PROPERTIES PASS_REGULAR_EXPRESSION "mg5166_lowered_numeral_check: OK" TIMEOUT 120)
mg_test_program(mg_core_tests mgl_heard_words_check core_standalone/mgl_heard_words_check.cpp)
target_link_libraries(mgl_heard_words_check PRIVATE mg_core)
mg_apply_flags(mgl_heard_words_check)
add_test(NAME backlog.cap_0172.ac02_mgl_voicing_drop2_realised COMMAND mg_core_tests mgl_heard_words_check voicing)
set_tests_properties(backlog.cap_0172.ac02_mgl_voicing_drop2_realised PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check voicing: OK")
# MG-5068: the VOICING text of docs/mgl/grammar.md agrees with the program.
add_test(NAME mgl.grammar.voicing_page COMMAND mg_core_tests mgl_heard_words_check voicing_page "${PROJECT_SOURCE_DIR}")
set_tests_properties(mgl.grammar.voicing_page PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check voicing_page: OK")
add_test(NAME backlog.cap_0172.ac02_voicing_change_announced COMMAND mg_core_tests mgl_heard_words_check announce)
set_tests_properties(backlog.cap_0172.ac02_voicing_change_announced PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check announce: OK")
add_test(NAME mgl.motif.diatonic_transpose COMMAND mg_core_tests mgl_heard_words_check diatonic)
set_tests_properties(mgl.motif.diatonic_transpose PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check diatonic: OK")
add_test(NAME mgl.motif.out_of_key_named COMMAND mg_core_tests mgl_heard_words_check out_of_key)
set_tests_properties(mgl.motif.out_of_key_named PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check out_of_key: OK")
add_test(NAME mgl.theme.anacrusis_without_patch COMMAND mg_core_tests mgl_heard_words_check upbeat)
set_tests_properties(mgl.theme.anacrusis_without_patch PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check upbeat: OK")
add_test(NAME mgl.theme.upbeat_sections COMMAND mg_core_tests mgl_heard_words_check upbeat_sections)
set_tests_properties(mgl.theme.upbeat_sections PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check upbeat_sections: OK")
add_test(NAME mgl.theme.upbeat_without_room COMMAND mg_core_tests mgl_heard_words_check upbeat_without_room)
set_tests_properties(mgl.theme.upbeat_without_room PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check upbeat_without_room: OK")
add_test(NAME backlog.cap_0172.ac03_mgl_velocity_curve_realised COMMAND mg_core_tests mgl_heard_words_check velocity_curve)
set_tests_properties(backlog.cap_0172.ac03_mgl_velocity_curve_realised PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check velocity_curve: OK")
add_test(NAME mgl.automation.cc_exported COMMAND mg_core_tests mgl_heard_words_check controller_curve)
set_tests_properties(mgl.automation.cc_exported PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check controller_curve: OK")
add_test(NAME backlog.cap_0108.ac01_control_attribute_bar_level COMMAND mg_core_tests mgl_heard_words_check bar_level)
set_tests_properties(backlog.cap_0108.ac01_control_attribute_bar_level PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check bar_level: OK")
add_test(NAME backlog.cap_0108.ac02_declare_intended_range_drum_map_lock COMMAND mg_core_tests mgl_heard_words_check promises)
set_tests_properties(backlog.cap_0108.ac02_declare_intended_range_drum_map_lock PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check promises: OK")
add_test(NAME backlog.cap_0108.ac03_separate_scale_vocabulary_key_mode COMMAND mg_core_tests mgl_heard_words_check scale)
set_tests_properties(backlog.cap_0108.ac03_separate_scale_vocabulary_key_mode PROPERTIES PASS_REGULAR_EXPRESSION "mgl_heard_words_check scale: OK")
# MG-1400: a theme written in 4/4 (THEME item METER) fits the bars of a 3/4 section.
mg_test_program(mg_core_tests mgl_theme_meter_check core_standalone/mgl_theme_meter_check.cpp)
target_link_libraries(mgl_theme_meter_check PRIVATE mg_core)
mg_apply_flags(mgl_theme_meter_check)
add_test(NAME mgl.theme.remeter_3_4 COMMAND mg_core_tests mgl_theme_meter_check)
set_tests_properties(mgl.theme.remeter_3_4 PROPERTIES PASS_REGULAR_EXPRESSION "mgl_theme_meter_check: OK")
# C++ bundle oracle since MG-861.
add_test(NAME oracle.cli_bundle COMMAND mg_oracle_bundle "${MG_CLI_OUT}/Composition_cli")
set_tests_properties(oracle.cli_bundle PROPERTIES FIXTURES_REQUIRED cli_bundle)
# MG-127: e2e.reference_song moved to tests/oracles/stats/Register.cmake (C++ oracle, MG-863).

# MG-130/MG-131: visual interchange sample adapter over the checked-in v1 fixture and over the reference audiovisual
# export written by test_visual (C++ mg_oracle_visual since MG-861, plan item 286).
add_test(NAME oracle.visual_fixture COMMAND mg_oracle_visual fixture "${MG_FIXTURE_DIR}/visual_events_v1.json")
set_tests_properties(oracle.visual_fixture PROPERTIES PASS_REGULAR_EXPRESSION "fixture ok: v1 ")
if(MIDIGENESIS_BUILD_QT)
    set_tests_properties(test_visual PROPERTIES FIXTURES_SETUP visual_av)
    add_test(NAME oracle.visual_av COMMAND mg_oracle_visual av "${CMAKE_BINARY_DIR}/artifacts/AV_ref")
    set_tests_properties(oracle.visual_av PROPERTIES FIXTURES_REQUIRED visual_av PASS_REGULAR_EXPRESSION "av ok: ")
    add_test(NAME oracle.visual_av_delayed COMMAND mg_oracle_visual av "${CMAKE_BINARY_DIR}/artifacts/AV_ref_delayed")
    set_tests_properties(oracle.visual_av_delayed PROPERTIES FIXTURES_REQUIRED visual_av PASS_REGULAR_EXPRESSION "av ok: ")
endif()

# MG-665: lossless decompile of same-pitch overlapping notes (overflow lanes). Qt-free (every preset).
mg_test_program(mg_core_tests mgl_r6_decompile_overlap_check core_standalone/mgl_r6_decompile_overlap_check.cpp)
target_link_libraries(mgl_r6_decompile_overlap_check PRIVATE mg_core)
mg_apply_flags(mgl_r6_decompile_overlap_check)
add_test(NAME mgl.r6_decompile_overlap_lossless COMMAND mg_core_tests mgl_r6_decompile_overlap_check "${MG_FIXTURE_DIR}")
set_tests_properties(mgl.r6_decompile_overlap_lossless PROPERTIES PASS_REGULAR_EXPRESSION "mgl_r6_decompile_overlap_check: OK")
# MG-1403 (AC-5): DENSITY and section ENERGY that cannot change a note are warned as having no effect (Qt-free).
mg_test_program(mg_core_tests mgl_density_energy_no_effect_mg1403_check core_standalone/mgl_density_energy_no_effect_mg1403_check.cpp)
target_link_libraries(mgl_density_energy_no_effect_mg1403_check PRIVATE mg_core)
mg_apply_flags(mgl_density_energy_no_effect_mg1403_check)
add_test(NAME mgl.validate.density_drum_energy_no_effect COMMAND mg_core_tests mgl_density_energy_no_effect_mg1403_check)
set_tests_properties(mgl.validate.density_drum_energy_no_effect PROPERTIES PASS_REGULAR_EXPRESSION "mgl_density_energy_no_effect_mg1403_check: OK" TIMEOUT 300)
# MG-1963: a bar split unequally by its chords (C 3 beats + G 1 beat) decompiles to `C C C G` and compiles back (Qt-free).
mg_test_program(mg_core_tests mgl_decompile_two_chords_check core_standalone/mgl_decompile_two_chords_check.cpp)
target_link_libraries(mgl_decompile_two_chords_check PRIVATE mg_core)
mg_apply_flags(mgl_decompile_two_chords_check)
add_test(NAME mgl.decompile_two_chords COMMAND mg_core_tests mgl_decompile_two_chords_check)
set_tests_properties(mgl.decompile_two_chords PROPERTIES PASS_REGULAR_EXPRESSION "mgl_decompile_two_chords_check: OK")
# MG-665: the existing MG-158 decompile suite under its R6 name (the test_mgl_decompiler binary; Qt builds only).
if(MIDIGENESIS_BUILD_QT)
    add_test(NAME mgl.decompile COMMAND mg_qt_tests test_mgl_decompiler)
    set_tests_properties(mgl.decompile PROPERTIES ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-831 (plan item 255, RP-178 F4-04): a PICKUP sounds where the guide says (reference example, mgl.compile.pickup_empty) and the
# published model reference shows PATCH on bar 0. Qt-free (mg_core only).
foreach(_mg831 r6_mgl_pickup_sounds:pickup_check r6_model_reference_pickup:reference_check)
    string(REPLACE ":" ";" _mg831 "${_mg831}")
    list(GET _mg831 0 _mg831_prog)
    list(GET _mg831 1 _mg831_src)
    mg_test_program(mg_core_tests ${_mg831_prog} "${PROJECT_SOURCE_DIR}/tests/r6/mgl_parity/${_mg831_src}.cpp")
    target_link_libraries(${_mg831_prog} PRIVATE mg_core)
    mg_apply_flags(${_mg831_prog})
endforeach()
add_test(NAME core.r6_mgl_pickup_sounds COMMAND mg_core_tests r6_mgl_pickup_sounds)
add_test(NAME docs.r6_model_reference_pickup COMMAND mg_core_tests r6_model_reference_pickup "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_mgl_pickup_sounds PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_pickup_sounds: OK" TIMEOUT 300)
set_tests_properties(docs.r6_model_reference_pickup PROPERTIES PASS_REGULAR_EXPRESSION "r6_model_reference_pickup: OK" TIMEOUT 300)

# MG-724: machine-readable MGL grammar generated from one Qt-free table (mg_core only; every preset).
#   core.r6_mgl_grammar_export      in-process export check + `midigenesis mgl grammar` CLI cases (script driver)
#   core.r6_mgl_grammar_conformance grammar table vs lexer keywords, parser sentences, AST, codes, R6-004 songs
#   governance.r6_mgl_grammar_fresh committed docs/mgl/grammar/* equal the export; superseded docs point to it
foreach(_mg724 r6_mgl_grammar_export_check:export_check r6_mgl_grammar_conformance:conformance_check r6_mgl_grammar_fresh:fresh_check)
    string(REPLACE ":" ";" _mg724 "${_mg724}")
    list(GET _mg724 0 _mg724_prog)
    list(GET _mg724 1 _mg724_src)
    mg_test_program(mg_core_tests ${_mg724_prog} "${PROJECT_SOURCE_DIR}/tests/r6/mgl/grammar/${_mg724_src}.cpp")
    target_link_libraries(${_mg724_prog} PRIVATE mg_core)
    mg_apply_flags(${_mg724_prog})
endforeach()
add_test(NAME core.r6_mgl_grammar_export COMMAND ${CMAKE_COMMAND} "-DRUNNER=$<TARGET_FILE:mg_core_tests>"
         "-DCLI=$<TARGET_FILE:midigenesis>" "-DWORK=${CMAKE_BINARY_DIR}/r6_mgl_grammar_export"
         -P "${PROJECT_SOURCE_DIR}/tests/r6/mgl/grammar/export_cli.cmake")
add_test(NAME core.r6_mgl_grammar_conformance COMMAND mg_core_tests r6_mgl_grammar_conformance "${PROJECT_SOURCE_DIR}")
add_test(NAME governance.r6_mgl_grammar_fresh COMMAND mg_core_tests r6_mgl_grammar_fresh "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_mgl_grammar_export PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_grammar_export: OK" TIMEOUT 300)
set_tests_properties(core.r6_mgl_grammar_conformance PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_grammar_conformance: OK" TIMEOUT 300)
set_tests_properties(governance.r6_mgl_grammar_fresh PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_grammar_fresh: OK" TIMEOUT 300)

# MG-3792: core.mgl_guide_examples_lint. Every complete MGL guide example (README.md, docs without docs/lab, the example song) and
# the lint-clean model reference have no plan-check or lint warning; the frozen reference has exactly its known ones; a planted
# sustained-pad collision in a guide example is reported. Qt-free.
mg_test_program(mg_core_tests mgl_guide_examples_lint_check "${CMAKE_CURRENT_SOURCE_DIR}/mgl/guide_examples_lint_check.cpp")
target_link_libraries(mgl_guide_examples_lint_check PRIVATE mg_core)
mg_apply_flags(mgl_guide_examples_lint_check)
add_test(NAME core.mgl_guide_examples_lint COMMAND mg_core_tests mgl_guide_examples_lint_check "${PROJECT_SOURCE_DIR}")
# backlog.r8_451.ac02 (MG-2724): the same check, whose frozen list has no lint.theme.bar_sum for the pickup example.
add_test(NAME backlog.r8_451.ac02 COMMAND mg_core_tests mgl_guide_examples_lint_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.mgl_guide_examples_lint backlog.r8_451.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mgl_guide_examples_lint_check: OK" TIMEOUT 300)
# MG-3809: mgl.served_guide_examples_lint_clean. The text `midigenesis mgl examples` writes, the MCP guide resource and the guide in the
# MCP prompt learn_mgl are one text whose examples have no plan-check or lint warning; old plan prompts keep the older one. Qt-free.
mg_test_program(mg_core_tests served_guide_examples_check "${CMAKE_CURRENT_SOURCE_DIR}/mgl/served_guide_examples_check.cpp")
target_link_libraries(served_guide_examples_check PRIVATE mg_mcp)
mg_apply_flags(served_guide_examples_check)
add_test(NAME mgl.served_guide_examples_lint_clean COMMAND mg_core_tests served_guide_examples_check "${MG_MGL_OUT}/model-reference.md")
set_tests_properties(mgl.served_guide_examples_lint_clean PROPERTIES FIXTURES_REQUIRED mgl_schema_export TIMEOUT 300)
# MG-2708: the preview of an offered fix, the typed counterexamples of a repair turn, and four properties of the fixes with a test
# and a planted fault each. Qt-free and offline.
foreach(_check fix_preview_check repair_counterexamples_check fix_separate_checks)
    mg_test_program(mg_core_tests ${_check} "${CMAKE_CURRENT_SOURCE_DIR}/mgl/${_check}.cpp")
    target_link_libraries(${_check} PRIVATE mg_core)
    mg_apply_flags(${_check})
endforeach()
add_test(NAME mgl.fix_preview COMMAND mg_core_tests fix_preview_check)
add_test(NAME mgl.repair_counterexamples COMMAND mg_core_tests repair_counterexamples_check)
add_test(NAME mgl.fix_safety COMMAND mg_core_tests fix_separate_checks safety "${MG_MGL_FX}/corpus")
add_test(NAME mgl.fix_old_errors_unchanged COMMAND mg_core_tests fix_separate_checks unchanged "${MG_MGL_FX}/corpus")
add_test(NAME mgl.fix_corpus_unharmed COMMAND mg_core_tests fix_separate_checks corpus "${MG_MGL_FX}/corpus")
add_test(NAME mgl.fix_formatter_shrink COMMAND mg_core_tests fix_separate_checks shrink "${MG_MGL_FX}/corpus")
add_test(NAME cli.mgl_fix_preview COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DPLAN=${MG_MGL_FX}/cli/fix_preview.mgl"
         "-DWORK=${MG_MGL_OUT}/fix_preview" -P "${CMAKE_CURRENT_SOURCE_DIR}/mgl/fix_preview_cli.cmake")
set_tests_properties(mgl.fix_preview mgl.repair_counterexamples mgl.fix_safety mgl.fix_old_errors_unchanged mgl.fix_corpus_unharmed
                     mgl.fix_formatter_shrink cli.mgl_fix_preview PROPERTIES TIMEOUT 300)
# MG-2591 AC-4: core.mgl_lint_purity. The plan lint is a pure function: canonical text unchanged, equal reports twice and in
# forward and reverse call order, over every parsing lint and register-planner fixture. Qt-free (mg_core only).
mg_test_program(mg_core_tests mgl_lint_purity_check "${CMAKE_CURRENT_SOURCE_DIR}/mgl/lint_purity_check.cpp")
target_link_libraries(mgl_lint_purity_check PRIVATE mg_core)
mg_apply_flags(mgl_lint_purity_check)
add_test(NAME core.mgl_lint_purity COMMAND mg_core_tests mgl_lint_purity_check "${MG_FIXTURE_DIR}/mgl")
set_tests_properties(core.mgl_lint_purity PROPERTIES PASS_REGULAR_EXPRESSION "mgl_lint_purity_check: OK" TIMEOUT 300)
# MG-3793: core.mgl_lint_engine_preconditions. The lint, asked for engine cells (CLI validate --lint, MCP mgl.lint),
# reports every refusing engine cell before compile; the default lint is unchanged. Planted fixture; offline.
mg_test_program(mg_core_tests mgl_lint_engine_preconditions_check "${CMAKE_CURRENT_SOURCE_DIR}/mgl/lint_engine_preconditions_check.cpp")
target_link_libraries(mgl_lint_engine_preconditions_check PRIVATE mg_mcp mg_core)
mg_apply_flags(mgl_lint_engine_preconditions_check)
add_test(NAME core.mgl_lint_engine_preconditions COMMAND mg_core_tests mgl_lint_engine_preconditions_check "${MG_FIXTURE_DIR}/mgl")
set_tests_properties(core.mgl_lint_engine_preconditions PROPERTIES PASS_REGULAR_EXPRESSION "mgl_lint_engine_preconditions_check: OK" TIMEOUT 300)
add_test(NAME cli.mgl_lint_engine_cells COMMAND midigenesis mgl validate "${MG_FIXTURE_DIR}/mgl/engine_cells/planted.mgl" --lint)
set_tests_properties(cli.mgl_lint_engine_cells PROPERTIES PASS_REGULAR_EXPRESSION "error lint\\.engine\\.precondition: before compile: section 'INTRO' is 2 bars. engine vl_contrary_outer needs at least 3 bars" TIMEOUT 300)
# MG-1258: core.mgl_validate_engine_preconditions. Validation and MCP mgl.lint run the strict compile's engine stage:
# a bass register under an octave and a patch-overlap plan are refused with the compile's code; a widened register and
# every guide example stay ok and compile strictly. Development plans only; Qt-free, offline, every preset.
mg_test_program(mg_core_tests mgl_validate_engine_preconditions_check "${CMAKE_CURRENT_SOURCE_DIR}/mgl/engine_preconditions_check.cpp")
target_link_libraries(mgl_validate_engine_preconditions_check PRIVATE mg_mcp mg_core)
mg_apply_flags(mgl_validate_engine_preconditions_check)
add_test(NAME core.mgl_validate_engine_preconditions COMMAND mg_core_tests mgl_validate_engine_preconditions_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.mgl_validate_engine_preconditions PROPERTIES PASS_REGULAR_EXPRESSION "mgl_validate_engine_preconditions_check: OK" TIMEOUT 300)

# MG-1982: a valid plan whose song is empty or nearly so is accepted, flagged and counted apart from successes; a tuned drum
# on the bass note, the parts of a brief, the material a repair dropped, the operation of each theme statement and numbers
# without effect are reported. Made-up plans and scripted answers only; Qt-free, offline, every preset.
mg_test_program(mg_core_tests plan_honesty_check "${CMAKE_CURRENT_SOURCE_DIR}/mgl/plan_honesty_check.cpp")
target_link_libraries(plan_honesty_check PRIVATE mg_mcp mg_core)
mg_apply_flags(plan_honesty_check)
foreach(_test IN ITEMS mgl.flagged_without_notes mgl.flagged_plan_is_stored mgl.pitched_drum_bass_clash ai.subtranslation_fidelity
                       ai.repair_dropped_material analysis.motif_operations mgl.identical_output_ranges analysis.theme_recurrence_mgl)
    string(FIND "${_test}" "." _dot)
    math(EXPR _dot "${_dot} + 1")
    string(SUBSTRING "${_test}" ${_dot} -1 _case)
    add_test(NAME ${_test} COMMAND mg_core_tests plan_honesty_check ${_case})
    set_tests_properties(${_test} PROPERTIES PASS_REGULAR_EXPRESSION "plan_honesty_check ${_case}: OK" TIMEOUT 300)
endforeach()
# MG-1280 amendment 001: a tempo or metre that nobody chose is the plan's. Written and compiled, not run.
add_test(NAME ai.plan_value_nobody_chose COMMAND mg_core_tests plan_honesty_check plan_value_nobody_chose)
set_tests_properties(ai.plan_value_nobody_chose PROPERTIES PASS_REGULAR_EXPRESSION "plan_honesty_check plan_value_nobody_chose: OK" TIMEOUT 300)
# MG-3517: the specialists that an AI song does not use. Written and compiled, not run.
add_test(NAME ai.song_specialists_said COMMAND mg_core_tests plan_honesty_check song_specialists_said "${PROJECT_SOURCE_DIR}")
set_tests_properties(ai.song_specialists_said PROPERTIES PASS_REGULAR_EXPRESSION "plan_honesty_check song_specialists_said: OK" TIMEOUT 300)
# MG-3538: the person chooses how many layers an AI song has. Qt-free. Written and compiled, not run.
mg_test_program(mg_core_tests song_layers_check "${CMAKE_CURRENT_LIST_DIR}/song_layers_check.cpp")
target_link_libraries(song_layers_check PRIVATE mg_core)
mg_apply_flags(song_layers_check)
add_test(NAME ai.song_layers COMMAND mg_core_tests song_layers_check)
set_tests_properties(ai.song_layers PROPERTIES PASS_REGULAR_EXPRESSION "song_layers_check: OK" TIMEOUT 300)
# MG-1964: the plan repair turn carries the message, the hint, the rejected plan and the hard/soft conflict set. Scripted mock only.
mg_test_program(mg_core_tests repair_turn_payload_check "${CMAKE_CURRENT_LIST_DIR}/repair_turn_payload_check.cpp")
target_link_libraries(repair_turn_payload_check PRIVATE mg_core)
mg_apply_flags(repair_turn_payload_check)
add_test(NAME ai.repair_turn_payload COMMAND mg_core_tests repair_turn_payload_check)
set_tests_properties(ai.repair_turn_payload PROPERTIES PASS_REGULAR_EXPRESSION "repair_turn_payload_check: OK" TIMEOUT 300)
# MG-1967: mute, entry and density overrides on a section produce the planned track activity. Planted plans only.
mg_test_program(mg_core_tests section_overrides_check "${CMAKE_CURRENT_LIST_DIR}/section_overrides_check.cpp")
target_link_libraries(section_overrides_check PRIVATE mg_core)
mg_apply_flags(section_overrides_check)
add_test(NAME mgl.section_overrides COMMAND mg_core_tests section_overrides_check)
set_tests_properties(mgl.section_overrides PROPERTIES PASS_REGULAR_EXPRESSION "section_overrides_check: OK" TIMEOUT 300)
# MG-1968: a song against the brief form (key, tempo, metre exactly; sections in range; length within tolerance). Planted songs.
mg_test_program(mg_core_tests brief_form_check "${CMAKE_CURRENT_LIST_DIR}/brief_form_check.cpp")
target_link_libraries(brief_form_check PRIVATE mg_core)
mg_apply_flags(brief_form_check)
add_test(NAME ai.brief_form_check COMMAND mg_core_tests brief_form_check)
set_tests_properties(ai.brief_form_check PROPERTIES PASS_REGULAR_EXPRESSION "brief_form_check: OK" TIMEOUT 300)
# MG-1975: the songs2 register and texture lessons as opt-in advisory plan hints (plan.lessons v1).
mg_test_program(mg_core_tests prompt_kit_lessons_check "${CMAKE_CURRENT_LIST_DIR}/prompt_kit_lessons_check.cpp")
target_link_libraries(prompt_kit_lessons_check PRIVATE mg_core)
mg_apply_flags(prompt_kit_lessons_check)
add_test(NAME ai.prompt_kit_lessons COMMAND mg_core_tests prompt_kit_lessons_check)
set_tests_properties(ai.prompt_kit_lessons PROPERTIES PASS_REGULAR_EXPRESSION "prompt_kit_lessons_check: OK" TIMEOUT 300)
# MG-2709: the MGL grammar as an optional plan prompt reference (plan.grammar v1 + mgl grammar EBNF).
mg_test_program(mg_core_tests mg2709_plan_grammar_check "${CMAKE_CURRENT_LIST_DIR}/mg2709_plan_grammar_check.cpp")
target_link_libraries(mg2709_plan_grammar_check PRIVATE mg_core)
mg_apply_flags(mg2709_plan_grammar_check)
add_test(NAME ai.mg2709_plan_grammar COMMAND mg_core_tests mg2709_plan_grammar_check)
set_tests_properties(ai.mg2709_plan_grammar PROPERTIES PASS_REGULAR_EXPRESSION "mg2709_plan_grammar_check: OK" TIMEOUT 300)
# MG-3793: the opt-in plan.ranges v1 block (role ranges, measured engine minimums) in plan and repair requests.
mg_test_program(mg_core_tests prompt_kit_ranges_check "${CMAKE_CURRENT_LIST_DIR}/prompt_kit_ranges_check.cpp")
target_link_libraries(prompt_kit_ranges_check PRIVATE mg_core)
mg_apply_flags(prompt_kit_ranges_check)
add_test(NAME ai.prompt_kit_ranges COMMAND mg_core_tests prompt_kit_ranges_check)
set_tests_properties(ai.prompt_kit_ranges PROPERTIES PASS_REGULAR_EXPRESSION "prompt_kit_ranges_check: OK" TIMEOUT 300)
# MG-1974: a long plan by outline first, then one request per harmony (planted provider with a reply allowance).
mg_test_program(mg_core_tests long_plan_outline_check "${CMAKE_CURRENT_LIST_DIR}/long_plan_outline_check.cpp")
target_link_libraries(long_plan_outline_check PRIVATE mg_core)
mg_apply_flags(long_plan_outline_check)
add_test(NAME ai.long_plan_outline COMMAND mg_core_tests long_plan_outline_check)
set_tests_properties(ai.long_plan_outline PROPERTIES PASS_REGULAR_EXPRESSION "long_plan_outline_check: OK" TIMEOUT 300)

# MG-3546: CHANNELS REPEAT, more than 15 melodic tracks in a plan and in a song made from eight bars. Written and compiled, not run.
mg_test_program(mg_core_tests mgl_repeat_channels_check core_standalone/mgl_repeat_channels_check.cpp)
target_link_libraries(mgl_repeat_channels_check PRIVATE mg_core)
mg_apply_flags(mgl_repeat_channels_check)
add_test(NAME core.mgl_repeat_channels COMMAND mg_core_tests mgl_repeat_channels_check)
set_tests_properties(core.mgl_repeat_channels PROPERTIES PASS_REGULAR_EXPRESSION "mgl_repeat_channels_check: OK" TIMEOUT 300)

# MG-3812: ANCHOR in an IN block; the melody of that section keeps the notes (Qt-free).
mg_test_program(mg_core_tests mgl_anchor_notes_check core_standalone/mgl_anchor_notes_check.cpp)
target_link_libraries(mgl_anchor_notes_check PRIVATE mg_core)
mg_apply_flags(mgl_anchor_notes_check)
add_test(NAME backlog.cap_0180.mgl_anchor_notes_kept COMMAND mg_core_tests mgl_anchor_notes_check "${MG_MGL_FX}/mg3812/anchors.mgl"
         "${CMAKE_CURRENT_SOURCE_DIR}/r6/mgl/versions-v3/manifest.json")
set_tests_properties(backlog.cap_0180.mgl_anchor_notes_kept PROPERTIES PASS_REGULAR_EXPRESSION "mgl_anchor_notes_check: OK" TIMEOUT 300)
# MG-3547: the functions that change, plan and check notes know the low tuning of the song. Written and compiled, not run.
mg_test_program(mg_core_tests low_tuning_everywhere_check core_standalone/low_tuning_everywhere_check.cpp)
target_link_libraries(low_tuning_everywhere_check PRIVATE mg_core)
mg_apply_flags(low_tuning_everywhere_check)
add_test(NAME core.low_tuning_everywhere COMMAND mg_core_tests low_tuning_everywhere_check)
set_tests_properties(core.low_tuning_everywhere PROPERTIES PASS_REGULAR_EXPRESSION "low_tuning_everywhere_check: OK" TIMEOUT 300)

# MG-3549: the tuning of a song that was read from a file. Written and compiled, not run.
mg_test_program(mg_core_tests opened_song_check core_standalone/opened_song_check.cpp)
target_link_libraries(opened_song_check PRIVATE mg_core)
mg_apply_flags(opened_song_check)
add_test(NAME core.opened_song COMMAND mg_core_tests opened_song_check)
set_tests_properties(core.opened_song PROPERTIES PASS_REGULAR_EXPRESSION "opened_song_check: OK" TIMEOUT 300)

# MG-3472: new notes for fully locked bars are refused, and the report of a regeneration is true. Written and compiled, not run.
mg_test_program(mg_core_tests regen_impossible_scope_check core_standalone/regen_impossible_scope_check.cpp)
target_link_libraries(regen_impossible_scope_check PRIVATE mg_core)
mg_apply_flags(regen_impossible_scope_check)
add_test(NAME core.regen_impossible_scope COMMAND mg_core_tests regen_impossible_scope_check)
set_tests_properties(core.regen_impossible_scope PROPERTIES PASS_REGULAR_EXPRESSION "regen_impossible_scope_check: OK" TIMEOUT 300)

# MG-3521, MG-1663: one new part for a song, and several versions of bars of a part. Written and compiled, not run.
mg_test_program(mg_core_tests part_proposals_check core_standalone/part_proposals_check.cpp)
target_link_libraries(part_proposals_check PRIVATE mg_core)
mg_apply_flags(part_proposals_check)
add_test(NAME core.part_proposals COMMAND mg_core_tests part_proposals_check)
set_tests_properties(core.part_proposals PROPERTIES PASS_REGULAR_EXPRESSION "part_proposals_check: OK" TIMEOUT 300)

# MG-2232: every engine of a track with its bars. Written and compiled, not run.
mg_test_program(mg_core_tests engine_coverage_check mgl/engine_coverage_check.cpp)
target_link_libraries(engine_coverage_check PRIVATE mg_core)
mg_apply_flags(engine_coverage_check)
add_test(NAME core.engine_coverage COMMAND mg_core_tests engine_coverage_check)
set_tests_properties(core.engine_coverage PROPERTIES PASS_REGULAR_EXPRESSION "engine_coverage_check: OK" TIMEOUT 300)

# MG-3570..3574: MG Chart (.mgchart) reader, expansion, canonical MIDI and Studio project. Written and compiled; run
# deferred to the one full test run (BUILD-1000). Fixtures: tests/fixtures/chart (our own pipeline outputs).
mg_test_program(mg_core_tests chart_reader_check mgl/chart_reader_check.cpp)
target_link_libraries(chart_reader_check PRIVATE mg_core)
mg_apply_flags(chart_reader_check)
add_test(NAME core.chart_reader COMMAND mg_core_tests chart_reader_check "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.chart_reader PROPERTIES PASS_REGULAR_EXPRESSION "chart_reader_check: OK" TIMEOUT 300)
# MG-3594 (design v2 F5): chart format preview, diff only. core: the five rules at their spans, proposals, idempotence,
# refusals and untouched input bytes; mcp: chart.format_preview equals the core object; cli: `studio chart format` (in
# process) equals the core and MCP objects byte for byte (SC-005). Reads only; no provider, no network.
mg_test_program(mg_core_tests chart_format_check mgl/chart_format_check.cpp)
target_link_libraries(chart_format_check PRIVATE mg_studio_cli mg_mcp mg_core)
mg_apply_flags(chart_format_check)
add_test(NAME core.chart_format COMMAND mg_core_tests chart_format_check core "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.chart_format PROPERTIES PASS_REGULAR_EXPRESSION "chart_format_check core: OK" TIMEOUT 300)
add_test(NAME mcp.chart_format_preview COMMAND mg_core_tests chart_format_check mcp "${MG_FIXTURE_DIR}/chart")
set_tests_properties(mcp.chart_format_preview PROPERTIES PASS_REGULAR_EXPRESSION "chart_format_check mcp: OK" TIMEOUT 300)
add_test(NAME cli.studio.chart_format COMMAND mg_core_tests chart_format_check cli "${MG_FIXTURE_DIR}/chart")
set_tests_properties(cli.studio.chart_format PROPERTIES PASS_REGULAR_EXPRESSION "chart_format_check cli: OK" TIMEOUT 300)
mg_test_program(mg_core_tests chart_expand_check mgl/chart_expand_check.cpp)
target_link_libraries(chart_expand_check PRIVATE mg_core)
mg_apply_flags(chart_expand_check)
add_test(NAME core.chart_expand COMMAND mg_core_tests chart_expand_check "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.chart_expand PROPERTIES PASS_REGULAR_EXPRESSION "chart_expand_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests chart_parity_check mgl/chart_parity_check.cpp)
target_link_libraries(chart_parity_check PRIVATE mg_core)
mg_apply_flags(chart_parity_check)
add_test(NAME core.chart_parity COMMAND mg_core_tests chart_parity_check "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.chart_parity PROPERTIES PASS_REGULAR_EXPRESSION "chart_parity_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests chart_project_check mgl/chart_project_check.cpp)
target_link_libraries(chart_project_check PRIVATE mg_core)
mg_apply_flags(chart_project_check)
add_test(NAME core.chart_project COMMAND mg_core_tests chart_project_check "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.chart_project PROPERTIES PASS_REGULAR_EXPRESSION "chart_project_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests chart_corpus_check mgl/chart_corpus_check.cpp)
target_link_libraries(chart_corpus_check PRIVATE mg_core)
mg_apply_flags(chart_corpus_check)
add_test(NAME core.chart_corpus COMMAND mg_core_tests chart_corpus_check "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.chart_corpus PROPERTIES PASS_REGULAR_EXPRESSION "chart_corpus_check: OK" TIMEOUT 300)
# MG-3593 (design v2 F1): chart_check codes, 20 planted pairs from a fixed seed, the funk variants, the lane hook, the
# corpus check table, and MCP chart.check equal to the core result (the object `studio chart check` returns).
mg_test_program(mg_core_tests chart_check_check mgl/chart_check_check.cpp)
target_link_libraries(chart_check_check PRIVATE mg_mcp mg_core)
mg_apply_flags(chart_check_check)
add_test(NAME core.chart_check COMMAND mg_core_tests chart_check_check core "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.chart_check PROPERTIES PASS_REGULAR_EXPRESSION "chart_check_check core: OK" TIMEOUT 300)
add_test(NAME mcp.chart_check COMMAND mg_core_tests chart_check_check mcp "${MG_FIXTURE_DIR}/chart")
set_tests_properties(mcp.chart_check PROPERTIES PASS_REGULAR_EXPRESSION "chart_check_check mcp: OK" TIMEOUT 300)
# MG-3620 step 1: reader diagnostics, fire and no-fire fixtures and the MIDI golden of every chart fixture.
mg_test_program(mg_core_tests chart_diagnose_check mgl/chart_diagnose_check.cpp)
target_link_libraries(chart_diagnose_check PRIVATE mg_core)
mg_apply_flags(chart_diagnose_check)
add_test(NAME core.chart_diagnose COMMAND mg_core_tests chart_diagnose_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.chart_diagnose PROPERTIES PASS_REGULAR_EXPRESSION "chart_diagnose_check: OK" TIMEOUT 300)
# MG-3620 step 2: CHART 3 (owner decision 126), one case per answer with its version-1 twin; lane-27 FX round trip.
mg_test_program(mg_core_tests chart_format3_check mgl/chart_format3_check.cpp)
target_link_libraries(chart_format3_check PRIVATE mg_core)
mg_apply_flags(chart_format3_check)
add_test(NAME core.chart_format3 COMMAND mg_core_tests chart_format3_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.chart_format3 PROPERTIES PASS_REGULAR_EXPRESSION "chart_format3_check: OK" TIMEOUT 300)
# MG-4187: taught chart marks change the MIDI or get a remark (KIT over, LAYER left out, N marks, len=, copies, compound
# SWING, a late @); the remarks change no byte; each check catches its planted fault (specs/4187-*).
mg_test_program(mg_core_tests chart_marks_check mgl/chart_marks_check.cpp)
target_link_libraries(chart_marks_check PRIVATE mg_core)
mg_apply_flags(chart_marks_check)
foreach(_mg4187 remarks counts bytes taught planted)
    add_test(NAME core.chart_marks_${_mg4187} COMMAND mg_core_tests chart_marks_check ${_mg4187} "${MG_FIXTURE_DIR}")
    set_tests_properties(core.chart_marks_${_mg4187} PROPERTIES PASS_REGULAR_EXPRESSION "chart_marks_check ${_mg4187}: OK" TIMEOUT 120)
endforeach()
# MG-4221: of two hits of one drum at one place the louder stays with `HITS louder`; without the line the bytes of before; the
# check's note lists the loud hits missing in the MIDI (research's five tests, made-up charts, SEED 1 to 20; specs/4221-*).
mg_test_program(mg_core_tests chart_louder_hit_check mgl/chart_louder_hit_check.cpp)
target_link_libraries(chart_louder_hit_check PRIVATE mg_core)
mg_apply_flags(chart_louder_hit_check)
foreach(_mg4221 louder flam take bytes counts note line)
    add_test(NAME core.chart_louder_hit_${_mg4221} COMMAND mg_core_tests chart_louder_hit_check ${_mg4221} "${MG_FIXTURE_DIR}")
    set_tests_properties(core.chart_louder_hit_${_mg4221} PROPERTIES PASS_REGULAR_EXPRESSION "chart_louder_hit_check ${_mg4221}: OK" TIMEOUT 120)
endforeach()
# MG-4253: a drum row that stops inside a bar is filled with rests and named; the MIDI equals the row written out (made-up charts).
mg_test_program(mg_core_tests chart_filled_row_check mgl/chart_filled_row_check.cpp)
target_link_libraries(chart_filled_row_check PRIVATE mg_core)
mg_apply_flags(chart_filled_row_check)
add_test(NAME core.chart_filled_row COMMAND mg_core_tests chart_filled_row_check)
set_tests_properties(core.chart_filled_row PROPERTIES PASS_REGULAR_EXPRESSION "chart_filled_row_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests chart_lossless_check mgl/chart_lossless_check.cpp)
target_link_libraries(chart_lossless_check PRIVATE mg_core)
mg_apply_flags(chart_lossless_check)
add_test(NAME core.chart_lossless COMMAND mg_core_tests chart_lossless_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.chart_lossless PROPERTIES PASS_REGULAR_EXPRESSION "chart_lossless_check: OK" TIMEOUT 900)
# MG-3621 (F14): differential harness. The native leg (diff_native_check, in process), the CLI (`studio chart check`,
# `midi-export`) and stdio (MCP chart.check, modern and legacy clients) on seeded byte mutations of the two archival
# fixtures, plus the queue store, memory, manifest and ceiling fault cases. A mismatch is minimized and saved with its
# seed and pin under the test's out folder; committed records under tests/fixtures/differential are replayed.
mg_test_program(mg_core_tests diff_native_check mgl/diff_native_check.cpp)
target_link_libraries(diff_native_check PRIVATE mg_core)
mg_apply_flags(diff_native_check)
if(MG_EXPERIMENT_PYTHON AND WIN32 AND TARGET midigenesis_mcp AND TARGET midigenesis_studio_core)
    add_test(NAME core.differential_harness
        COMMAND "${MG_EXPERIMENT_PYTHON}" -I -B "${PROJECT_SOURCE_DIR}/scripts/experiments/review/tests/differential_test.py"
                --native "$<TARGET_FILE:mg_core_tests>" --cli "$<TARGET_FILE:midigenesis_studio_core>"
                --export "$<TARGET_FILE:midigenesis>" --mcp "$<TARGET_FILE:midigenesis_mcp>"
                --fixtures "${MG_FIXTURE_DIR}" --out "${CMAKE_CURRENT_BINARY_DIR}/differential" --seed 3621)
    set_tests_properties(core.differential_harness PROPERTIES PASS_REGULAR_EXPRESSION "differential_test: OK" TIMEOUT 900
        ENVIRONMENT "MG_BIN_DIR=$<TARGET_FILE_DIR:mg_evidence>")
endif()

# MG-3596 (design v2 F3 with F2): chart_patch and the two-attempt repair loop over captured replies (no provider).
# MG-3599 (design v2 F4): declared chords in dialect version 2. reader: version-2 fixture copies keep notes and the
# recorded MIDI hash, five planted errors per dialect; fit: the chord-fit observation on a planted chart; tools: F6, F5,
# F8, F3 and F2 on a version-2 chart. Reads only; no provider, no network.
mg_test_program(mg_core_tests chart_chords_check mgl/chart_chords_check.cpp)
target_link_libraries(chart_chords_check PRIVATE mg_studio_cli mg_mcp mg_core)
mg_apply_flags(chart_chords_check)
foreach(case reader fit tools)
    add_test(NAME core.chart_chords_${case} COMMAND mg_core_tests chart_chords_check ${case} "${MG_FIXTURE_DIR}/chart")
    set_tests_properties(core.chart_chords_${case} PROPERTIES PASS_REGULAR_EXPRESSION "chart_chords_check ${case}: OK" TIMEOUT 300)
endforeach()
mg_test_program(mg_core_tests chart_patch_check mgl/chart_patch_check.cpp)
target_link_libraries(chart_patch_check PRIVATE mg_studio_cli mg_mcp mg_core)
mg_apply_flags(chart_patch_check)
add_test(NAME core.chart_patch COMMAND mg_core_tests chart_patch_check core)
set_tests_properties(core.chart_patch PROPERTIES PASS_REGULAR_EXPRESSION "chart_patch_check core: OK" TIMEOUT 300)
add_test(NAME core.chart_repair COMMAND mg_core_tests chart_patch_check repair)
set_tests_properties(core.chart_repair PROPERTIES PASS_REGULAR_EXPRESSION "chart_patch_check repair: OK" TIMEOUT 300)
add_test(NAME core.chart_repair_loop COMMAND mg_core_tests chart_patch_check loop)
set_tests_properties(core.chart_repair_loop PROPERTIES PASS_REGULAR_EXPRESSION "chart_patch_check loop: OK" TIMEOUT 300)
add_test(NAME mcp.chart_patch COMMAND mg_core_tests chart_patch_check mcp)
set_tests_properties(mcp.chart_patch PROPERTIES PASS_REGULAR_EXPRESSION "chart_patch_check mcp: OK" TIMEOUT 300)
add_test(NAME cli.studio.chart_patch COMMAND mg_core_tests chart_patch_check cli)
set_tests_properties(cli.studio.chart_patch PROPERTIES PASS_REGULAR_EXPRESSION "chart_patch_check cli: OK" TIMEOUT 300)
mg_test_program(mg_core_tests chart_writer_check mgl/chart_writer_check.cpp)
target_link_libraries(chart_writer_check PRIVATE mg_mcp mg_core)
mg_apply_flags(chart_writer_check)
add_test(NAME mcp.chart_write COMMAND mg_core_tests chart_writer_check "${MG_FIXTURE_DIR}/chart")
mg_test_program(mg_core_tests chart_analysis_check mgl/chart_analysis_check.cpp)
target_link_libraries(chart_analysis_check PRIVATE mg_studio_cli mg_mcp mg_core)
mg_apply_flags(chart_analysis_check)
add_test(NAME mgl.chart_analysis COMMAND mg_core_tests chart_analysis_check core "${MG_FIXTURE_DIR}/chart")
set_tests_properties(mgl.chart_analysis PROPERTIES PASS_REGULAR_EXPRESSION "chart_analysis_check core: OK" TIMEOUT 180)
add_test(NAME cli.studio.chart_analyze COMMAND mg_core_tests chart_analysis_check cli "${MG_FIXTURE_DIR}/chart")
set_tests_properties(cli.studio.chart_analyze PROPERTIES PASS_REGULAR_EXPRESSION "chart_analysis_check cli: OK" TIMEOUT 180)
add_test(NAME mgl.chart_analysis_planted_corpus COMMAND mg_core_tests chart_analysis_check planted "${MG_FIXTURE_DIR}/chart")
set_tests_properties(mgl.chart_analysis_planted_corpus PROPERTIES PASS_REGULAR_EXPRESSION "chart_analysis_check planted: OK" TIMEOUT 180)
# MG-3637: CHART v2 beside v1 (v1 golden, frozen definition, role cap, velocity bands, sparse lanes, diagnostic, MCP)
add_test(NAME mgl.chart_analysis_v2 COMMAND mg_core_tests chart_analysis_check v2 "${MG_FIXTURE_DIR}/chart")
set_tests_properties(mgl.chart_analysis_v2 PROPERTIES PASS_REGULAR_EXPRESSION "chart_analysis_check v2: OK" TIMEOUT 180)
# MG-3642: per-title headroom report (core arithmetic, guards, slices, statuses, pinned output; CLI and MCP equality).
mg_test_program(mg_core_tests chart_headroom_check mgl/chart_headroom_check.cpp)
target_link_libraries(chart_headroom_check PRIVATE mg_studio_cli mg_mcp mg_core)
mg_apply_flags(chart_headroom_check)
add_test(NAME mgl.chart_headroom COMMAND mg_core_tests chart_headroom_check core "${MG_FIXTURE_DIR}/chart")
set_tests_properties(mgl.chart_headroom PROPERTIES PASS_REGULAR_EXPRESSION "chart_headroom_check core: OK" TIMEOUT 300)
add_test(NAME cli.studio.chart_headroom COMMAND mg_core_tests chart_headroom_check cli "${MG_FIXTURE_DIR}/chart")
set_tests_properties(cli.studio.chart_headroom PROPERTIES PASS_REGULAR_EXPRESSION "chart_headroom_check cli: OK" TIMEOUT 300)
add_test(NAME mcp.chart_headroom COMMAND mg_core_tests chart_headroom_check mcp "${MG_FIXTURE_DIR}/chart")
set_tests_properties(mcp.chart_headroom PROPERTIES PASS_REGULAR_EXPRESSION "chart_headroom_check mcp: OK" TIMEOUT 300)
# MG-3595 (design v2 F8 minimum): trace - every chart note has a unique trace and the score is unchanged; core - the
# source-preserving refresh (unchanged, exact delta proved by re-application, refusals naming the first mismatch);
# mcp: chart.from_score equals the core object; cli: `studio chart from-score` (in process) equals the core and MCP
# objects, including an older --revision. Reads only; no provider, no network.
mg_test_program(mg_core_tests chart_refresh_check mgl/chart_refresh_check.cpp)
target_link_libraries(chart_refresh_check PRIVATE mg_studio_cli mg_mcp mg_core)
mg_apply_flags(chart_refresh_check)
add_test(NAME core.chart_trace COMMAND mg_core_tests chart_refresh_check trace "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.chart_trace PROPERTIES PASS_REGULAR_EXPRESSION "chart_refresh_check trace: OK" TIMEOUT 300)
add_test(NAME core.chart_refresh COMMAND mg_core_tests chart_refresh_check core "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.chart_refresh PROPERTIES PASS_REGULAR_EXPRESSION "chart_refresh_check core: OK" TIMEOUT 300)
add_test(NAME mcp.chart_from_score COMMAND mg_core_tests chart_refresh_check mcp "${MG_FIXTURE_DIR}/chart")
set_tests_properties(mcp.chart_from_score PROPERTIES PASS_REGULAR_EXPRESSION "chart_refresh_check mcp: OK" TIMEOUT 300)
add_test(NAME cli.studio.chart_from_score COMMAND mg_core_tests chart_refresh_check cli "${MG_FIXTURE_DIR}/chart")
set_tests_properties(cli.studio.chart_from_score PROPERTIES PASS_REGULAR_EXPRESSION "chart_refresh_check cli: OK" TIMEOUT 300)

# MG-3607 (owner decision 108, rule 8C): the chart identity check. core: synthetic MIDI written in the test, acceptance
# (a)-(e), overlaps, controls, conductor, unknown and determinism; mcp: chart.identity_check equals the core object on the
# committed chart fixtures. Reads only; no provider, no network.
mg_test_program(mg_core_tests chart_identity_check mgl/chart_identity_check.cpp)
target_link_libraries(chart_identity_check PRIVATE mg_mcp mg_core)
mg_apply_flags(chart_identity_check)
add_test(NAME core.chart_identity COMMAND mg_core_tests chart_identity_check core)
set_tests_properties(core.chart_identity PROPERTIES PASS_REGULAR_EXPRESSION "chart_identity_check core: OK" TIMEOUT 300)
add_test(NAME mcp.chart_identity COMMAND mg_core_tests chart_identity_check mcp "${MG_FIXTURE_DIR}/chart/identity")
set_tests_properties(mcp.chart_identity PROPERTIES PASS_REGULAR_EXPRESSION "chart_identity_check mcp: OK" TIMEOUT 300)
# MG-3619 (F12): protected source identity of chart_writer requests.
mg_test_program(mg_core_tests chart_protection_check mgl/chart_protection_check.cpp)
target_link_libraries(chart_protection_check PRIVATE mg_core)
mg_apply_flags(chart_protection_check)
add_test(NAME core.chart_protection COMMAND mg_core_tests chart_protection_check)
set_tests_properties(core.chart_protection PROPERTIES PASS_REGULAR_EXPRESSION "chart_protection_check: OK" TIMEOUT 300)
# MG-3620 amendment 001 (F13 T009): the proposal selector (linked returns pass as a whole) and the 001-shaped dev chains.
mg_test_program(mg_core_tests chart_proposal_check mgl/chart_proposal_check.cpp)
target_link_libraries(chart_proposal_check PRIVATE mg_core)
mg_apply_flags(chart_proposal_check)
add_test(NAME core.chart_proposal COMMAND mg_core_tests chart_proposal_check)
set_tests_properties(core.chart_proposal PROPERTIES PASS_REGULAR_EXPRESSION "chart_proposal_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests chart_empty_take_check mgl/chart_empty_take_check.cpp)
target_link_libraries(chart_empty_take_check PRIVATE mg_core)
mg_apply_flags(chart_empty_take_check)
add_test(NAME core.chart_empty_take COMMAND mg_core_tests chart_empty_take_check)
set_tests_properties(core.chart_empty_take PROPERTIES PASS_REGULAR_EXPRESSION "chart_empty_take_check: OK" TIMEOUT 300)

# MG-3726 (research P2): a zero-length verbatim note is written with the named warning chart.write.zero_length_note.
mg_test_program(mg_core_tests chart_zero_length_check mgl/chart_zero_length_check.cpp)
target_link_libraries(chart_zero_length_check PRIVATE mg_core)
mg_apply_flags(chart_zero_length_check)
add_test(NAME mgl.chart_zero_length_diagnostic COMMAND mg_core_tests chart_zero_length_check)
set_tests_properties(mgl.chart_zero_length_diagnostic PROPERTIES PASS_REGULAR_EXPRESSION "chart_zero_length_check: OK" TIMEOUT 300)

# MG-3681: regression cases of the week's failures as product guards (tier_gate, never full or windows_only).
mg_test_program(mg_core_tests regress_term_set_check mgl/regress_term_set_check.cpp)
target_link_libraries(regress_term_set_check PRIVATE mg_core)
mg_apply_flags(regress_term_set_check)
add_test(NAME regress.term_set COMMAND mg_core_tests regress_term_set_check "${MG_FIXTURE_DIR}/chart")
set_tests_properties(regress.term_set PROPERTIES PASS_REGULAR_EXPRESSION "regress.term_set: OK" TIMEOUT 300)
# MG-3714: whole-song MIDI -> MG Chart importer, planted fixtures only (specs/3714-*).
mg_test_program(mg_core_tests chart_import_check mgl/chart_import_check.cpp)
target_link_libraries(chart_import_check PRIVATE mg_mcp mg_core)
mg_apply_flags(chart_import_check)
add_test(NAME core.chart_import COMMAND mg_core_tests chart_import_check)
set_tests_properties(core.chart_import PROPERTIES PASS_REGULAR_EXPRESSION "chart_import_check: OK" TIMEOUT 300)
# MG-3756, MG-3758, MG-3759, MG-3760, MG-3761: ARRANGE ENERGY and the contrast readout, a transactional fill, ENDING, KEY_CHANGE and
# MGL skeletons from arrangement templates (specs/3756-*, 3758-*, 3759-*, 3760-*, 3761-*). Planted plans only.
mg_test_program(mg_core_tests mgl_arrange_group_check core_standalone/mgl_arrange_group_check.cpp)
target_link_libraries(mgl_arrange_group_check PRIVATE mg_core)
mg_apply_flags(mgl_arrange_group_check)
foreach(_mg3756_case IN ITEMS energy:energy_rest_thin_double energy_off:energy_off_unchanged contrast:contrast_pairs fill:fill_keeps_groove
        fill_lock:fill_lock_refused fill_undo:fill_undo ending_hit:ending_hit ending_fade:ending_fade ending_checks:ending_checks
        key_follow:key_follow key_keep:key_keep_lint key_none:key_no_modulation key_dorian:key_dorian_planted scaffold_validate:scaffold_all_validate
        scaffold_compile:scaffold_compiles_in_order)
    string(REPLACE ":" ";" _mg3756_pair "${_mg3756_case}")
    list(GET _mg3756_pair 0 _mg3756_arg)
    list(GET _mg3756_pair 1 _mg3756_name)
    add_test(NAME mgl.arrange.${_mg3756_name} COMMAND mg_core_tests mgl_arrange_group_check ${_mg3756_arg})
    set_tests_properties(mgl.arrange.${_mg3756_name} PROPERTIES PASS_REGULAR_EXPRESSION "mgl_arrange_group_check ${_mg3756_arg}: OK")
endforeach()
# MG-4278: every caller of the compiler is listed with the way it names another engine that played.
add_test(NAME mgl.engine_callers COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/mgl/engine_callers.cmake")
set_tests_properties(mgl.engine_callers PROPERTIES PASS_REGULAR_EXPRESSION "engine_callers: OK" TIMEOUT 300)
add_test(NAME mgl.arrange.contrast_guard COMMAND ${CMAKE_COMMAND} "-DSRC=${PROJECT_SOURCE_DIR}" "-DWORK=${MG_MGL_OUT}/contrast_guard"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/mgl/contrast_guard.cmake")
set_tests_properties(mgl.arrange.contrast_guard PROPERTIES PASS_REGULAR_EXPRESSION "contrast_guard: OK")
mg_mgl_cli(contrast_text 0 "mgl|contrast|${MG_MGL_FX}/arrange/energy.mgl" "-DREGEX=pair LOW -> HIGH energy 0.20 -> 0.80 playing 3 -> 4")
mg_mgl_cli(contrast_json 0 "mgl|contrast|${MG_MGL_FX}/arrange/energy.mgl|--seed|3|--json" "-DREGEX=\"contrast_below_intent\": false")
mg_mgl_cli(scaffold_stdout 0 "mgl|scaffold|--template|song_radio_single|--key|D_MINOR" "-DREGEX=KEY D_MINOR")
mg_mgl_cli(scaffold_unknown 2 "mgl|scaffold|--template|no_such_form" "-DREGEX=mgl.scaffold.unknown_template")
mg_mgl_cli(arrange_energy_project 0 "mgl|compile|${MG_MGL_FX}/arrange/energy.mgl|--seed|1|--out|${MG_MGL_OUT}/arrange_energy.mid|--project|${MG_MGL_OUT}/arrange_energy.mgproj")
set_tests_properties(cli.mgl_arrange_energy_project PROPERTIES FIXTURES_SETUP mgl_arrange_project)
mg_mgl_cli(fill_dry_run 0 "mgl|fill|${MG_MGL_FX}/arrange/energy.mgl|${MG_MGL_OUT}/arrange_energy.mgproj|--track|DRUMS|--before|HIGH|--seed|7|--dry-run"
           "-DREGEX=\"fromBar\": 4")
mg_mgl_cli(fill_first_section 5 "mgl|fill|${MG_MGL_FX}/arrange/energy.mgl|${MG_MGL_OUT}/arrange_energy.mgproj|--track|DRUMS|--before|LOW|--seed|1|--dry-run"
           "-DREGEX=mgl.fill.no_bar_before")
set_tests_properties(cli.mgl_fill_dry_run cli.mgl_fill_first_section PROPERTIES FIXTURES_REQUIRED mgl_arrange_project)
# MG-4160: part edits do what they say: a fill on drums with a PARAM the fill engine lacks, R as a rest, the rename
# warning with --seed-keys, and the default MIDI unchanged on the main plans (specs/4160-*). Planted plans only.
foreach(_mg4160 IN ITEMS fill rest rename same)
    add_test(NAME cli.mg4160.${_mg4160} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_MGL_OUT}/mg4160"
             "-DREPO=${PROJECT_SOURCE_DIR}" -DMODE=${_mg4160} -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl/mg4160_part_edits.cmake")
    set_tests_properties(cli.mg4160.${_mg4160} PROPERTIES PASS_REGULAR_EXPRESSION "mg4160 ${_mg4160}: OK" TIMEOUT 600)
endforeach()
# MG-5373: the rename warning comes from the names, once, and says what the stable mode keeps (specs/5373-*).
foreach(_mg5373 IN ITEMS ac01_only_renames:unchanged ac03_names_all:renamed ac04_help_and_warning:help)
    string(REGEX MATCH "^(.*):(.*)$" _ "${_mg5373}")
    add_test(NAME backlog.mg_5373.${CMAKE_MATCH_1} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_MGL_OUT}/mg5373"
             "-DREPO=${PROJECT_SOURCE_DIR}" -DMODE=${CMAKE_MATCH_2} -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl/mg5373_rename_warning.cmake")
    set_tests_properties(backlog.mg_5373.${CMAKE_MATCH_1} PROPERTIES PASS_REGULAR_EXPRESSION "mg5373 ${CMAKE_MATCH_2}: OK" TIMEOUT 600)
endforeach()
# MG-5271: patch and fill save the plan and the project together: a failed save leaves both as before (specs/5271-*), and so that
# a stop between the two can be made good, the real command is stopped as soon as the plan is new.
foreach(_mg5271 IN ITEMS project plan same whole)
    add_test(NAME cli.mg5271.${_mg5271} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DWORK=${MG_MGL_OUT}/mg5271"
             "-DREPO=${PROJECT_SOURCE_DIR}" -DMODE=${_mg5271} -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl/mg5271_failed_save.cmake")
    set_tests_properties(cli.mg5271.${_mg5271} PROPERTIES TIMEOUT 600)
endforeach()
mg_test_program(mg_core_tests mg5271_pair_check core_standalone/mg5271_pair_check.cpp)
target_link_libraries(mg5271_pair_check PRIVATE mg_core)
target_include_directories(mg5271_pair_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/support)
mg_apply_flags(mg5271_pair_check)
add_test(NAME core.mg5271_pair COMMAND mg_core_tests mg5271_pair_check run $<TARGET_FILE:mg_core_tests> "${MG_MGL_OUT}/mg5271_pair")
set_tests_properties(core.mg5271_pair PROPERTIES PASS_REGULAR_EXPRESSION "mg5271_pair_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests mg5271_killed_check core_standalone/mg5271_killed_check.cpp)
target_link_libraries(mg5271_killed_check PRIVATE mg_core)
mg_apply_flags(mg5271_killed_check)
add_test(NAME core.mg5271_killed_command COMMAND mg_core_tests mg5271_killed_check $<TARGET_FILE:midigenesis> "${MG_MGL_FX}/compile/reference.mgl"
         "${MG_MGL_OUT}/mg5271_killed")
set_tests_properties(core.mg5271_killed_command PROPERTIES PASS_REGULAR_EXPRESSION "mg5271_killed_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests mg4160_mcp_rest_check core_standalone/mg4160_mcp_rest_check.cpp)
target_link_libraries(mg4160_mcp_rest_check PRIVATE mg_mcp mg_core)
target_include_directories(mg4160_mcp_rest_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/support)
mg_apply_flags(mg4160_mcp_rest_check)
add_test(NAME mcp.mg4160.rest COMMAND mg_core_tests mg4160_mcp_rest_check)
set_tests_properties(mcp.mg4160.rest PROPERTIES PASS_REGULAR_EXPRESSION "mg4160_mcp_rest_check: OK" TIMEOUT 300)

# MG-1723: `mgl validate --lint` lists each problem once with one summary line; decompile writes TEMPO 112; the lint names
# a written Bb4 as written (specs/1723-*).
foreach(_mg1723 IN ITEMS summary tempo)
    if(_mg1723 STREQUAL "summary")
        set(_mg1723_name backlog.cap_0264.ac01_lint_summary_counts_match)
    else()
        set(_mg1723_name backlog.cap_0264.ac02_decompile_whole_tempo)
    endif()
    add_test(NAME ${_mg1723_name} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFX=${MG_MGL_FX}/mg1723"
             "-DCANON=${MG_MGL_FX}/mg1723/morning_canon.mgl" "-DDIR=${MG_MGL_OUT}/mg1723_${_mg1723}" "-DMODE=${_mg1723}"
             -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_lint_summary_mg1723.cmake")
    set_tests_properties(${_mg1723_name} PROPERTIES PASS_REGULAR_EXPRESSION "mgl_lint_summary_mg1723: OK" TIMEOUT 300)
endforeach()

# MG-1977: a model plan naming an entry of the owner's deny list or using an imitation phrase is refused before it is
# adopted (planted names only). Qt-free.
mg_test_program(mg_core_tests plan_artist_scan_check "${CMAKE_CURRENT_LIST_DIR}/plan_artist_scan_check.cpp")
target_link_libraries(plan_artist_scan_check PRIVATE mg_core)
mg_apply_flags(plan_artist_scan_check)
add_test(NAME ai.plan_artist_scan COMMAND mg_core_tests plan_artist_scan_check)
set_tests_properties(ai.plan_artist_scan PROPERTIES PASS_REGULAR_EXPRESSION "plan_artist_scan_check: OK" TIMEOUT 300)
# MG-4149: where the person's private name list lies, how it is read, and that a refusal tells no other name of it.
mg_test_program(mg_core_tests name_list_check "${CMAKE_CURRENT_LIST_DIR}/name_list_check.cpp")
target_link_libraries(name_list_check PRIVATE mg_core)
mg_apply_flags(name_list_check)
add_test(NAME ai.name_list COMMAND mg_core_tests name_list_check "${CMAKE_CURRENT_BINARY_DIR}/name_list")
set_tests_properties(ai.name_list PROPERTIES PASS_REGULAR_EXPRESSION "name_list_check: OK" TIMEOUT 300)

# MG-1981: a program change by transaction rewrites the plan's INSTRUMENT in the same transaction. Qt-free.
mg_test_program(mg_core_tests instrument_name_follows_program_check "${CMAKE_CURRENT_LIST_DIR}/instrument_name_follows_program_check.cpp")
target_link_libraries(instrument_name_follows_program_check PRIVATE mg_core)
mg_apply_flags(instrument_name_follows_program_check)
add_test(NAME mgl.instrument_name_follows_program COMMAND mg_core_tests instrument_name_follows_program_check)
set_tests_properties(mgl.instrument_name_follows_program PROPERTIES PASS_REGULAR_EXPRESSION "instrument_name_follows_program_check: OK" TIMEOUT 300)
# MG-3833: what the directions of a plan really change, read from the notes (specs/3833-mg-3833-tension-cadence-realisation-part-2).
mg_test_program(mg_core_tests direction_effects_check core_standalone/direction_effects_check.cpp)
target_link_libraries(direction_effects_check PRIVATE mg_core)
mg_apply_flags(direction_effects_check)
foreach(_mg3833_case IN ITEMS ac02 ac03 ac04 ac06 ac07 ac08)
    add_test(NAME backlog.r8_366.${_mg3833_case} COMMAND mg_core_tests direction_effects_check ${_mg3833_case})
    set_tests_properties(backlog.r8_366.${_mg3833_case} PROPERTIES PASS_REGULAR_EXPRESSION "direction_effects_check ${_mg3833_case}: OK" TIMEOUT 300)
endforeach()
# MG-4137: a CADENCE goal written with chord names is checked in validate and named in effects
# (specs/4137-mg-4137-cadence-checked-with-chord-names). Qt-free; planted and committed plans only.
mg_test_program(mg_core_tests mg4137_cadence_names_check core_standalone/mg4137_cadence_names_check.cpp)
target_link_libraries(mg4137_cadence_names_check PRIVATE mg_core)
mg_apply_flags(mg4137_cadence_names_check)
foreach(_mg4137_case IN ITEMS ac01 ac02 ac03 ac04)
    add_test(NAME mgl.mg4137_cadence_names.${_mg4137_case} COMMAND mg_core_tests mg4137_cadence_names_check ${_mg4137_case} "${PROJECT_SOURCE_DIR}")
    set_tests_properties(mgl.mg4137_cadence_names.${_mg4137_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4137_cadence_names_check ${_mg4137_case}: OK" TIMEOUT 300)
endforeach()
add_test(NAME cli.mg4137_cadence_names COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/mg4137_cadence_names" "-DROOT=${PROJECT_SOURCE_DIR}"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mg4137_cadence_names.cmake")
set_tests_properties(cli.mg4137_cadence_names PROPERTIES PASS_REGULAR_EXPRESSION "mg4137_cadence_names: OK" TIMEOUT 600)
# MG-4839: a mark in a PATCH changes no length and no velocity, and the texts say so (specs/4839-mg-4839-marks-are-for-the-score).
mg_test_program(mg_core_tests mg4839_marks_check core_standalone/mg4839_marks_check.cpp)
target_link_libraries(mg4839_marks_check PRIVATE mg_core)
mg_apply_flags(mg4839_marks_check)
foreach(_mg4839_case IN ITEMS sound note texts)
    add_test(NAME mgl.mg4839_marks.${_mg4839_case} COMMAND mg_core_tests mg4839_marks_check ${_mg4839_case} "${PROJECT_SOURCE_DIR}")
    set_tests_properties(mgl.mg4839_marks.${_mg4839_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4839_marks_check ${_mg4839_case}: OK" TIMEOUT 120)
endforeach()
# MG-4837: the example plans and texts of the guides are true, and lint names a CADENCE no track realises (specs/4837-mg-4837-examples-and-guides-are-true).
mg_test_program(mg_core_tests mg4837_true_guides_check "${CMAKE_CURRENT_SOURCE_DIR}/mgl/mg4837_true_guides_check.cpp")
target_link_libraries(mg4837_true_guides_check PRIVATE mg_core)
mg_apply_flags(mg4837_true_guides_check)
foreach(_mg4837_case IN ITEMS guides lint texts)
    add_test(NAME mgl.mg4837_true_guides.${_mg4837_case} COMMAND mg_core_tests mg4837_true_guides_check ${_mg4837_case} "${PROJECT_SOURCE_DIR}")
    set_tests_properties(mgl.mg4837_true_guides.${_mg4837_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4837_true_guides_check ${_mg4837_case}: OK" TIMEOUT 120)
endforeach()
# MG-4139: the range check judges an instrument by its own range in every role (specs/4139-mg-4139-range-check-knows-the-instrument).
mg_test_program(mg_core_tests mg4139_range_check_check core_standalone/mg4139_range_check_check.cpp)
target_link_libraries(mg4139_range_check_check PRIVATE mg_core)
mg_apply_flags(mg4139_range_check_check)
foreach(_mg4139_case IN ITEMS ac01 ac02 ac03 ac04 ac05 ac06)
    add_test(NAME mgl.mg4139_range_check.${_mg4139_case} COMMAND mg_core_tests mg4139_range_check_check ${_mg4139_case})
    set_tests_properties(mgl.mg4139_range_check.${_mg4139_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4139_range_check_check ${_mg4139_case}: OK" TIMEOUT 300)
endforeach()
# MG-4139 (lead ruling 2026-12-22): the MCP gate verdicts name the range check version (evaluate.gate, evolve.*).
mg_test_program(mg_core_tests mg4139_gate_version_mcp_check core_standalone/mg4139_gate_version_mcp_check.cpp)
target_link_libraries(mg4139_gate_version_mcp_check PRIVATE mg_mcp)
mg_apply_flags(mg4139_gate_version_mcp_check)
foreach(_mg4139_case IN ITEMS gate evolve)
    add_test(NAME mcp.mg4139_gate_version.${_mg4139_case} COMMAND mg_core_tests mg4139_gate_version_mcp_check ${_mg4139_case})
    set_tests_properties(mcp.mg4139_gate_version.${_mg4139_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4139_gate_version_mcp_check ${_mg4139_case}: OK" TIMEOUT 600)
endforeach()
add_test(NAME cli.mg4139_range_check COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/mg4139_range_check" "-DROOT=${PROJECT_SOURCE_DIR}"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mg4139_range_check.cmake")
set_tests_properties(cli.mg4139_range_check PROPERTIES PASS_REGULAR_EXPRESSION "mg4139_range_check: OK" TIMEOUT 600)
mg_mgl_cli(effects_text 0 "mgl|effects|${MG_MGL_FX}/arrange/energy.mgl" "-DREGEX=section LOW: ENERGY 0.2: .* change ")
mg_mgl_cli(effects_json 0 "mgl|effects|${MG_MGL_FX}/arrange/energy.mgl|--seed|3|--json" "-DREGEX=\"kind\": \"arrange_energy\"")
mg_mgl_cli(effects_rules 2 "mgl|effects|${MG_MGL_FX}/arrange/energy.mgl|--sound-rules|4" "-DREGEX=--sound-rules must be one of")
# MG-3790: a register is checked before the compile; a song spec, and the plan checked against it (specs/3790-mg-3790-engine-register-plan-rules).
mg_test_program(mg_core_tests song_spec_check core_standalone/song_spec_check.cpp)
target_link_libraries(song_spec_check PRIVATE mg_core)
mg_apply_flags(song_spec_check)
foreach(_mg3790_case IN ITEMS ac04:ac04_register_refused_before_compile ac05:ac05)
    string(REPLACE ":" ";" _mg3790_pair "${_mg3790_case}")
    list(GET _mg3790_pair 0 _mg3790_arg)
    list(GET _mg3790_pair 1 _mg3790_name)
    add_test(NAME backlog.r8_332.${_mg3790_name} COMMAND mg_core_tests song_spec_check ${_mg3790_arg} "${MG_MGL_FX}/spec")
    set_tests_properties(backlog.r8_332.${_mg3790_name} PROPERTIES PASS_REGULAR_EXPRESSION "song_spec_check ${_mg3790_arg}: OK" TIMEOUT 300)
endforeach()
mg_mgl_cli(spec_ok 0 "mgl|spec|${MG_MGL_FX}/spec/good.json|--plan|${MG_MGL_FX}/spec/good.mgl" "-DREGEX=spec findings=0")
mg_mgl_cli(spec_other_plan 5 "mgl|spec|${MG_MGL_FX}/spec/good.json|--plan|${MG_MGL_FX}/arrange/energy.mgl" "-DREGEX=plan.spec.follow")
mg_mgl_cli(spec_prompt 0 "mgl|spec|${MG_MGL_FX}/spec/good.json|--prompt|plan" "-DREGEX=bass_octave: at least 1 bar")
# MG-3950: `--prompt-version 2` prints the text that allows the directions which change the notes and checks a plan by it; version 1 (the
# default) refuses the same plan.
mg_mgl_cli(spec_prompt_directions 0 "mgl|spec|${MG_MGL_FX}/spec/good.json|--prompt|plan|--prompt-version|2" "-DREGEX=6. You may use FOLLOW HARMONY on a THEME track")
mg_mgl_cli(spec_prompt_default 0 "mgl|spec|${MG_MGL_FX}/spec/good.json|--prompt|plan" "-DREGEX=6. Do not use FOLLOW, VARIATION")
mg_mgl_cli(spec_directions_allowed 0 "mgl|spec|${MG_MGL_FX}/spec/directions.json|--plan|${MG_MGL_FX}/spec/directions.mgl|--prompt-version|2" "-DREGEX=spec findings=0")
mg_mgl_cli(spec_directions_refused 5 "mgl|spec|${MG_MGL_FX}/spec/directions.json|--plan|${MG_MGL_FX}/spec/directions.mgl" "-DREGEX=plan.spec.statement")
mg_mgl_cli(spec_prompt_version_unknown 2 "mgl|spec|${MG_MGL_FX}/spec/good.json|--prompt|plan|--prompt-version|3" "-DREGEX=--prompt-version must be 1 or 2")
mg_mgl_cli(spec_prompt_version_alone 2 "mgl|spec|${MG_MGL_FX}/spec/good.json|--prompt-version|2" "-DREGEX=--prompt-version goes with")
mg_mgl_cli(spec_usage 2 "mgl|spec|--prompt|spec" "-DREGEX=needs --brief TEXT")

# MG-2339 (extends MG-152): CUE n SECONDS. backlog.r8_066.ac01 checks the plan without CUE against pre-feature hashes
# (format, JSON, song.mid, inspect) and runs the cue check (fit within 1 ms, refusals, inspect fields). Qt-free.
mg_test_program(mg_core_tests mg2339_cue_check "${PROJECT_SOURCE_DIR}/tests/core_standalone/mg2339_cue_check.cpp")
target_link_libraries(mg2339_cue_check PRIVATE mg_core)
mg_apply_flags(mg2339_cue_check)
add_test(NAME backlog.r8_066.ac01 COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>" "-DCHECK=$<TARGET_FILE:mg_core_tests>"
         "-DFIXTURES=${MG_MGL_FX}/mg2339" "-DOUT=${MG_MGL_OUT}/mg2339" -P "${CMAKE_CURRENT_SOURCE_DIR}/mgl/mg2339_cue.cmake")
set_tests_properties(backlog.r8_066.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2339_cue: OK" TIMEOUT 300)
# MG-2695 (extends MG-735): diagnostic messages name the offending text; mgl.compile.no_effect is emitted (specs/2695-*).
add_test(NAME backlog.r8_422.ac01 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DDIR=${MG_MGL_OUT}/unknown_mode_mg2695"
         -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_unknown_mode_mg2695.cmake")
set_tests_properties(backlog.r8_422.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "backlog.r8_422.ac01: OK" TIMEOUT 300)
mg_test_program(mg_core_tests mgl_diag_messages_mg2695_check core_standalone/mgl_diag_messages_mg2695_check.cpp)
target_link_libraries(mgl_diag_messages_mg2695_check PRIVATE mg_core)
mg_apply_flags(mgl_diag_messages_mg2695_check)
add_test(NAME backlog.r8_422.ac02 COMMAND mg_core_tests mgl_diag_messages_mg2695_check ac02)
set_tests_properties(backlog.r8_422.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mgl_diag_messages_mg2695_check ac02: OK" TIMEOUT 600)
add_test(NAME backlog.r8_422.ac03 COMMAND mg_core_tests mgl_diag_messages_mg2695_check ac03)
set_tests_properties(backlog.r8_422.ac03 PROPERTIES PASS_REGULAR_EXPRESSION "mgl_diag_messages_mg2695_check ac03: OK" TIMEOUT 300)
# MG-1410 (AC-5): a version 1 plan loads through the documented migration with every note kept; unknown versions are
# refused naming the supported versions (synthetic version 2 step; no product change).
mg_test_program(mg_core_tests mgl_version_migration_mg1410_check core_standalone/mgl_version_migration_mg1410_check.cpp)
target_link_libraries(mgl_version_migration_mg1410_check PRIVATE mg_core)
mg_apply_flags(mgl_version_migration_mg1410_check)
add_test(NAME mgl.load.version_migration COMMAND mg_core_tests mgl_version_migration_mg1410_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(mgl.load.version_migration PROPERTIES PASS_REGULAR_EXPRESSION "mgl_version_migration_mg1410_check: OK" TIMEOUT 300)
# MG-1716 (operator guards): format never overwrites its source; validate refuses a patch beyond the song
# (mgl.patch.beyond_song) and a patch on an unknown track (CLI exit 5, MCP ok false).
if(TARGET midigenesis AND TARGET midigenesis_mcp)
    foreach(_mg1716 ac01_refuse_mgl_format_overwriting_source ac02_refuse_patch_beyond_last_section ac03_refuse_patch_unknown_track_validate)
        string(SUBSTRING "${_mg1716}" 0 4 _mg1716_case)
        add_test(NAME backlog.cap_0260.${_mg1716}
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DMCP=$<TARGET_FILE:midigenesis_mcp>" "-DCASE=${_mg1716_case}"
                         "-DDIR=${MG_MGL_OUT}/operator_guard_mg1716_${_mg1716_case}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_operator_guard_mg1716.cmake")
        set_tests_properties(backlog.cap_0260.${_mg1716} PROPERTIES PASS_REGULAR_EXPRESSION "backlog.cap_0260.${_mg1716_case}: OK" TIMEOUT 600)
    endforeach()
endif()
# MG-1720 (CAP-0263 AC-1): every relative link and anchor of the public documentation resolves (links section of
# mg_repo_check docs-check on the tree), and a planted moved file and missing anchor are reported. Offline.
if(TARGET mg_repo_check AND TARGET midigenesis)
    add_test(NAME backlog.cap_0263.ac01_doc_links_exist
             COMMAND ${CMAKE_COMMAND} "-DCHECK=$<TARGET_FILE:mg_repo_check>" "-DEXE=$<TARGET_FILE:midigenesis>" "-DROOT=${PROJECT_SOURCE_DIR}"
                     "-DWORK=${MG_MGL_OUT}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_doc_links_mg1720.cmake")
    set_tests_properties(backlog.cap_0263.ac01_doc_links_exist PROPERTIES PASS_REGULAR_EXPRESSION "backlog.cap_0263.ac01: OK" TIMEOUT 300)
endif()
# MG-1719 (CAP-0262 AC-2): the usage text of `midigenesis mgl` equals the ### Commands block of docs/mgl/README.md.
if(TARGET midigenesis)
    add_test(NAME backlog.cap_0262.ac02_mgl_usage_equals_readme
             COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DREADME=${PROJECT_SOURCE_DIR}/docs/mgl/README.md"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_usage_readme_mg1719.cmake")
    set_tests_properties(backlog.cap_0262.ac02_mgl_usage_equals_readme PROPERTIES PASS_REGULAR_EXPRESSION "backlog.cap_0262.ac02: OK" TIMEOUT 120)
endif()
# MG-1717 (CAP-0261): a lex failure exits 4 on every PLAN-reading mgl command; the offline prompt reader uses the
# requested genre or names it with the preset used; one section's PARAM changes only that section.
if(TARGET midigenesis)
    foreach(_mg1717 ac01_lex_failure_exits_4 ac02_genre_used_or_named_fallback)
        string(SUBSTRING "${_mg1717}" 0 4 _mg1717_case)
        add_test(NAME backlog.cap_0261.${_mg1717}
                 COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFX=${MG_MGL_FX}" "-DCASE=${_mg1717_case}"
                         "-DDIR=${MG_MGL_OUT}/lex_exit_mg1717_${_mg1717_case}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_lex_exit_mg1717.cmake")
        set_tests_properties(backlog.cap_0261.${_mg1717} PROPERTIES PASS_REGULAR_EXPRESSION "backlog.cap_0261.${_mg1717_case}: OK" TIMEOUT 900)
    endforeach()
endif()
mg_test_program(mg_core_tests mgl_section_param_mg1717_check core_standalone/mgl_section_param_mg1717_check.cpp)
target_link_libraries(mgl_section_param_mg1717_check PRIVATE mg_core)
mg_apply_flags(mgl_section_param_mg1717_check)
add_test(NAME backlog.cap_0261.ac03_section_parameter_local COMMAND mg_core_tests mgl_section_param_mg1717_check)
set_tests_properties(backlog.cap_0261.ac03_section_parameter_local PROPERTIES PASS_REGULAR_EXPRESSION "mgl_section_param_mg1717_check: OK" TIMEOUT 300)
# MG-1962: a theme with an upbeat is counted in bars after the upbeat (no bar_sum or barline finding). In-memory plans only.
mg_test_program(mg_core_tests lint_pickup_check "${CMAKE_CURRENT_LIST_DIR}/lint_pickup_check.cpp")
target_link_libraries(lint_pickup_check PRIVATE mg_core)
mg_apply_flags(lint_pickup_check)
add_test(NAME mgl.lint_pickup COMMAND mg_core_tests lint_pickup_check)
set_tests_properties(mgl.lint_pickup PROPERTIES PASS_REGULAR_EXPRESSION "lint_pickup_check: OK" TIMEOUT 300)
# MG-1960: mgl.chord_tone_fit_alarm. A GENRE plan above its calibrated chord-tone band gets one advisory note
# mgl.compile.chord_tone_fit (specs/1960-mg-1960-mgl-plan-and-diagnostics-system-create-part-1-of-part-3).
mg_test_program(mg_core_tests chord_tone_fit_check "${CMAKE_CURRENT_LIST_DIR}/chord_tone_fit_check.cpp")
target_link_libraries(chord_tone_fit_check PRIVATE mg_core)
mg_apply_flags(chord_tone_fit_check)
add_test(NAME mgl.chord_tone_fit_alarm COMMAND mg_core_tests chord_tone_fit_check)
set_tests_properties(mgl.chord_tone_fit_alarm PROPERTIES PASS_REGULAR_EXPRESSION "chord_tone_fit_check: OK" TIMEOUT 300)
# MG-1966: plan guards (specs/1966-mg-1966-mgl-plan-and-diagnostics-system-guard-part-1-of-2): the silent-span hint, lint
# and compile agreeing on engine preconditions, the plan checked against the brief's values and the phrase-end report.
mg_test_program(mg_core_tests guard_part1_check "${CMAKE_CURRENT_LIST_DIR}/guard_part1_check.cpp")
target_link_libraries(guard_part1_check PRIVATE mg_core)
mg_apply_flags(guard_part1_check)
foreach(_mg1966 IN ITEMS "mgl.silent_span|silent_span" "mgl.precondition_parity|precondition_parity"
                         "ai.plan_brief_precheck|plan_brief_precheck" "mgl.phrase_end_report|phrase_end_report")
    string(REPLACE "|" ";" _mg1966 "${_mg1966}")
    list(GET _mg1966 0 _mg1966_name)
    list(GET _mg1966 1 _mg1966_case)
    add_test(NAME ${_mg1966_name} COMMAND mg_core_tests guard_part1_check ${_mg1966_case} "${MG_MGL_FX}")
    set_tests_properties(${_mg1966_name} PROPERTIES PASS_REGULAR_EXPRESSION "guard_part1_check ${_mg1966_case}: OK" TIMEOUT 300)
endforeach()
mg_mgl_cli(validate_brief_values 5 "mgl|validate|${MG_MGL_FX}/mg1966/c_major.mgl|--brief|${MG_MGL_FX}/mg1966/brief_d_minor.json" "-DREGEX=mgl.sem.brief_key_mismatch")
# Each brief agrees with the plan but for one value, so the code found belongs to that value.
mg_mgl_cli(validate_brief_tempo 5 "mgl|validate|${MG_MGL_FX}/mg1966/c_major.mgl|--brief|${MG_MGL_FX}/mg1966/brief_tempo_120.json" "-DREGEX=mgl.sem.brief_tempo_mismatch")
mg_mgl_cli(validate_brief_metre 5 "mgl|validate|${MG_MGL_FX}/mg1966/c_major.mgl|--brief|${MG_MGL_FX}/mg1966/brief_metre_44.json" "-DREGEX=mgl.sem.brief_metre_mismatch")
mg_mgl_cli(phrase_ends 0 "mgl|phrase-ends|${MG_MGL_FX}/mg1966/two_phrases.mgl|--json" "-DREGEX=mg.phrase_ends/1")
# MG-1970: mgl.name_validation (specs/1970-mg-1970-mgl-plan-and-diagnostics-system-guard-part-2-of--part-4): invisible title
# code points and reserved entry names warn on read and are refused by the workspace plan commit (ws.plan.name).
mg_test_program(mg_core_tests name_validation_check "${CMAKE_CURRENT_LIST_DIR}/name_validation_check.cpp")
target_link_libraries(name_validation_check PRIVATE mg_core)
mg_apply_flags(name_validation_check)
add_test(NAME mgl.name_validation COMMAND mg_core_tests name_validation_check "${MG_MGL_FX}/mg1970" "${PROJECT_SOURCE_DIR}/tests/r6/mgl/versions-v3")
set_tests_properties(mgl.name_validation PROPERTIES PASS_REGULAR_EXPRESSION "name_validation_check: OK" TIMEOUT 300)
# MG-1971 (specs/1971-mg-1971-mgl-plan-and-diagnostics-system-guard-part-2-of--part-5): a fraction for a whole-number
# parameter is refused on every path; the audit finds parameters an engine rounds down without a catalogue mark.
mg_test_program(mg_core_tests integer_param_fraction_check "${CMAKE_CURRENT_LIST_DIR}/integer_param_fraction_check.cpp")
target_link_libraries(integer_param_fraction_check PRIVATE mg_core)
mg_apply_flags(integer_param_fraction_check)
add_test(NAME mgl.integer_param_fraction COMMAND mg_core_tests integer_param_fraction_check paths "${MG_MGL_FX}/mg1971")
set_tests_properties(mgl.integer_param_fraction PROPERTIES PASS_REGULAR_EXPRESSION "integer_param_fraction_check paths: OK" TIMEOUT 300)
add_test(NAME mgl.integer_param_fraction_audit COMMAND mg_core_tests integer_param_fraction_check audit "${CMAKE_CURRENT_LIST_DIR}/integer_param_fraction_allow.txt")
set_tests_properties(mgl.integer_param_fraction_audit PROPERTIES PASS_REGULAR_EXPRESSION "integer_param_fraction_check audit: OK" TIMEOUT 300)
# MG-1972 (specs/1972-mg-1972-mgl-plan-and-diagnostics-system-guard-part-2-of--part-6): a REGISTER the engine refuses is
# named at validation with an engine that fits; the lint agrees; the compile never plays the refused engine silently.
mg_test_program(mg_core_tests register_warning_check "${CMAKE_CURRENT_LIST_DIR}/register_warning_check.cpp")
target_link_libraries(register_warning_check PRIVATE mg_core)
mg_apply_flags(register_warning_check)
add_test(NAME mgl.register_warning COMMAND mg_core_tests register_warning_check "${MG_MGL_FX}/mg1972")
set_tests_properties(mgl.register_warning PROPERTIES PASS_REGULAR_EXPRESSION "register_warning_check: OK" TIMEOUT 300)
# MG-1973 (specs/1973-mg-1973-mgl-plan-and-diagnostics-system-interact): which section changes carry a transition;
# information only, read-only (--out naming an input is refused before anything is written).
mg_test_program(mg_core_tests transition_report_check "${CMAKE_CURRENT_LIST_DIR}/transition_report_check.cpp")
target_link_libraries(transition_report_check PRIVATE mg_core)
mg_apply_flags(transition_report_check)
add_test(NAME mgl.transition_report COMMAND mg_core_tests transition_report_check "${MG_MGL_FX}/mg1973")
set_tests_properties(mgl.transition_report PROPERTIES PASS_REGULAR_EXPRESSION "transition_report_check: OK" TIMEOUT 300)
mg_mgl_cli(transitions_set 0 "mgl|transitions|${MG_MGL_FX}/mg1973/set"
           "-DREGEX=none_a.mgl: no transition at any of its 2 section changes .information..*none_b.mgl: no transition.*songs 3, with a transition 1, without 2, not checked 0")
mg_mgl_cli(transitions_json 0 "mgl|transitions|${MG_MGL_FX}/mg1973/set|--json" "-DREGEX=mg.transition_report/1")
mg_mgl_cli(transitions_out_refused 2 "mgl|transitions|${MG_MGL_FX}/mg1973/none_b.mgl|--out|${MG_MGL_FX}/mg1973/none_b.mgl" "-DREGEX=never writes over a plan it reads")
# MG-1976 (specs/1976-mg-1976-mgl-plan-and-diagnostics-system-measure): lint.engine.precondition names why the engine
# refused (section length below the measured minimum in a song, or the section's chords).
mg_test_program(mg_core_tests lint_engine_limits_context_check "${CMAKE_CURRENT_LIST_DIR}/lint_engine_limits_context_check.cpp")
target_link_libraries(lint_engine_limits_context_check PRIVATE mg_core)
mg_apply_flags(lint_engine_limits_context_check)
add_test(NAME mgl.lint_engine_limits_in_context COMMAND mg_core_tests lint_engine_limits_context_check "${MG_MGL_FX}/mg1976")
set_tests_properties(mgl.lint_engine_limits_in_context PROPERTIES PASS_REGULAR_EXPRESSION "lint_engine_limits_context_check: OK" TIMEOUT 300)
# MG-1979 (specs/1979-mg-1979-mgl-plan-and-diagnostics-system-persist-part-2): LF, CRLF, CR and mixed line endings give
# the same song, canonical text, diagnostics and fixes (the fix helpers follow the lexer's line-break rule).
mg_test_program(mg_core_tests mgl_crlf_compile_equal_check "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/mgl_crlf_compile_equal_check.cpp")
target_link_libraries(mgl_crlf_compile_equal_check PRIVATE mg_core)
mg_apply_flags(mgl_crlf_compile_equal_check)
add_test(NAME mgl.crlf_compile_equal COMMAND mg_core_tests mgl_crlf_compile_equal_check "${MG_MGL_FX}/compile" "${MG_MGL_FX}/valid"
         "${MG_MGL_FX}/mg1979" "${PROJECT_SOURCE_DIR}/tests/r6/mgl/versions/docs")
set_tests_properties(mgl.crlf_compile_equal PROPERTIES PASS_REGULAR_EXPRESSION "mgl_crlf_compile_equal_check: OK" TIMEOUT 600)
# MG-2689: every grammar statement is shown by the model reference or on the recorded grammar-page-only list and described
# by docs/mgl/grammar.md; four planted inputs are rejected.
mg_test_program(mg_core_tests model_reference_statements_check "${CMAKE_CURRENT_LIST_DIR}/model_reference_statements_check.cpp")
target_link_libraries(model_reference_statements_check PRIVATE mg_core)
mg_apply_flags(model_reference_statements_check)
add_test(NAME mgl.model_reference_statements COMMAND mg_core_tests model_reference_statements_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(mgl.model_reference_statements PROPERTIES PASS_REGULAR_EXPRESSION "mgl_model_reference_statements: OK" TIMEOUT 300)
# MG-3001: `mgl validate --lint` prints one error line per duplicate name (run); rules skipped for one
# reason share one line and a duplicate HARMONY reads "duplicate harmony name" (words); MODE=planted rejects the two planted outputs.
foreach(_mg3001 run words planted)
    if(_mg3001 STREQUAL "run")
        set(_mg3001_name cli.mgl_validate_duplicates_once)
    else()
        set(_mg3001_name cli.mgl_validate_duplicates_${_mg3001})
    endif()
    add_test(NAME ${_mg3001_name} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>" "-DFX=${MG_MGL_FX}/mg3001"
             "-DDIR=${MG_MGL_OUT}/mg3001_${_mg3001}" -DMODE=${_mg3001} -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_validate_duplicates_mg3001.cmake")
    set_tests_properties(${_mg3001_name} PROPERTIES PASS_REGULAR_EXPRESSION "mgl_validate_duplicates_mg3001: OK" TIMEOUT 300)
endforeach()
# MG-3002: a refused word is shown with its code, a hint and the values the check accepts (every instrument when no near
# name exists); the two planted lines are rejected.
mg_test_program(mg_core_tests refused_word_values_check "${CMAKE_CURRENT_LIST_DIR}/refused_word_values_check.cpp")
target_link_libraries(refused_word_values_check PRIVATE mg_core)
mg_apply_flags(refused_word_values_check)
add_test(NAME mgl.refused_word_shows_values COMMAND mg_core_tests refused_word_values_check)
set_tests_properties(mgl.refused_word_shows_values PROPERTIES PASS_REGULAR_EXPRESSION "refused_word_values_check: OK" TIMEOUT 300)
# MG-2348 (R8-075): the hint for a pasted sharp, flat or natural sign, and the too-deep refusal names its chain.
foreach(_mg2348_case ac01 ac02)
    add_test(NAME backlog.r8_075.${_mg2348_case} COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DFX=${MG_MGL_FX}/robust"
             "-DWORK=${MG_MGL_OUT}/robust_hints_${_mg2348_case}" -DCASE=${_mg2348_case} -P "${CMAKE_CURRENT_SOURCE_DIR}/mgl/cli/robust_hints.cmake")
    set_tests_properties(backlog.r8_075.${_mg2348_case} PROPERTIES PASS_REGULAR_EXPRESSION "robust_hints ${_mg2348_case}: OK" TIMEOUT 300)
endforeach()
# The person's way through three mistakes in one plan (MG-2348, MG-3001, MG-3002), each mended with the words of its message.
add_test(NAME cli.mgl_plan_messages_user_path COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
         "-DDIR=${MG_MGL_OUT}/plan_messages_user_path" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_plan_messages_user_path.cmake")
set_tests_properties(cli.mgl_plan_messages_user_path PROPERTIES PASS_REGULAR_EXPRESSION "mgl_plan_messages_user_path: OK" TIMEOUT 300)
# MG-2067, MG-2343, MG-4013, MG-4446: statements of our reference texts, each compared with what the program does and then with planted
# wrong copies. Qt-free, offline, nothing is written.
mg_test_program(mg_core_tests reference_statements_check "${CMAKE_CURRENT_SOURCE_DIR}/docs/reference_statements/reference_statements_check.cpp")
target_link_libraries(reference_statements_check PRIVATE mg_core)
mg_apply_flags(reference_statements_check)
foreach(_statement IN ITEMS docs.metric_scope_text:metric_scope docs.mgl_reference_directives:directives
                            mgl.decompile.engines_stated:decompile docs.genre_statistics_notice:statistics)
    string(REPLACE ":" ";" _statement "${_statement}")
    list(GET _statement 0 _name)
    list(GET _statement 1 _mode)
    add_test(NAME ${_name} COMMAND mg_core_tests reference_statements_check ${_mode} "${PROJECT_SOURCE_DIR}")
    set_tests_properties(${_name} PROPERTIES TIMEOUT 120)
endforeach()
