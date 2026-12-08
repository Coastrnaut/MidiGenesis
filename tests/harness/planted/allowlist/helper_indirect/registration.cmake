# Planted (MG-966): the subject header is reached through a test-local helper header.
mg_r7_converted_test(
    NAME planted.helper_indirect
    PROGRAM planted_helper_indirect RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/planted_test.cpp"
    SUBJECT_HEADERS midigenesis/core/json.h
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS none)
