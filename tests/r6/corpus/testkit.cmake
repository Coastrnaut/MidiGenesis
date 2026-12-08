# MG-974 (Round 7 HC): mg_r6_testkit, the test-only helpers shared by the converted corpus, taxonomy, holdout and E13
# harnesses (Python-layout JSON writer, subprocess and studio envelope helpers, the stand-in seal port, the planted
# fixture trees). Product-free: standard library plus mg_test_harness; links no product library and no Qt, so the
# converted tests stay oracles for the subjects they run as subprocesses (T1). Included from
# tests/governance/CMakeLists.txt before the first registration that links it.
add_library(mg_r6_testkit STATIC
    "${CMAKE_CURRENT_LIST_DIR}/r6_test_util.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/corpus_fixture_tree.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../holdout/holdout_standin.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../mgl/taxonomy/taxonomy_fixture.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../e13/e13_corpus_fixture.cpp")
set_target_properties(mg_r6_testkit PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
target_include_directories(mg_r6_testkit PUBLIC "${CMAKE_CURRENT_LIST_DIR}" "${CMAKE_CURRENT_LIST_DIR}/../holdout"
                           "${CMAKE_CURRENT_LIST_DIR}/../mgl/taxonomy" "${CMAKE_CURRENT_LIST_DIR}/../e13")
target_link_libraries(mg_r6_testkit PUBLIC mg_test_harness)
mg_apply_flags(mg_r6_testkit)
