# Planted (MG-966): a converted test registered without its allow-list keywords.
mg_r7_converted_test(
    NAME planted.missing_lists
    PROGRAM planted_missing_lists RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/planted_test.cpp"
    SUBJECT_HEADERS midigenesis/core/json.h
    OLD_HARNESS none)
