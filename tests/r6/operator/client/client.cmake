# MG-752 Python studio client and experiment scaffold checks (`cmake -P` drivers that run client scripts with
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
               "cli.studio_client_archive_deep_path|client/client_archive_deep_path|studio_client_archive_deep_path: OK|cli|600"
               "governance.r6_experiment_scaffold|scaffold/experiment_scaffold|r6_experiment_scaffold: OK|governance|600"

               "governance.r6_experiment_design_guards|scaffold/experiment_design_guards|r6_experiment_design_guards: OK|governance|300"
               "governance.r6_experiment_script_lint|scaffold/experiment_lint|r6_experiment_script_lint: OK|governance|300"
               "cli.r6_operator_authored_replay|driver/authored_replay|r6_operator_authored_replay: OK|cli|900")
        string(REPLACE "|" ";" _t "${_t}")
        list(GET _t 0 _name)
        list(GET _t 1 _script)
        list(GET _t 2 _pass)
        list(GET _t 3 _label)
        list(GET _t 4 _timeout)
        string(REPLACE "/" "_" _work "${_script}")
        if(_script STREQUAL "client/client_archive_deep_path")
            set(_work "ad")  # MG-1283: pads its export folders to 200 characters below WORK, so WORK stays short
        endif()
        # MG-1204: the two heavy client checks run as 4 case shards each (`-DSHARD=K/4`): shard 1 keeps the old name
        # and is registered here; shards 2..4 are recorded below and registered by tests/operator_shards.cmake as
        # cli.studio_client_cli_parity.shardK and cli.operator_authored_replay.shardK, each with its own WORK folder and
        # temporary root (old-to-new map: specs/1204-mg-1204-serial-tests-parallel/evidence/test-name-map.md). Instead of RUN_SERIAL (MG-1197 reason
        # "CPU contention": each is a sequential Python driver starting one studio child at a time, sharing no file,
        # folder, port or registry key) each shard reserves PROCESSORS 6 of the gate's -j 24 slots; COST is its measured
        # seconds, so ctest starts the shards early.
        set(_shards 1)
        set(_heavy OFF)
        if(_name STREQUAL "cli.r6_operator_authored_replay" OR _name STREQUAL "cli.r6_studio_client_cli_parity")
            set(_shards 1 2 3 4)
            set(_heavy ON)
        endif()
        # The heavy checks' shard folders use short names (mg752_cp<K> parity, mg752_ar<K> replay): the parity case
        # e057 (archive export) writes staging and extraction paths about 135 characters below WORK, so WORK must stay
        # at or under about 116 characters or the export hits the Windows 260-character limit (measured 2026-12-12:
        # at 118..124 the client and the CLI fail at different steps and the shard reports a parity difference; the
        # gate's tests folder alone is 96 characters, so mg752_client_client_parity_2 (28) was 124).
        set(_short "${_work}")
        if(_script STREQUAL "client/client_parity")
            set(_short "cp")
        elseif(_script STREQUAL "driver/authored_replay")
            set(_short "ar")
        endif()
        foreach(_k IN LISTS _shards)
            set(_tn "${_name}")
            set(_tw "${_work}")
            if(_heavy)
                set(_tw "${_short}${_k}")
            endif()
            set(_shard_arg "")
            if(_heavy)
                set(_shard_arg "-DSHARD=${_k}/4")
                if(NOT _k EQUAL 1)
                    # Recorded for tests/operator_shards.cmake (fields without semicolons, in this order).
                    string(REGEX REPLACE "^cli[.][a-z0-9]+_" "cli." _base "${_name}")
                    if(_script STREQUAL "client/client_parity")
                        set(_cost 80)
                    else()
                        set(_cost 60)
                    endif()
                    set_property(GLOBAL APPEND PROPERTY MG1204_SHARDS "${_base}.shard${_k}")
                    set_property(GLOBAL PROPERTY "MG1204_SHARD_${_base}.shard${_k}"
                        "${_k}" "${CMAKE_CURRENT_BINARY_DIR}/mg752_${_tw}" "${_mg752_ws}"
                        "${_mg752}/${_script}.cmake" "${_label}" "${_timeout}" "${_pass}" "${_cost}")
                    continue()
                endif()
            endif()
            add_test(NAME ${_tn}
                     COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                             "-DWS=${_mg752_ws}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg752_${_tw}" ${_shard_arg}
                             -P "${_mg752}/${_script}.cmake")
            set_tests_properties(${_tn} PROPERTIES LABELS ${_label} TIMEOUT ${_timeout} PASS_REGULAR_EXPRESSION "${_pass}"
                ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
            if(TARGET mg_evidence)  # MG-963: studio.py op forwards to mg_evidence; op-normalize and op-lint run there too
                set_property(TEST ${_tn} APPEND PROPERTY ENVIRONMENT "MG_EVIDENCE=$<TARGET_FILE:mg_evidence>")
            endif()
            if(_heavy)
                set(_tmp "${CMAKE_CURRENT_BINARY_DIR}/mg752_${_tw}_tmp")
                file(MAKE_DIRECTORY "${_tmp}")
                set_property(TEST ${_tn} APPEND PROPERTY ENVIRONMENT "TEMP=${_tmp};TMP=${_tmp};TMPDIR=${_tmp}")
                set_property(TEST ${_tn} PROPERTY PROCESSORS 6)
                if(_script STREQUAL "client/client_parity")
                    set_property(TEST ${_tn} PROPERTY COST 80)
                else()
                    set_property(TEST ${_tn} PROPERTY COST 60)
                endif()
            endif()
        endforeach()
        if(_name STREQUAL "governance.r6_studio_client_catalog")
            set_property(TEST ${_name} APPEND PROPERTY LABELS generated-staleness)  # cmake/regen_generated.cmake
        endif()
    endforeach()
endif()
