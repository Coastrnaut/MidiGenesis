# Planted (MG-966): a hand-written prototype reaches product code through the shared runner.
mg_r7_converted_test(
    NAME planted.product_symbol
    PROGRAM planted_product_symbol RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/planted_test.cpp"
    SUBJECT_HEADERS midigenesis/core/json.h
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS none)
