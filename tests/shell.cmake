# Studio 2.0 Studio 2.0 shell (MG-392..MG-396). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and
# run in every preset including core-only; the Qt shell tests live in tests/gui (globbed) and get their timeouts here.

# MG-392: shared presentation model and command dispatcher (five-view revision oracle, refusal table, log bound).
mg_test_program(mg_core_tests shell_presentation_check core_standalone/shell_presentation_check.cpp)
target_link_libraries(shell_presentation_check PRIVATE mg_core)
mg_apply_flags(shell_presentation_check)
add_test(NAME core.shell_presentation COMMAND mg_core_tests shell_presentation_check)
set_tests_properties(core.shell_presentation PROPERTIES PASS_REGULAR_EXPRESSION "shell_presentation_check: OK" TIMEOUT 300)
# MG-2435 (R8-162 AC-3): the dispatcher's fixed refusal order, every pair of reasons from every source (Qt-free).
mg_test_program(mg_core_tests shell_refusal_order_check core_standalone/shell_refusal_order_check.cpp)
target_link_libraries(shell_refusal_order_check PRIVATE mg_core)
mg_apply_flags(shell_refusal_order_check)
add_test(NAME backlog.r8_162.ac03_dispatcher_refusal_order COMMAND mg_core_tests shell_refusal_order_check)
set_tests_properties(backlog.r8_162.ac03_dispatcher_refusal_order PROPERTIES PASS_REGULAR_EXPRESSION "shell_refusal_order_check: OK" TIMEOUT 300)

# MG-393: workspace switcher state (restore table, digits, 125 one-dispatch switches with the song view unchanged).
mg_test_program(mg_core_tests shell_switcher_check core_standalone/shell_switcher_check.cpp)
target_link_libraries(shell_switcher_check PRIVATE mg_core)
mg_apply_flags(shell_switcher_check)
add_test(NAME core.shell_switcher COMMAND mg_core_tests shell_switcher_check)
set_tests_properties(core.shell_switcher PROPERTIES PASS_REGULAR_EXPRESSION "shell_switcher_check: OK" TIMEOUT 300)
# MG-2483 (R8-210): a damaged saved workspace or level with no open song yet; the song opens afterwards (Qt-free).
mg_test_program(mg_core_tests shell_switcher_pending_check core_standalone/shell_switcher_pending_check.cpp)
target_link_libraries(shell_switcher_pending_check PRIVATE mg_core)
mg_apply_flags(shell_switcher_pending_check)
add_test(NAME backlog.r8_210.ac01_corrupt_preference_pending_project COMMAND mg_core_tests shell_switcher_pending_check)
set_tests_properties(backlog.r8_210.ac01_corrupt_preference_pending_project PROPERTIES PASS_REGULAR_EXPRESSION "shell_switcher_pending_check: OK" TIMEOUT 300)

# MG-2211: back and forward view history (visited places, limit, drift, clear).
mg_test_program(mg_core_tests view_history_check core_standalone/view_history_check.cpp)
target_link_libraries(view_history_check PRIVATE mg_core)
mg_apply_flags(view_history_check)
add_test(NAME core.view_history COMMAND mg_core_tests view_history_check)
set_tests_properties(core.view_history PROPERTIES PASS_REGULAR_EXPRESSION "view_history_check: OK" TIMEOUT 300)

# MG-394: Simple mode brief compiler and first-song flow (refusals, overrides, offline compose, state table, journey).
mg_test_program(mg_core_tests shell_simple_check core_standalone/shell_simple_check.cpp)
target_link_libraries(shell_simple_check PRIVATE mg_core)
mg_apply_flags(shell_simple_check)
add_test(NAME core.shell_simple COMMAND mg_core_tests shell_simple_check)
set_tests_properties(core.shell_simple PROPERTIES PASS_REGULAR_EXPRESSION "shell_simple_check: OK" TIMEOUT 300)

# MG-539: first-run accessibility (alternative next action, playback unavailable, keyboard guide, first run).
mg_test_program(mg_core_tests shell_first_run_check core_standalone/shell_first_run_check.cpp)
target_link_libraries(shell_first_run_check PRIVATE mg_core)
mg_apply_flags(shell_first_run_check)
add_test(NAME core.shell_first_run COMMAND mg_core_tests shell_first_run_check)
set_tests_properties(core.shell_first_run PROPERTIES PASS_REGULAR_EXPRESSION "shell_first_run_check: OK" TIMEOUT 300)

# MG-395: workspace layouts (panel catalog, Simple subset of Professional, Professional union = catalog, keys).
mg_test_program(mg_core_tests shell_layout_check core_standalone/shell_layout_check.cpp)
target_link_libraries(shell_layout_check PRIVATE mg_core)
mg_apply_flags(shell_layout_check)
add_test(NAME core.shell_layout COMMAND mg_core_tests shell_layout_check)
set_tests_properties(core.shell_layout PROPERTIES PASS_REGULAR_EXPRESSION "shell_layout_check: OK" TIMEOUT 300)

# MG-396: global transport readout (2,000 random positions vs a tick-stepping reference; key/meter/tempo; loop range).
mg_test_program(mg_core_tests shell_transport_check core_standalone/shell_transport_check.cpp)
target_link_libraries(shell_transport_check PRIVATE mg_core)
mg_apply_flags(shell_transport_check)
add_test(NAME core.shell_transport COMMAND mg_core_tests shell_transport_check)
set_tests_properties(core.shell_transport PROPERTIES PASS_REGULAR_EXPRESSION "shell_transport_check: OK" TIMEOUT 300)

# MG-397: global project header (contract table, 200 random save-tracker sequences, drafts, providers, elision).
mg_test_program(mg_core_tests shell_header_check core_standalone/shell_header_check.cpp)
target_link_libraries(shell_header_check PRIVATE mg_core)
mg_apply_flags(shell_header_check)
add_test(NAME core.shell_header COMMAND mg_core_tests shell_header_check)
set_tests_properties(core.shell_header PROPERTIES PASS_REGULAR_EXPRESSION "shell_header_check: OK" TIMEOUT 300)

# MG-398: context inspector (contract table, 300 random selections vs an oracle, edits and lock refusals).
mg_test_program(mg_core_tests shell_inspector_check core_standalone/shell_inspector_check.cpp)
target_link_libraries(shell_inspector_check PRIVATE mg_core)
mg_apply_flags(shell_inspector_check)
add_test(NAME core.shell_inspector COMMAND mg_core_tests shell_inspector_check)
set_tests_properties(core.shell_inspector PROPERTIES PASS_REGULAR_EXPRESSION "shell_inspector_check: OK" TIMEOUT 300)

# MG-399: dock consolidation table (old docks -> merged tabs, catalog, duplicate decisions).
mg_test_program(mg_core_tests shell_consolidation_check core_standalone/shell_consolidation_check.cpp)
target_link_libraries(shell_consolidation_check PRIVATE mg_core)
mg_apply_flags(shell_consolidation_check)
add_test(NAME core.shell_consolidation COMMAND mg_core_tests shell_consolidation_check)
set_tests_properties(core.shell_consolidation PROPERTIES PASS_REGULAR_EXPRESSION "shell_consolidation_check: OK" TIMEOUT 300)

# MG-400: notification center (coalescing, sticky errors, banner, bound, job counts).
mg_test_program(mg_core_tests shell_notifications_check core_standalone/shell_notifications_check.cpp)
target_link_libraries(shell_notifications_check PRIVATE mg_core)
mg_apply_flags(shell_notifications_check)
add_test(NAME core.shell_notifications COMMAND mg_core_tests shell_notifications_check)
set_tests_properties(core.shell_notifications PROPERTIES PASS_REGULAR_EXPRESSION "shell_notifications_check: OK" TIMEOUT 300)

# MG-401: command palette search (ranking, availability order, aliases, music-term queries).
mg_test_program(mg_core_tests shell_palette_check core_standalone/shell_palette_check.cpp)
target_link_libraries(shell_palette_check PRIVATE mg_core)
mg_apply_flags(shell_palette_check)
add_test(NAME core.shell_palette COMMAND mg_core_tests shell_palette_check)
set_tests_properties(core.shell_palette PROPERTIES PASS_REGULAR_EXPRESSION "shell_palette_check: OK" TIMEOUT 300)
# MG-2789: palette history (recent ids, use counts, history-aware ranking), Qt-free.
mg_test_program(mg_core_tests shell_palette_history_check core_standalone/shell_palette_history_check.cpp)
target_link_libraries(shell_palette_history_check PRIVATE mg_core)
mg_apply_flags(shell_palette_history_check)
add_test(NAME backlog.r8_516.ac01_core COMMAND mg_core_tests shell_palette_history_check)
set_tests_properties(backlog.r8_516.ac01_core PROPERTIES PASS_REGULAR_EXPRESSION "shell_palette_history_check: OK" TIMEOUT 300)

# MG-402: responsive layout policy (fold text round trip, auto fold/unfold planner vs brute force, critical table, keys).
mg_test_program(mg_core_tests shell_responsive_check core_standalone/shell_responsive_check.cpp)
target_link_libraries(shell_responsive_check PRIVATE mg_core)
mg_apply_flags(shell_responsive_check)
add_test(NAME core.shell_responsive COMMAND mg_core_tests shell_responsive_check)
set_tests_properties(core.shell_responsive PROPERTIES PASS_REGULAR_EXPRESSION "shell_responsive_check: OK" TIMEOUT 300)
# MG-1077: recovery catalogue (one cause and action sentence per brief and export code; generic fallback).
mg_test_program(mg_core_tests shell_recovery_check core_standalone/shell_recovery_check.cpp)
target_link_libraries(shell_recovery_check PRIVATE mg_core)
mg_apply_flags(shell_recovery_check)
add_test(NAME core.shell_recovery COMMAND mg_core_tests shell_recovery_check)
set_tests_properties(core.shell_recovery PROPERTIES PASS_REGULAR_EXPRESSION "shell_recovery_check: OK" TIMEOUT 300)
# MG-3461: every network refusal code raised under src/qt has a recovery entry; the planted run must name net.planted.
add_test(NAME core.net_recovery_codes COMMAND ${CMAKE_COMMAND} "-DSRC=${CMAKE_SOURCE_DIR}"
         -P "${CMAKE_CURRENT_LIST_DIR}/core_standalone/net_recovery_codes.cmake")
set_tests_properties(core.net_recovery_codes PROPERTIES PASS_REGULAR_EXPRESSION "net-recovery-codes: OK codes=" TIMEOUT 300)
add_test(NAME core.net_recovery_codes_planted COMMAND ${CMAKE_COMMAND} "-DSRC=${CMAKE_SOURCE_DIR}"
         "-DEXTRA=${CMAKE_CURRENT_LIST_DIR}/core_standalone/fixtures/net_planted.cpp.txt"
         -P "${CMAKE_CURRENT_LIST_DIR}/core_standalone/net_recovery_codes.cmake")
set_tests_properties(core.net_recovery_codes_planted PROPERTIES PASS_REGULAR_EXPRESSION "missing recovery entry: net.planted" TIMEOUT 300)

# MG-403: semantic icons (16 embedded MG-312 drawings, subset parser, distinct shapes, status words) and theme choice.
mg_test_program(mg_core_tests shell_icons_check core_standalone/shell_icons_check.cpp)
target_link_libraries(shell_icons_check PRIVATE mg_core)
mg_apply_flags(shell_icons_check)
add_test(NAME core.shell_icons COMMAND mg_core_tests shell_icons_check)
set_tests_properties(core.shell_icons PROPERTIES PASS_REGULAR_EXPRESSION "shell_icons_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests shell_theme_check core_standalone/shell_theme_check.cpp)
target_link_libraries(shell_theme_check PRIVATE mg_core)
mg_apply_flags(shell_theme_check)
add_test(NAME core.shell_theme COMMAND mg_core_tests shell_theme_check)
set_tests_properties(core.shell_theme PROPERTIES PASS_REGULAR_EXPRESSION "shell_theme_check: OK" TIMEOUT 300)
# MG-403 docs.artwork: mg_repo_check artwork, tests/repo_check/batches/r6-260.cmake (MG-836).

# MG-404: session view restore (view text codec, damaged texts, reconcile, per-branch view preferences without a revision).
mg_test_program(mg_core_tests shell_view_session_check core_standalone/shell_view_session_check.cpp)
target_link_libraries(shell_view_session_check PRIVATE mg_core)
mg_apply_flags(shell_view_session_check)
add_test(NAME core.shell_view_session COMMAND mg_core_tests shell_view_session_check)
set_tests_properties(core.shell_view_session PROPERTIES PASS_REGULAR_EXPRESSION "shell_view_session_check: OK" TIMEOUT 300)
# MG-1620 (CAP-0225 AC-2): an oversized view is refused with the view message and the song is still saved.
mg_test_program(mg_core_tests view_oversize_check core_standalone/view_oversize_check.cpp)
target_link_libraries(view_oversize_check PRIVATE mg_core)
mg_apply_flags(view_oversize_check)
add_test(NAME backlog.cap_0225.ac02_oversized_preference_refused_song_saved COMMAND mg_core_tests view_oversize_check)
set_tests_properties(backlog.cap_0225.ac02_oversized_preference_refused_song_saved PROPERTIES
    PASS_REGULAR_EXPRESSION "view_oversize_check: OK" TIMEOUT 300)

# MG-405: auxiliary windows (registry slots and limits, placement on the current monitors).
mg_test_program(mg_core_tests shell_aux_windows_check core_standalone/shell_aux_windows_check.cpp)
target_link_libraries(shell_aux_windows_check PRIVATE mg_core)
mg_apply_flags(shell_aux_windows_check)
add_test(NAME core.shell_aux_windows COMMAND mg_core_tests shell_aux_windows_check)
set_tests_properties(core.shell_aux_windows PROPERTIES PASS_REGULAR_EXPRESSION "shell_aux_windows_check: OK" TIMEOUT 300)

# MG-406 shell integration (startup choice, preference table, parity report)
mg_test_program(mg_core_tests shell_integration_check core_standalone/shell_integration_check.cpp)
target_link_libraries(shell_integration_check PRIVATE mg_core)
mg_apply_flags(shell_integration_check)
add_test(NAME core.shell_integration COMMAND mg_core_tests shell_integration_check)
set_tests_properties(core.shell_integration PROPERTIES PASS_REGULAR_EXPRESSION "shell_integration_check: OK" TIMEOUT 300)

if(MIDIGENESIS_BUILD_QT)
    # Suites that start the studio window (and its single transport). They run side by side: each QtTest process has its
    # own settings store and data folders (tests/support/mg_test_main.h; see tests/qt/CMakeLists.txt).
    foreach(_mg_shell_test IN ITEMS test_shell_presentation test_workspace_switcher test_simple_mode test_professional_mode
                                    test_global_transport test_project_header
                                    test_context_inspector test_dock_consolidation test_notifications test_command_palette
                                    test_theme_tokens test_session_view_restore
                                    test_aux_windows test_shell_parity)
        if(TEST ${_mg_shell_test})
            set_tests_properties(${_mg_shell_test} PROPERTIES TIMEOUT 300)
        endif()
    endforeach()
    # MG-1620 (CAP-0225 AC-2, studio window split): the oversized view message in the studio, once per view, song saved.
    if(TEST test_mg1620_view_refusal)
        add_test(NAME backlog.cap_0225.ac02_studio_view_refusal_shown_once COMMAND mg_studio_tests test_mg1620_view_refusal)
        set_tests_properties(backlog.cap_0225.ac02_studio_view_refusal_shown_once PROPERTIES TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
    # test_professional_mode failed under parallel load and passed on the rerun (chore 2026-12-05), so
    # a wider bound for its several window starts under machine-wide load (other slots and gates).
    if(TEST test_professional_mode)
        set_tests_properties(test_professional_mode PROPERTIES TIMEOUT 600)
    endif()
    # MG-402: the responsive layout suite again at 150% and 200% toolkit scale (offscreen), as MG-534 does.
    # Kept RUN_SERIAL at all three scales (MG-1197 proof, 2026-12-10): beside the parallel suite at -j 24 the 150% run hung
    # in foldAndUnfoldEachArea until its 300 s timeout (normally about 7 s); the same program runs at every scale.
    if(TEST test_responsive_layout)
        set_tests_properties(test_responsive_layout PROPERTIES RUN_SERIAL TRUE TIMEOUT 300
                             ENVIRONMENT_MODIFICATION "QT_SCALE_FACTOR=set:1")
        foreach(_scale "150;1.5" "200;2")
            list(GET _scale 0 _pct)
            list(GET _scale 1 _factor)
            add_test(NAME test_responsive_layout_${_pct} COMMAND mg_studio_tests test_responsive_layout)
            set_tests_properties(test_responsive_layout_${_pct} PROPERTIES RUN_SERIAL TRUE TIMEOUT 300
                ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins"
                ENVIRONMENT_MODIFICATION "QT_SCALE_FACTOR=set:${_factor}")
        endforeach()
    endif()
    # MG-403: themes and icons again at 200% toolkit scale (icons drawn at the device pixel ratio).
    if(TEST test_theme_tokens)
        set_tests_properties(test_theme_tokens PROPERTIES ENVIRONMENT_MODIFICATION "QT_SCALE_FACTOR=set:1")
        add_test(NAME test_theme_tokens_200 COMMAND mg_studio_tests test_theme_tokens)
        set_tests_properties(test_theme_tokens_200 PROPERTIES TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins"
            ENVIRONMENT_MODIFICATION "QT_SCALE_FACTOR=set:2")
    endif()
endif()

# MG-598: catalogue-driven command palette (Qt-free builder over the embedded MG-584 catalogue; studio half below).
mg_test_program(mg_core_tests shell_palette_catalogue_check core_standalone/shell_palette_catalogue_check.cpp)
target_link_libraries(shell_palette_catalogue_check PRIVATE mg_core)
mg_apply_flags(shell_palette_catalogue_check)
add_test(NAME core.shell_palette_catalogue COMMAND mg_core_tests shell_palette_catalogue_check)
set_tests_properties(core.shell_palette_catalogue PROPERTIES PASS_REGULAR_EXPRESSION "shell_palette_catalogue_check: OK" TIMEOUT 300)
if(MIDIGENESIS_BUILD_QT AND TARGET test_palette_catalogue)
    # The oracle is the catalogue file in the source tree (not the embedded copy).
    target_compile_definitions(test_palette_catalogue PRIVATE MG_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    set_tests_properties(test_palette_catalogue PROPERTIES TIMEOUT 300)
endif()

# MG-599: panel help and guided empty states (catalogue file in the source tree is the oracle).
if(MIDIGENESIS_BUILD_QT AND TARGET test_panel_help)
    target_compile_definitions(test_panel_help PRIVATE MG_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    set_tests_properties(test_panel_help PROPERTIES TIMEOUT 300)
    # MG-2585: an empty section, the help view, the Session tab, Jobs and the empty library, each by what is shown.
    get_test_property(test_panel_help ENVIRONMENT _mg2585_env)
    foreach(_mg2585 "ac01_empty_section_vs_song emptySectionVsSong" "ac01_help_view_fields_escape helpViewFieldsAndEscape"
                    "ac01_session_tab_guidance sessionTabGuidance" "ac02_jobs_never_rendered jobsNeverRendered"
                    "ac03_empty_library_rendered emptyLibraryRendered")
        string(REPLACE " " ";" _mg2585 "${_mg2585}")
        list(GET _mg2585 0 _mg2585_name)
        list(GET _mg2585 1 _mg2585_slot)
        add_test(NAME backlog.r8_312.${_mg2585_name} COMMAND mg_studio_tests test_panel_help ${_mg2585_slot})
        set_tests_properties(backlog.r8_312.${_mg2585_name} PROPERTIES TIMEOUT 300 ENVIRONMENT "${_mg2585_env}")
    endforeach()
endif()

# MG-1075: develop-idea helper (hook bars, accompaniment tracks, scope words, stale refusal).
mg_test_program(mg_core_tests develop_idea_check core_standalone/develop_idea_check.cpp)
target_link_libraries(develop_idea_check PRIVATE mg_core)
mg_apply_flags(develop_idea_check)
add_test(NAME core.develop_idea COMMAND mg_core_tests develop_idea_check)
set_tests_properties(core.develop_idea PROPERTIES PASS_REGULAR_EXPRESSION "develop_idea_check: OK" TIMEOUT 300)
