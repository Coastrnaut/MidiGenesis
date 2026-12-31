# MG-640 Song and album guide. Included from tests/CMakeLists.txt. The check reads the live catalogues of the
# built tools (CLI usage texts, tools/list of both MCP servers, the metric catalogue, the preset list), so it is
# registered only where the Qt workspace tools exist (not in the Qt-free core preset). Batch MG-849: the tools
# are started by tests/repo_check/r6-273/song_album_driver.cmake (cmake -P) and the guide is checked by
# `mg_repo_check song-album-guide` (was scripts/song_album_guide_check.py); parity in tests/repo_check/parity/r6-273.json.
# Note: PASS_REGULAR_EXPRESSION never contains a semicolon (CMake would split it into a list of alternatives).
if(TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp AND TARGET midigenesis_mcp AND TARGET mg_repo_check)
    set(_mg640_args
        "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
        "-DMIDIGENESIS=$<TARGET_FILE:midigenesis>" "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DMCP=$<TARGET_FILE:midigenesis_mcp>"
        "-DWS_MCP=$<TARGET_FILE:midigenesis_ws_mcp>" "-DMETRIC_TOOL=$<TARGET_FILE:mg_core_tests>" -DPROGRAM=metric_tool)
    add_test(NAME docs.song_album_guide_mg640 COMMAND ${CMAKE_COMMAND} ${_mg640_args}
        "-DWORK=${CMAKE_BINARY_DIR}/repo_check/docs.song_album_guide_mg640"
        -P "${PROJECT_SOURCE_DIR}/tests/repo_check/r6-273/song_album_driver.cmake")
    set_tests_properties(docs.song_album_guide_mg640 PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "song album guide: [0-9]+ steps, [0-9]+ commands, [0-9]+ tools, [0-9]+ metrics, [0-9]+ presets checked[^ ]* 0 defects")
    add_test(NAME docs.song_album_guide_negative COMMAND ${CMAKE_COMMAND} ${_mg640_args} -DSELF_TEST=ON
        "-DWORK=${CMAKE_BINARY_DIR}/repo_check/docs.song_album_guide_negative"
        -P "${PROJECT_SOURCE_DIR}/tests/repo_check/r6-273/song_album_driver.cmake")
    set_tests_properties(docs.song_album_guide_negative PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "song album guide selftest: all [0-9]+ defects detected")
    # midigenesis_ws and midigenesis_ws_mcp need the Qt runtime and its SQL driver plugin (as docs.check).
    set_tests_properties(docs.song_album_guide_mg640 docs.song_album_guide_negative PROPERTIES
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "docs.song_album_guide_mg640\tsong-album-guide")
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "docs.song_album_guide_negative\tsong-album-guide")
endif()

# MG-4331: three guides say that the studio's network modes do not stop song batches from the command line.
add_test(NAME docs.command_line_batches COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
         -P "${PROJECT_SOURCE_DIR}/tests/docs/command_line_batches/command_line_batches.cmake")
set_tests_properties(docs.command_line_batches PROPERTIES PASS_REGULAR_EXPRESSION "command_line_batches: OK" TIMEOUT 60)

# MG-4437 T013: the privacy guide says that a changed text of the AI verbs' question asks again.
add_test(NAME docs.ai_verbs_consent COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
         -P "${PROJECT_SOURCE_DIR}/tests/docs/ai_verbs_consent/ai_verbs_consent.cmake")
set_tests_properties(docs.ai_verbs_consent PROPERTIES PASS_REGULAR_EXPRESSION "ai_verbs_consent: OK" TIMEOUT 60)

# MG-3986 FR-008/FR-013, MG-4291 FR-013: the guides' key texts, section-edit table and critique place rules stand once each.
add_test(NAME docs.plan_and_critique_texts COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
         -P "${PROJECT_SOURCE_DIR}/tests/docs/plan_and_critique_texts/plan_and_critique_texts.cmake")
set_tests_properties(docs.plan_and_critique_texts PROPERTIES PASS_REGULAR_EXPRESSION "plan_and_critique_texts: OK" TIMEOUT 60)

# MG-2608 (extends MG-640): the guide shows how to find the section that failed a structural ask in the adherence
# report; checked against the real report of `midigenesis adherence`, with a planted guide without the new text.
if(TARGET midigenesis)
    add_test(NAME backlog.r8_335.ac01 COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
             "-DGUIDE=${PROJECT_SOURCE_DIR}/docs/guides/ai-composer.md" "-DWORK=${CMAKE_BINARY_DIR}/repo_check/backlog.r8_335.ac01"
             -P "${PROJECT_SOURCE_DIR}/tests/docs/song_album_sections/song_album_sections.cmake")
    set_tests_properties(backlog.r8_335.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "song_album_sections: OK" TIMEOUT 300)
endif()
