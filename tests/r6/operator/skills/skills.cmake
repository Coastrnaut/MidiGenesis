# MG-810 (R6-187) operator skill checks (`cmake -P` drivers running one embedded check script with `python -I`):
# skill frontmatter and runbook hashes, command lines and entry ids, and offline-entry coverage of the family runbooks.
# Included from tests/governance/CMakeLists.txt. Without midigenesis_ws the studio lines and the transcript header are
# not checked (a skip line is printed). Offline, 0 USD.
if(Python3_FOUND)
    set(_mg810_ws "")
    if(TARGET midigenesis_ws)
        set(_mg810_ws "$<TARGET_FILE:midigenesis_ws>")
    endif()
    foreach(_c lint commands cover)
        add_test(NAME governance.r6_operator_skills_${_c}
                 COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                         "-DWS=${_mg810_ws}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg810_skills_${_c}"
                         -P "${CMAKE_CURRENT_LIST_DIR}/skills_${_c}.cmake")
        set_tests_properties(governance.r6_operator_skills_${_c} PROPERTIES LABELS governance TIMEOUT 300
            PASS_REGULAR_EXPRESSION "r6_operator_skills_${_c}: OK"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
