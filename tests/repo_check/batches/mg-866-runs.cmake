# Batch MG-866 part "runs": checks that run product programs, ported from Python to mg_repo_check subcommands under
# their unchanged CTest names. The program runs go through the job driver of batch R6-277, because mg_repo_check starts
# no process. Parity record tests/repo_check/parity/mg-866-runs.json.
#   journey-record-hygiene  former tests/r6/hardening/check_journey_record_hygiene.py
#   known-answers           former tests/r6/hardening/derive_known_answers.py (selfTest only, no CTest of its own)
#   studio-cli              former tests/cli/studio/core/studio_cli_check.py

function(_mg_866_runs_jobs_test)
    cmake_parse_arguments(JT "" "NAME;CHECK;TIMEOUT;PASS_REGULAR_EXPRESSION" "ARGS" ${ARGN})
    set(arg_defs "")
    set(i 0)
    foreach(arg IN LISTS JT_ARGS)
        list(APPEND arg_defs "-DMG_RC_ARG${i}=${arg}")
        math(EXPR i "${i} + 1")
    endforeach()
    add_test(NAME ${JT_NAME}
        COMMAND ${CMAKE_COMMAND}
            "-DMG_RC_EXE=$<TARGET_FILE:mg_repo_check>"
            "-DMG_RC_CHECK=${JT_CHECK}"
            "-DMG_RC_ROOT=${PROJECT_SOURCE_DIR}"
            "-DMG_RC_WORK=${CMAKE_BINARY_DIR}/repo_check/${JT_NAME}"
            "-DMG_RC_ARGC=${i}"
            ${arg_defs}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/r6-277-jobs.cmake")
    set_tests_properties(${JT_NAME} PROPERTIES TIMEOUT ${JT_TIMEOUT} PASS_REGULAR_EXPRESSION "${JT_PASS_REGULAR_EXPRESSION}")
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "${JT_NAME}\t${JT_CHECK}")
endfunction()

# MG-658 (R6-251): direct test of MG-641 FR-006 (no time stamp, absolute path or UUID-shaped id in journey records) and
# SC-005 (two oracle regenerations byte-identical); regenerates into its own scratch folders (no shared files), the
# process journey (MG-869c harness tests/scripts/round5_cli_journey.py) only where midigenesis_ws and Python are found.
# The Qt bin folder reaches the process journey through the PATH prepend every test gets (ENVIRONMENT_MODIFICATION),
# where the former script added it for its child.
# Offline: scripted mock providers only.
# Empty arguments do not survive the argument list, so an absent program leaves its option out.
set(_mg_866_journey_args --core-tests "$<TARGET_FILE:mg_core_tests>")
if(TARGET midigenesis_ws)
    list(APPEND _mg_866_journey_args --ws "$<TARGET_FILE:midigenesis_ws>")
endif()
if(Python3_EXECUTABLE)
    list(APPEND _mg_866_journey_args --python "${Python3_EXECUTABLE}")
endif()
if(MG_QT_BIN_DIR)
    list(APPEND _mg_866_journey_args --qt-bin "${MG_QT_BIN_DIR}")
endif()
_mg_866_runs_jobs_test(NAME governance.round5_journey_record_hygiene CHECK journey-record-hygiene TIMEOUT 600
    ARGS ${_mg_866_journey_args}
    PASS_REGULAR_EXPRESSION "round5 journey record hygiene: OK")

# MG-662 (R6-061): the studio command family through the executables (midigenesis_ws on a temporary project and
# midigenesis_studio_core on the same input).
if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    set(_mg_866_cli_args --ws "$<TARGET_FILE:midigenesis_ws>" --core "$<TARGET_FILE:midigenesis_studio_core>"
        --song "${MG_FIXTURE_DIR}/mgl/valid/reference_plan.json"
        --schema "${PROJECT_SOURCE_DIR}/docs/cli/schema/studio-envelope.schema.json"
        --scratch "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_cli")
    _mg_866_runs_jobs_test(NAME cli.r6_studio_core CHECK studio-cli TIMEOUT 600
        ARGS core ${_mg_866_cli_args}
        PASS_REGULAR_EXPRESSION "studio_cli_check: OK")
    _mg_866_runs_jobs_test(NAME cli.r6_studio_deterministic CHECK studio-cli TIMEOUT 600
        ARGS deterministic ${_mg_866_cli_args} --transcript "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_deterministic.txt"
        PASS_REGULAR_EXPRESSION "studio_cli_check: OK")
    _mg_866_runs_jobs_test(NAME cli.r6_studio_core_host_parity CHECK studio-cli TIMEOUT 600
        ARGS parity ${_mg_866_cli_args}
        PASS_REGULAR_EXPRESSION "studio_cli_check: OK")
    set_tests_properties(cli.r6_studio_core cli.r6_studio_deterministic cli.r6_studio_core_host_parity PROPERTIES
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
