# Planted (MG-966): a product header that is not on ALLOW_INCLUDES.
mg_r7_converted_test(
    NAME planted.unlisted_include
    PROGRAM planted_unlisted_include RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/planted_test.cpp"
    SUBJECT_HEADERS midigenesis/core/json.h
    ALLOW_INCLUDES midigenesis/core/fs.h
    ALLOW_LINKS
    OLD_HARNESS none)
