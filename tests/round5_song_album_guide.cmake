# Round 5 MG-640 song and album guide. Included from tests/CMakeLists.txt. The checker reads the live catalogues of
# the built tools (CLI usage texts, tools/list of both MCP servers, the metric catalogue, the preset list), so it is
# registered only where the Qt workspace tools exist (not in the Qt-free core preset).
# Note: PASS_REGULAR_EXPRESSION never contains a semicolon (CMake would split it into a list of alternatives).
if(Python3_FOUND AND TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp AND TARGET midigenesis_mcp)
    set(_mg640_args
        --midigenesis $<TARGET_FILE:midigenesis> --ws $<TARGET_FILE:midigenesis_ws> --mcp $<TARGET_FILE:midigenesis_mcp>
        --ws-mcp $<TARGET_FILE:midigenesis_ws_mcp> --metric-tool $<TARGET_FILE:mg_core_tests> --program metric_tool)
    add_test(NAME docs.song_album_guide_mg640 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/song_album_guide_check.py"
        ${_mg640_args})
    set_tests_properties(docs.song_album_guide_mg640 PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "song album guide: [0-9]+ steps, [0-9]+ commands, [0-9]+ tools, [0-9]+ metrics, [0-9]+ presets checked[^ ]* 0 defects")
    add_test(NAME docs.song_album_guide_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/song_album_guide_check.py"
        ${_mg640_args} --self-test)
    set_tests_properties(docs.song_album_guide_negative PROPERTIES TIMEOUT 300
        PASS_REGULAR_EXPRESSION "song album guide selftest: all [0-9]+ defects detected")
    # midigenesis_ws and midigenesis_ws_mcp need the Qt runtime and its SQL driver plugin (as docs.check).
    set_tests_properties(docs.song_album_guide_mg640 docs.song_album_guide_negative PROPERTIES
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
