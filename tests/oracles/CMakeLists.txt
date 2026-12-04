# Per-area test list: oracles (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# MG-623: parity with the research lab prototype docs/lab/songs/fit.py on the eight lab songs (read-only) and the
# 160-bar probe section-contrast confidence; writes only under the build tree.
if(Python3_FOUND)
    add_test(NAME oracle.song_fit COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/song_fit_oracle.py"
             --cli "$<TARGET_FILE:midigenesis>" --lab "${PROJECT_SOURCE_DIR}/docs/lab/songs" --work "${CMAKE_CURRENT_BINARY_DIR}/song_fit_oracle")
    set_tests_properties(oracle.song_fit PROPERTIES PASS_REGULAR_EXPRESSION "song_fit_oracle: OK" TIMEOUT 600)
endif()
