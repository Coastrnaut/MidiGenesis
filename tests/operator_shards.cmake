# MG-1204: shards 2..4 of the two heavy studio client checks (client/CLI parity and authored-script replay). The client
# feature file registers shard 1 under the old name and records the other shards in the global property MG1204_SHARDS;
# this file registers them. Each shard runs the same check script with `-DSHARD=K/4`, its own WORK folder and its own
# temporary root, reserves PROCESSORS 6 of the gate's -j 24 slots instead of RUN_SERIAL, and has a COST of its measured
# seconds. Names and case split: specs/1204-mg-1204-serial-tests-parallel/evidence/test-name-map.md. Included from
# tests/CMakeLists.txt before the tier labels.
get_property(_mg1204_shards GLOBAL PROPERTY MG1204_SHARDS)
foreach(_mg1204_tn IN LISTS _mg1204_shards)
    get_property(_mg1204_f GLOBAL PROPERTY "MG1204_SHARD_${_mg1204_tn}")
    list(GET _mg1204_f 0 _mg1204_k)
    list(GET _mg1204_f 1 _mg1204_work)
    list(GET _mg1204_f 2 _mg1204_ws)
    list(GET _mg1204_f 3 _mg1204_script)
    list(GET _mg1204_f 4 _mg1204_label)
    list(GET _mg1204_f 5 _mg1204_timeout)
    list(GET _mg1204_f 6 _mg1204_pass)
    list(GET _mg1204_f 7 _mg1204_cost)
    add_test(NAME ${_mg1204_tn}
             COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                     "-DWS=${_mg1204_ws}" "-DWORK=${_mg1204_work}" "-DSHARD=${_mg1204_k}/4" -P "${_mg1204_script}")
    set_tests_properties(${_mg1204_tn} PROPERTIES LABELS ${_mg1204_label} TIMEOUT ${_mg1204_timeout}
        PASS_REGULAR_EXPRESSION "${_mg1204_pass}" PROCESSORS 6 COST ${_mg1204_cost}
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    if(TARGET mg_evidence)
        set_property(TEST ${_mg1204_tn} APPEND PROPERTY ENVIRONMENT "MG_EVIDENCE=$<TARGET_FILE:mg_evidence>")
    endif()
    set(_mg1204_tmp "${_mg1204_work}_tmp")
    file(MAKE_DIRECTORY "${_mg1204_tmp}")
    set_property(TEST ${_mg1204_tn} APPEND PROPERTY ENVIRONMENT "TEMP=${_mg1204_tmp};TMP=${_mg1204_tmp};TMPDIR=${_mg1204_tmp}")
endforeach()
