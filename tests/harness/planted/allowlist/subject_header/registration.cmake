# Planted (MG-966): the test includes the header of the function it checks.
mg_r7_converted_test(
    NAME planted.subject_header
    PROGRAM planted_subject_header RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/planted_test.cpp"
    SUBJECT_HEADERS midigenesis/core/json.h
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS none)
