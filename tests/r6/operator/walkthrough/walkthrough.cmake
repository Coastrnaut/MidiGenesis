# MG-814 (R6-197) desktop-app walkthrough checks (`cmake -P` drivers running one embedded check script with
# `python -I`): both forms per step and existing commands and skills; no install step and no settings edit. Included
# from tests/governance/CMakeLists.txt (label docs). Without midigenesis_ws the studio lines are not checked (a skip
# line is printed). Offline, 0 USD.
if(Python3_FOUND)
    set(_mg814_ws "")
    if(TARGET midigenesis_ws)
        set(_mg814_ws "$<TARGET_FILE:midigenesis_ws>")
    endif()
    foreach(_t "docs.r6_operator_desktop_walkthrough|desktop_walkthrough|r6_operator_desktop_walkthrough: OK"
               "docs.r6_operator_walkthrough_no_settings|no_settings|r6_operator_walkthrough_no_settings: OK")
        string(REPLACE "|" ";" _t "${_t}")
        list(GET _t 0 _name)
        list(GET _t 1 _script)
        list(GET _t 2 _pass)
        add_test(NAME ${_name}
                 COMMAND ${CMAKE_COMMAND} "-DPYTHON=${Python3_EXECUTABLE}" "-DREPO=${PROJECT_SOURCE_DIR}"
                         "-DWS=${_mg814_ws}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/mg814_${_script}"
                         -P "${CMAKE_CURRENT_LIST_DIR}/${_script}.cmake")
        set_tests_properties(${_name} PROPERTIES LABELS docs TIMEOUT 300 PASS_REGULAR_EXPRESSION "${_pass}"
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins;QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
