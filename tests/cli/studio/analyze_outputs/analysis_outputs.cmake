# the platform plan G4 (MG-920..MG-923): tests of the analysis-output commands that replace experiment Python. Included once from
# tests/CMakeLists.txt. Core checks are Qt-free (mg_core_tests); CLI checks run the real studio hosts on development
# fixtures and synthetic files only (never an R6-004 song or brief, a registered input or out/r6-holdout).
set(_r7g4_dir "${CMAKE_CURRENT_LIST_DIR}")

# ---- MG-920: studio analyze form-score ----
mg_test_program(mg_core_tests r7_form_score_check "${_r7g4_dir}/form_score_check.cpp")
target_link_libraries(r7_form_score_check PRIVATE mg_core)
mg_apply_flags(r7_form_score_check)
add_test(NAME core.r7_form_score COMMAND mg_core_tests r7_form_score_check)
set_tests_properties(core.r7_form_score PROPERTIES PASS_REGULAR_EXPRESSION "r7_form_score_check: OK" TIMEOUT 300)

if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r7_form_score
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_form_score"
                -P "${_r7g4_dir}/form_score_cli.cmake")
    set_tests_properties(cli.r7_form_score PROPERTIES PASS_REGULAR_EXPRESSION "r7_form_score_cli: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()

# ---- MG-4172: studio analyze form-review (the MG-214 form review) on the real executables ----
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.mg4172_form_review
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DEXAMPLES=${PROJECT_SOURCE_DIR}/examples" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg4172_form_review"
                -P "${_r7g4_dir}/form_review_cli.cmake")
    set_tests_properties(cli.mg4172_form_review PROPERTIES PASS_REGULAR_EXPRESSION "mg4172_form_review_cli: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()

# ---- MG-2376: studio analyze form-review --open-end (the form specialist's `open` device) on the real executable ----
if(TARGET midigenesis_ws)
    add_test(NAME cli.mg2376_open_end
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg2376_open_end"
                -P "${_r7g4_dir}/open_end_cli.cmake")
    set_tests_properties(cli.mg2376_open_end PROPERTIES PASS_REGULAR_EXPRESSION "mg2376_open_end_cli: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()

# ---- MG-923: studio lab attributes ----
mg_test_program(mg_core_tests r7_lab_attributes_check "${_r7g4_dir}/lab_attributes_check.cpp")
target_link_libraries(r7_lab_attributes_check PRIVATE mg_core)
mg_apply_flags(r7_lab_attributes_check)
add_test(NAME core.r7_lab_attributes COMMAND mg_core_tests r7_lab_attributes_check "${MG_FIXTURE_DIR}/r7/lab_attributes/oracle.json")
set_tests_properties(core.r7_lab_attributes PROPERTIES PASS_REGULAR_EXPRESSION "r7_lab_attributes_check: OK" TIMEOUT 300)

if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r7_lab_attributes
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_lab_attributes"
                -P "${_r7g4_dir}/lab_attributes_cli.cmake")
    set_tests_properties(cli.r7_lab_attributes PROPERTIES PASS_REGULAR_EXPRESSION "r7_lab_attributes_cli: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()

# ---- MG-921: studio lab seam-table ----
mg_test_program(mg_core_tests r7_seam_table_check "${_r7g4_dir}/seam_table_check.cpp")
target_link_libraries(r7_seam_table_check PRIVATE mg_core)
mg_apply_flags(r7_seam_table_check)
add_test(NAME core.r7_seam_table COMMAND mg_core_tests r7_seam_table_check)
add_test(NAME core.r7_seam_table_mg766_null COMMAND mg_core_tests r7_seam_table_mg766_null)
set_tests_properties(core.r7_seam_table PROPERTIES PASS_REGULAR_EXPRESSION "r7_seam_table_check: OK" TIMEOUT 300)
set_tests_properties(core.r7_seam_table_mg766_null PROPERTIES PASS_REGULAR_EXPRESSION "r7_seam_table_mg766_null: OK" TIMEOUT 300)
# MG-3356 (DRAFT-01): seam rows name the pitch-jump tracks, the density track and the audition bars; planted runs must fail.
foreach(_ac ac01_pitch_jump_tracks ac02_density_track ac03_audition_bars)
    add_test(NAME backlog.mg3356.${_ac} COMMAND mg_core_tests mg3356_seam_attribution attribution)
    set_tests_properties(backlog.mg3356.${_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mg3356_seam_attribution: OK" TIMEOUT 300)
endforeach()
add_test(NAME backlog.mg3356.planted_swap_caught COMMAND mg_core_tests mg3356_seam_attribution planted-swap)
add_test(NAME backlog.mg3356.planted_guess_caught COMMAND mg_core_tests mg3356_seam_attribution planted-guess)
set_tests_properties(backlog.mg3356.planted_swap_caught backlog.mg3356.planted_guess_caught PROPERTIES
                     PASS_REGULAR_EXPRESSION "mg3356_seam_attribution: [0-9]+ failure" TIMEOUT 300)

if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r7_seam_table
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_seam_table" "-DCORE_TESTS=$<TARGET_FILE:mg_core_tests>"
                -P "${_r7g4_dir}/seam_table_cli.cmake")
    set_tests_properties(cli.r7_seam_table PROPERTIES PASS_REGULAR_EXPRESSION "r7_seam_table_cli: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()

# ---- MG-3083: the seam table shows the bar and the cadence of each section end ----
if(TARGET midigenesis_studio_core)
    add_test(NAME cli.seam_table_section_ends
        COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>" "-DPLAN=${_r7g4_dir}/section_ends.mgl"
                -P "${_r7g4_dir}/seam_section_ends.cmake")
    set_tests_properties(cli.seam_table_section_ends PROPERTIES TIMEOUT 120)
endif()

# ---- MG-922: studio lab lock-cases and studio auto log --trace ----
mg_test_program(mg_core_tests r7_lock_cases_check "${_r7g4_dir}/lock_cases_check.cpp")
target_link_libraries(r7_lock_cases_check PRIVATE mg_core)
mg_apply_flags(r7_lock_cases_check)
add_test(NAME core.r7_lock_cases COMMAND mg_core_tests r7_lock_cases_check
         "${PROJECT_SOURCE_DIR}/scripts/experiments/e06/cases.json" "${PROJECT_SOURCE_DIR}/scripts/experiments/e60/cases.json")
add_test(NAME core.r7_auto_trace COMMAND mg_core_tests r7_auto_trace_check)
set_tests_properties(core.r7_lock_cases PROPERTIES PASS_REGULAR_EXPRESSION "r7_lock_cases_check: OK" TIMEOUT 300)
set_tests_properties(core.r7_auto_trace PROPERTIES PASS_REGULAR_EXPRESSION "r7_auto_trace_check: OK" TIMEOUT 300)

if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    add_test(NAME cli.r7_lock_cases
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_lock_cases"
                -P "${_r7g4_dir}/lock_cases_cli.cmake")
    add_test(NAME cli.r7_auto_trace
        COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
                "-DFIXTURES=${MG_FIXTURE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_auto_trace"
                -P "${_r7g4_dir}/auto_trace_cli.cmake")
    set_tests_properties(cli.r7_lock_cases PROPERTIES PASS_REGULAR_EXPRESSION "r7_lock_cases_cli: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    set_tests_properties(cli.r7_auto_trace PROPERTIES PASS_REGULAR_EXPRESSION "r7_auto_trace_cli: OK" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
endif()
