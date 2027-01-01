# MG-668 adherence instrument. Included from tests/CMakeLists.txt. Both checks are Qt-free and run in every
# preset including core-only. core.r6_adherence_planted: planted tempo, key, section-count and chord mismatches on the
# frozen plan item 004 fixture main-01 each fail on exactly their own field; the realised key is notes-only.
# mcp.r6_evaluate_adherence: the read-only MCP tool evaluate.adherence with the new `plan` input (links mg_mcp).
# cli.r6_studio_adherence lives in tests/cli/CMakeLists.txt.
mg_test_program(mg_core_tests r6_adherence_planted_check core_standalone/r6_adherence_planted_check.cpp)
target_link_libraries(r6_adherence_planted_check PRIVATE mg_core)
mg_apply_flags(r6_adherence_planted_check)
add_test(NAME core.r6_adherence_planted COMMAND mg_core_tests r6_adherence_planted_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_adherence_planted PROPERTIES PASS_REGULAR_EXPRESSION "r6_adherence_planted_check: OK" TIMEOUT 300)

mg_test_program(mg_core_tests r6_evaluate_adherence_check core_standalone/r6_evaluate_adherence_check.cpp)
target_link_libraries(r6_evaluate_adherence_check PRIVATE mg_mcp)
mg_apply_flags(r6_evaluate_adherence_check)
add_test(NAME mcp.r6_evaluate_adherence COMMAND mg_core_tests r6_evaluate_adherence_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(mcp.r6_evaluate_adherence PROPERTIES PASS_REGULAR_EXPRESSION "r6_evaluate_adherence_check: OK" TIMEOUT 300)

# MG-2724: whether the pickup a plan asks for sounds before the first downbeat (the report's `pickup` part, and the MCP tool's).
mg_test_program(mg_core_tests adherence_pickup_check core_standalone/adherence_pickup_check.cpp)
target_link_libraries(adherence_pickup_check PRIVATE mg_mcp)
mg_apply_flags(adherence_pickup_check)
add_test(NAME backlog.r8_451.ac01 COMMAND mg_core_tests adherence_pickup_check)
set_tests_properties(backlog.r8_451.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "adherence_pickup_check: OK" TIMEOUT 300)

# MG-2040: the brief key item scores the requested key against the key estimated from the notes, not the declared key
# (planted: declared D minor, notes E major, D minor brief fails). Qt-free.
mg_test_program(mg_core_tests requested_key_check core_standalone/requested_key_check.cpp)
target_link_libraries(requested_key_check PRIVATE mg_core)
mg_apply_flags(requested_key_check)
add_test(NAME adherence.requested_vs_estimated_key COMMAND mg_core_tests requested_key_check)
set_tests_properties(adherence.requested_vs_estimated_key PROPERTIES PASS_REGULAR_EXPRESSION "requested_key_check: OK" TIMEOUT 300)

# MG-2039: duration-aware chord fit (span reading, no pass line) beside the unchanged onset reading. Qt-free.
mg_test_program(mg_core_tests chord_fit_span_check core_standalone/chord_fit_span_check.cpp)
target_link_libraries(chord_fit_span_check PRIVATE mg_core)
mg_apply_flags(chord_fit_span_check)
add_test(NAME evaluation.chord_fit_span COMMAND mg_core_tests chord_fit_span_check)
set_tests_properties(evaluation.chord_fit_span PROPERTIES PASS_REGULAR_EXPRESSION "chord_fit_span_check: OK" TIMEOUT 300)

# MG-3375: the parts of each note under its own chord, the person's way: `studio adherence --segments` with and without
# --json on saved songs (mg_studio_cli, in process) and MCP evaluate.adherence `segments: true`.
mg_test_program(mg_core_tests chord_fit_segments_check core_standalone/chord_fit_segments_check.cpp)
target_link_libraries(chord_fit_segments_check PRIVATE mg_studio_cli mg_mcp)
mg_apply_flags(chord_fit_segments_check)
add_test(NAME evaluation.chord_fit_segments COMMAND mg_core_tests chord_fit_segments_check "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/chord_fit_segments")
set_tests_properties(evaluation.chord_fit_segments PROPERTIES PASS_REGULAR_EXPRESSION "chord_fit_segments_check: OK" TIMEOUT 300)

# MG-3380: the class of each non-chord tone (suspension, passing, neighbour, appoggiatura, unexplained). Qt-free.
mg_test_program(mg_core_tests non_chord_class_check core_standalone/non_chord_class_check.cpp)
target_link_libraries(non_chord_class_check PRIVATE mg_core)
mg_apply_flags(non_chord_class_check)
add_test(NAME evaluation.non_chord_class COMMAND mg_core_tests non_chord_class_check)
set_tests_properties(evaluation.non_chord_class PROPERTIES PASS_REGULAR_EXPRESSION "non_chord_class_check: OK" TIMEOUT 300)

# MG-2035: local-key section cadences, three-voice counterpoint review, distinct voicing modes. Qt-free.
mg_test_program(mg_core_tests harmony_create_check core_standalone/harmony_create_check.cpp)
target_link_libraries(harmony_create_check PRIVATE mg_core)
mg_apply_flags(harmony_create_check)
add_test(NAME backlog.cap_0453.ac01_apply_local_key_cadence_check COMMAND mg_core_tests harmony_create_check local_key)
add_test(NAME backlog.cap_0453.ac02_extend_counterpoint_review_three_voi COMMAND mg_core_tests harmony_create_check three_voice)
add_test(NAME backlog.cap_0453.ac03_realize_chord_voicing_mode_note COMMAND mg_core_tests harmony_create_check voicing)
set_tests_properties(backlog.cap_0453.ac01_apply_local_key_cadence_check backlog.cap_0453.ac02_extend_counterpoint_review_three_voi
                     backlog.cap_0453.ac03_realize_chord_voicing_mode_note PROPERTIES PASS_REGULAR_EXPRESSION "harmony_create_check: OK" TIMEOUT 300)

# MG-2034: section contrast and section fit details, artifact repeatability contracts, threshold text. Qt-free.
mg_test_program(mg_core_tests section_present_check core_standalone/section_present_check.cpp)
target_link_libraries(section_present_check PRIVATE mg_core)
mg_apply_flags(section_present_check)
add_test(NAME backlog.cap_0452.ac01_show_declared_fallback_segmentation COMMAND mg_core_tests section_present_check contrast)
add_test(NAME backlog.cap_0452.ac02_show_excluded_section_tied_candidate COMMAND mg_core_tests section_present_check fit)
add_test(NAME backlog.cap_0452.ac03_show_repeatability_contract_artifact COMMAND mg_core_tests section_present_check contract)
add_test(NAME backlog.cap_0452.ac04_show_threshold_beside_near_threshold COMMAND mg_core_tests section_present_check threshold)
set_tests_properties(backlog.cap_0452.ac01_show_declared_fallback_segmentation backlog.cap_0452.ac02_show_excluded_section_tied_candidate
                     backlog.cap_0452.ac03_show_repeatability_contract_artifact backlog.cap_0452.ac04_show_threshold_beside_near_threshold
                     PROPERTIES PASS_REGULAR_EXPRESSION "section_present_check: OK" TIMEOUT 300)

# MG-1439: candidates ranked by the distance between their per-bar tonal tension and a drawn curve; the ranking follows
# the curve (rising and falling curves flip it) and the tension-density correlation is labelled "not a quality measure".
# The core check runs first (and writes the planted candidates), then `midigenesis tension-rank` on both curves.
mg_test_program(mg_core_tests tension_rank_check core_standalone/tension_rank_check.cpp)
target_link_libraries(tension_rank_check PRIVATE mg_core)
mg_apply_flags(tension_rank_check)
if(TARGET midigenesis)
    add_test(NAME backlog.cap_0126.ac01_draw_target_tension_curve_bar
             COMMAND ${CMAKE_COMMAND} "-DCORE_TESTS=$<TARGET_FILE:mg_core_tests>" "-DCLI=$<TARGET_FILE:midigenesis>"
                     "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/tension_rank" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/tension_rank.cmake")
    set_tests_properties(backlog.cap_0126.ac01_draw_target_tension_curve_bar PROPERTIES PASS_REGULAR_EXPRESSION "tension_rank: OK" TIMEOUT 300)
else()
    add_test(NAME backlog.cap_0126.ac01_draw_target_tension_curve_bar COMMAND mg_core_tests tension_rank_check)
    set_tests_properties(backlog.cap_0126.ac01_draw_target_tension_curve_bar PROPERTIES PASS_REGULAR_EXPRESSION "tension_rank_check: OK" TIMEOUT 300)
endif()

# MG-2632 (extends MG-668, AC-2) backlog.r8_359.ac02: the omitted-target baseline through `studio adherence --baseline`
# (mg_studio_cli, in process) and MCP evaluate.adherence `baseline: true`; without the flag the reports are unchanged.
mg_test_program(mg_core_tests adherence_baseline_check core_standalone/adherence_baseline_check.cpp)
target_link_libraries(adherence_baseline_check PRIVATE mg_studio_cli mg_mcp)
mg_apply_flags(adherence_baseline_check)
add_test(NAME backlog.r8_359.ac02 COMMAND mg_core_tests adherence_baseline_check "${PROJECT_SOURCE_DIR}"
                                          "${CMAKE_CURRENT_BINARY_DIR}/adherence_baseline")
set_tests_properties(backlog.r8_359.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "adherence_baseline_check: OK" TIMEOUT 300)

# MG-2376 (extends MG-214): theme_return across instruments (ac01), the form device `open` asserted on song.mid (ac02)
# and the form review's metrics_label (ac03). Qt-free.
mg_test_program(mg_core_tests mg2376_form_extensions_check core_standalone/mg2376_form_extensions_check.cpp)
target_link_libraries(mg2376_form_extensions_check PRIVATE mg_core)
mg_apply_flags(mg2376_form_extensions_check)
foreach(_mg2376_ac ac01 ac02 ac03)
    add_test(NAME backlog.r8_103.${_mg2376_ac} COMMAND mg_core_tests mg2376_form_extensions_check ${_mg2376_ac})
    set_tests_properties(backlog.r8_103.${_mg2376_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mg2376_form_extensions_check: OK" TIMEOUT 300)
endforeach()

# MG-2303 (extends MG-078): the played-harmony report (ac01 changes, ac03 transitions, ac04 agreement) and the melody and
# voicing chord-fit groups of studio adherence (ac02). Qt-free, planted songs only.
mg_test_program(mg_core_tests mg2303_harmony_report_check core_standalone/mg2303_harmony_report_check.cpp)
target_link_libraries(mg2303_harmony_report_check PRIVATE mg_core)
mg_apply_flags(mg2303_harmony_report_check)
foreach(_mg2303_ac ac01 ac02 ac03 ac04)
    add_test(NAME backlog.r8_030.${_mg2303_ac} COMMAND mg_core_tests mg2303_harmony_report_check ${_mg2303_ac})
    set_tests_properties(backlog.r8_030.${_mg2303_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mg2303_harmony_report_check: OK" TIMEOUT 300)
endforeach()
# MG-2303: the same report from the command line, on a planted song file.
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.studio_harmony_report COMMAND ${CMAKE_COMMAND} "-DTESTS=$<TARGET_FILE:mg_core_tests>"
             "-DSTUDIO=$<TARGET_FILE:midigenesis_studio_core>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/studio_harmony_report"
             -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio_harmony_report.cmake")
    set_tests_properties(cli.studio_harmony_report PROPERTIES PASS_REGULAR_EXPRESSION "studio_harmony_report: OK" TIMEOUT 120)
endif()
# MG-1878: brief adherence by constraint load (rows per number of given fields, descriptive rate). Qt-free.
mg_test_program(mg_core_tests adherence_load_check core_standalone/adherence_load_check.cpp)
target_link_libraries(adherence_load_check PRIVATE mg_core)
mg_apply_flags(adherence_load_check)
add_test(NAME backlog.cap_0352.ac01_show_brief_adherence_constraint_load COMMAND mg_core_tests adherence_load_check)
set_tests_properties(backlog.cap_0352.ac01_show_brief_adherence_constraint_load PROPERTIES PASS_REGULAR_EXPRESSION "adherence_load_check: OK" TIMEOUT 300)
