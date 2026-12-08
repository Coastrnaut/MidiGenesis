# Planted (MG-966): a product library is linked that is not on ALLOW_LINKS.
mg_r7_converted_test(
    NAME planted.unlisted_link
    PROGRAM planted_unlisted_link RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/planted_test.cpp"
    SUBJECT_HEADERS midigenesis/core/json.h
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS none)
target_link_libraries(planted_unlisted_link PRIVATE mg_core)
