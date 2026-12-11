# MG-752 (R6-196) Python studio client and experiment scaffold checks (`cmake -P` drivers that run client scripts with
# `python -I`): the generated wrapper block, request validation before any program starts, a mock-provider smoke
# session, client/CLI parity, the experiment scaffold with the scripted session driver, freeze integrity, the
# reproducibility lint and the authored-script replay. Included from tests/governance/CMakeLists.txt. Without
# midigenesis_ws the checks that need it print `skip: midigenesis_ws not built` and their OK line. Offline, 0 USD.
if(Python3_FOUND)
    set(_mg752 "${CMAKE_CURRENT_LIST_DIR}/..")
    set(_mg752_ws "")
    if(TARGET midigenesis_ws)
        set(_mg752_ws "$<TARGET_FILE:midigenesis_ws>")
    endif()
    foreach(_t "governance.r6_studio_client_catalog|client/client_catalog|r6_studio_client_catalog: OK|governance|300"
               "governance.r6_studio_client_schema|client/client_schema|r6_studio_client_schema: OK|governance|300"
               "cli.r6_studio_client_smoke|client/client_smoke|r6_studio_client_smoke: OK|cli|600"
               "cli.r6_studio_client_cli_parity|client/client_parity|r6_studio_client_cli_parity: OK|cli|900"
               "governance.r6_experiment_scaffold|scaffold/experiment_scaffold|r6_experiment_scaffold: OK|governance|600"
               "governance.r6_experiment_freeze|scaffold/experiment_freeze|r6_experiment_freeze: OK|governance|300"
               "governance.r6_experiment_script_lint|scaffold/experiment_lint|r6_experiment_script_lint: OK|governance|300"
               "cli.r6_operator_authored_replay|driver/authored_replay|r6_operator_authored_replay: OK|cli|900")
        string(REPLACE "|" ";" _t "${_t}")
        list(GET _t 0 _name)
        list(GET _t 1 _script)
        list(GET _t 2 _pass)
        list(GET _t 3 _label)
        list(GET _t 4 _timeout)
        string(REPLACE "/" "_" _work "${_script}")
        add_test(NAME ${_name}
                 COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                         "-DWS=${_mg752_ws}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg752_${_work}"
                         -P "${_mg752}/${_script}.cmake")
        set_tests_properties(${_name} PROPERTIES LABELS ${_label} TIMEOUT ${_timeout} PASS_REGULAR_EXPRESSION "${_pass}"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
        if(TARGET mg_evidence)  # MG-963: studio.py op forwards to mg_evidence; op-normalize and op-lint run there too
            set_property(TEST ${_name} APPEND PROPERTY ENVIRONMENT "MG_EVIDENCE=$<TARGET_FILE:mg_evidence>")
        endif()
        if(_name STREQUAL "cli.r6_operator_authored_replay" OR _name STREQUAL "cli.r6_studio_client_cli_parity")
            # Heavy multi-process runs, RUN_SERIAL since gates CE/CF/INTEG2 for "CPU contention" (MG-1197 review: each
            # writes only below its own WORK folder and shares no file, folder, port or registry key). MG-1200 (FR-019):
            # each also gets its own temporary root, so nothing it or its children write is shared with a neighbour, and
            # runs beside the rest (proof: specs/1200-.../evidence/repeat-20-serial.md).
            set(_tmp "${CMAKE_CURRENT_BINARY_DIR}/mg752_${_work}_tmp")
            file(MAKE_DIRECTORY "${_tmp}")
            set_property(TEST ${_name} APPEND PROPERTY ENVIRONMENT "TEMP=${_tmp};TMP=${_tmp};TMPDIR=${_tmp}")
            # MG-1200 proofs beside the -j 24 x20 runs: cli_parity passed in 612 s and 366 s, then timed out at 900 s;
            # authored_replay passed 9 times (113-538 s), then timed out at 900 s beside a gate. CPU contention is
            # observed, not assumed: both stay RUN_SERIAL (own TEMP roots kept); no longer timeout used.
            set_property(TEST ${_name} PROPERTY RUN_SERIAL TRUE)
        endif()
        if(_name STREQUAL "governance.r6_studio_client_catalog")
            set_property(TEST ${_name} APPEND PROPERTY LABELS generated-staleness)  # cmake/regen_generated.cmake
        endif()
    endforeach()
endif()
