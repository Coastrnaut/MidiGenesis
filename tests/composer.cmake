# Studio 2.0 AI composer workspace (MG-447..). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in
# every preset including core-only; the Qt panel tests live in tests/gui (globbed) and get their timeouts here.

# MG-447: natural-language brief (round trip, strict parse, validation table, conversion oracle, no dispatch while typing,
# save before dispatch, failing saves give no ticket, reopen restores, malformed stored draft reported).
mg_test_program(mg_core_tests composer_brief_check core_standalone/composer_brief_check.cpp)
target_link_libraries(composer_brief_check PRIVATE mg_core)
mg_apply_flags(composer_brief_check)
add_test(NAME core.composer_brief COMMAND mg_core_tests composer_brief_check)
set_tests_properties(core.composer_brief PROPERTIES PASS_REGULAR_EXPRESSION "composer_brief_check: OK" TIMEOUT 300)

# MG-448: quick-start flow (draft round trip, folder-name and location tables, provider options with offline first,
# missing profile reported, step machine, brief and provider choice stored in one checkpoint before generation).
mg_test_program(mg_core_tests composer_quickstart_check core_standalone/composer_quickstart_check.cpp)
target_link_libraries(composer_quickstart_check PRIVATE mg_core)
mg_apply_flags(composer_quickstart_check)
add_test(NAME core.composer_quickstart COMMAND mg_core_tests composer_quickstart_check)
set_tests_properties(core.composer_quickstart PROPERTIES PASS_REGULAR_EXPRESSION "composer_quickstart_check: OK" TIMEOUT 300 RESOURCE_LOCK composer_quickstart)
# MG-2777 ac03/ac06: a POSIX song location is accepted: proven on Linux and macOS CI; on Windows the same check proves a
# POSIX path is still refused there.
foreach(_ac ac03 ac06)
  add_test(NAME backlog.r8_504.${_ac} COMMAND mg_core_tests composer_quickstart_check)
  set_tests_properties(backlog.r8_504.${_ac} PROPERTIES PASS_REGULAR_EXPRESSION "composer_quickstart_check: OK" TIMEOUT 300 RESOURCE_LOCK composer_quickstart)
endforeach()

# MG-449: prompt templates (schema refusals, hidden-character / override / artist tables, every built-in template
# renders a valid brief equal to its preview, typed-value refusals, catalogue properties).
mg_test_program(mg_core_tests composer_templates_check core_standalone/composer_templates_check.cpp)
target_link_libraries(composer_templates_check PRIVATE mg_core)
mg_apply_flags(composer_templates_check)
add_test(NAME core.composer_templates COMMAND mg_core_tests composer_templates_check)
set_tests_properties(core.composer_templates PROPERTIES PASS_REGULAR_EXPRESSION "composer_templates_check: OK" TIMEOUT 300)

# MG-450: prompt history (record with the branch head, reopen, search oracle, reuse, erase without touching the song,
# refusals, saved and recorded before dispatch).
mg_test_program(mg_core_tests composer_history_check core_standalone/composer_history_check.cpp)
target_link_libraries(composer_history_check PRIVATE mg_core)
mg_apply_flags(composer_history_check)
add_test(NAME core.composer_history COMMAND mg_core_tests composer_history_check)
set_tests_properties(core.composer_history PROPERTIES PASS_REGULAR_EXPRESSION "composer_history_check: OK" TIMEOUT 300)

# MG-451: plan card (fixture against oracles for sections, chords, themes, tracks and duration; advanced MGL text
# re-parses to an equal plan for the fixture, model examples and lead composer plans; nothing is written).
mg_test_program(mg_core_tests composer_plan_card_check core_standalone/composer_plan_card_check.cpp)
target_link_libraries(composer_plan_card_check PRIVATE mg_core)
mg_apply_flags(composer_plan_card_check)
add_test(NAME core.composer_plan_card COMMAND mg_core_tests composer_plan_card_check)
set_tests_properties(core.composer_plan_card PROPERTIES PASS_REGULAR_EXPRESSION "composer_plan_card_check: OK" TIMEOUT 300)

if(MIDIGENESIS_BUILD_QT)
    # MG-450: prompt history on a real SQLite file (reopen, erased words absent from the file, schema 8, upgrade from 7).
    mg_add_qtest(mg_qt_tests test_prompt_history_sqlite workspace_qt/test_prompt_history_sqlite.cpp)
    target_link_libraries(test_prompt_history_sqlite PRIVATE mg_workspace_qt Qt6::Sql)
    # Panels attach on-disk workspaces in temporary folders and read the process-wide transport counters.
    foreach(_mg_composer_test IN ITEMS test_brief_panel test_quick_start_wizard test_template_panel test_prompt_history_panel test_plan_card_panel)
        if(TEST ${_mg_composer_test})
            set_tests_properties(${_mg_composer_test} PROPERTIES TIMEOUT 180)
        endif()
    endforeach()
endif()

# MG-1417: undeclared cross-track links in the album check (shared six-note figures not declared in the bible, declared
# figures counted apart, repeated notes skipped, not-applicable album, planted declared-only failure, exact counts past
# the 8 listed figures, refusals, deterministic bytes, MG-695 results unchanged). Written and compiled; run in the
# owner's final test run (2026-12-12 direction).
mg_test_program(mg_core_tests album_undeclared_links_check "${PROJECT_SOURCE_DIR}/tests/album/checks/album_undeclared_links_check.cpp")
target_link_libraries(album_undeclared_links_check PRIVATE mg_core)
mg_apply_flags(album_undeclared_links_check)
add_test(NAME core.album_links_undeclared COMMAND mg_core_tests album_undeclared_links_check)
set_tests_properties(core.album_links_undeclared PROPERTIES PASS_REGULAR_EXPRESSION "album_undeclared_links_check: OK" TIMEOUT 300)

# MG-1418: the optional `intended` mark of a relation-plan pair: round trip, unmarked plans keep their keys and bytes,
# non-boolean marks refused, no validation change. Written and compiled; run in the owner's final test run.
mg_test_program(mg_core_tests relation_plan_intended_check "${PROJECT_SOURCE_DIR}/tests/album/checks/relation_plan_intended_check.cpp")
target_link_libraries(relation_plan_intended_check PRIVATE mg_core)
mg_apply_flags(relation_plan_intended_check)
add_test(NAME core.album_relation_plan_intended COMMAND mg_core_tests relation_plan_intended_check)
set_tests_properties(core.album_relation_plan_intended PROPERTIES PASS_REGULAR_EXPRESSION "relation_plan_intended_check: OK" TIMEOUT 300)

# MG-1288 (backlog.cap_0002.ac01): no tempo or metre nobody chose is sent to the planner
# (specs/1288-mg-1288-privacy-provider-mgl-plan-and-diagnostics-musician-interact).
mg_test_program(mg_core_tests plan_unstated_tempo_check core_standalone/plan_unstated_tempo_check.cpp)
target_link_libraries(plan_unstated_tempo_check PRIVATE mg_core)
mg_apply_flags(plan_unstated_tempo_check)
add_test(NAME backlog.cap_0002.ac01_leave_tempo_metre_unset_unless_state COMMAND mg_core_tests plan_unstated_tempo_check)
set_tests_properties(backlog.cap_0002.ac01_leave_tempo_metre_unset_unless_state PROPERTIES
    PASS_REGULAR_EXPRESSION "plan_unstated_tempo_check: OK" TIMEOUT 300)
# MG-2222 (backlog.cap_0581.ac01): tempo, key and metre reach the planner only as the person set them, marked stated
# (specs/2222-mg-2222-cc-007-planner-prompt-tempo-key-and-metre-only-as-the-person).
mg_test_program(mg_core_tests plan_stated_values_check core_standalone/plan_stated_values_check.cpp)
target_link_libraries(plan_stated_values_check PRIVATE mg_core)
mg_apply_flags(plan_stated_values_check)
add_test(NAME backlog.cap_0581.ac01 COMMAND mg_core_tests plan_stated_values_check)
set_tests_properties(backlog.cap_0581.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "plan_stated_values_check: OK" TIMEOUT 300)
# MG-1985: section-end cadences read in the key in force (a half cadence after a modulation is not read as perfect in
# the old key; planted whole-song-key reading rejected).
mg_test_program(mg_core_tests section_cadence_check "${PROJECT_SOURCE_DIR}/tests/album/checks/section_cadence_check.cpp")
target_link_libraries(section_cadence_check PRIVATE mg_core)
mg_apply_flags(section_cadence_check)
add_test(NAME album.cadence_across_key_change COMMAND mg_core_tests section_cadence_check)
set_tests_properties(album.cadence_across_key_change PROPERTIES PASS_REGULAR_EXPRESSION "section_cadence_check: OK" TIMEOUT 300)
# MG-1986: transition detectors (thinning, sweep, ramp) by the rules of the transition design doc, planted songs and controls.
mg_test_program(mg_core_tests transition_detectors_check "${PROJECT_SOURCE_DIR}/tests/album/checks/transition_detectors_check.cpp")
target_link_libraries(transition_detectors_check PRIVATE mg_core)
mg_apply_flags(transition_detectors_check)
add_test(NAME album.transition_detectors COMMAND mg_core_tests transition_detectors_check)
set_tests_properties(album.transition_detectors PROPERTIES PASS_REGULAR_EXPRESSION "transition_detectors_check: OK" TIMEOUT 300)
# MG-1549 (CAP-0185 AC-3): the transition window length is a setting the detectors use (2-bar devices found with 2
# bars, missed with 1; default report unchanged; windows outside 1..8 refused).
mg_test_program(mg_core_tests mg1549_transition_window_check "${PROJECT_SOURCE_DIR}/tests/album/checks/mg1549_transition_window_check.cpp")
target_link_libraries(mg1549_transition_window_check PRIVATE mg_core)
mg_apply_flags(mg1549_transition_window_check)
add_test(NAME backlog.cap_0185.ac03_transition_window_setting_used COMMAND mg_core_tests mg1549_transition_window_check)
set_tests_properties(backlog.cap_0185.ac03_transition_window_setting_used PROPERTIES
    PASS_REGULAR_EXPRESSION "mg1549_transition_window_check: OK" TIMEOUT 300)
# MG-1879: hook links between album tracks (a song's recurring figure found in another song above chance).
mg_test_program(mg_core_tests album_hook_links_check "${PROJECT_SOURCE_DIR}/tests/album/checks/album_hook_links_check.cpp")
target_link_libraries(album_hook_links_check PRIVATE mg_core)
mg_apply_flags(album_hook_links_check)
add_test(NAME album.hook_links COMMAND mg_core_tests album_hook_links_check)
set_tests_properties(album.hook_links PROPERTIES PASS_REGULAR_EXPRESSION "album_hook_links_check: OK" TIMEOUT 300)
# MG-1590 (CAP-0215 AC-1): composer session statuses match the real save outcome (a failed save never shows saved).
if(TARGET test_composer_save_status)
    set_tests_properties(test_composer_save_status PROPERTIES TIMEOUT 300)
    get_test_property(test_composer_save_status ENVIRONMENT _mg1590_env)
    add_test(NAME backlog.cap_0215.ac01_status_text_matches_outcome COMMAND mg_studio_tests test_composer_save_status)
    set_tests_properties(backlog.cap_0215.ac01_status_text_matches_outcome PROPERTIES
        ENVIRONMENT "${_mg1590_env}" TIMEOUT 300)
endif()

# MG-1593 (CAP-0217 AC-1): role tool turns and role tools off on main (mock provider only).
if(TARGET test_role_tool_option)
    set_tests_properties(test_role_tool_option PROPERTIES TIMEOUT 600)
    get_test_property(test_role_tool_option ENVIRONMENT _mg1593_env)
    add_test(NAME backlog.cap_0217.ac01_port_role_tool_option_main_product COMMAND mg_studio_tests test_role_tool_option)
    set_tests_properties(backlog.cap_0217.ac01_port_role_tool_option_main_product PROPERTIES
        ENVIRONMENT "${_mg1593_env}" TIMEOUT 600)
endif()

# MG-1596 (CAP-0218 AC-3): the album loop panel runs the loop offline and its live view matches
# `studio auto album-status` for the same run (MG_WS names the midigenesis_ws binary; offline only, nothing is sent).
if(TARGET test_album_loop_panel)
    target_compile_definitions(test_album_loop_panel PRIVATE MG_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    set_tests_properties(test_album_loop_panel PROPERTIES TIMEOUT 900)
    if(TARGET midigenesis_ws)
        get_test_property(test_album_loop_panel ENVIRONMENT _mg1596_env)
        add_test(NAME backlog.cap_0218.ac03_album_loop_panel_live COMMAND mg_studio_tests test_album_loop_panel)
        set_tests_properties(backlog.cap_0218.ac03_album_loop_panel_live PROPERTIES
            ENVIRONMENT "${_mg1596_env};MG_WS=$<TARGET_FILE:midigenesis_ws>" TIMEOUT 900)
    endif()
endif()

# MG-2204: the album cue sheet and the transition preview (lengths through tempo changes, starts and gaps, CSV quoting,
# note windows and cuts, tempo and controller carry, channel and program rules, planted faults, refusals, same bytes).
mg_test_program(mg_core_tests album_cues_check "${PROJECT_SOURCE_DIR}/tests/album/checks/album_cues_check.cpp")
target_link_libraries(album_cues_check PRIVATE mg_core)
mg_apply_flags(album_cues_check)
add_test(NAME core.album_cues COMMAND mg_core_tests album_cues_check)
set_tests_properties(core.album_cues PROPERTIES PASS_REGULAR_EXPRESSION "album_cues_check: OK" TIMEOUT 300)
# MG-1615 (CAP-0224 AC-1): six long Unicode titles give valid song folders, created and found in a scratch folder, and
# every song keeps its full title. Runs on Windows, Linux and macOS CI.
mg_test_program(mg_core_tests unicode_title_folder_check core_standalone/unicode_title_folder_check.cpp)
target_link_libraries(unicode_title_folder_check PRIVATE mg_core)
mg_apply_flags(unicode_title_folder_check)
add_test(NAME backlog.cap_0224.ac01_unicode_title_valid_folder COMMAND mg_core_tests unicode_title_folder_check)
set_tests_properties(backlog.cap_0224.ac01_unicode_title_valid_folder PROPERTIES PASS_REGULAR_EXPRESSION "unicode_title_folder_check: OK" TIMEOUT 300)
