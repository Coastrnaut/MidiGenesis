# MG-970..MG-973 (the platform plan HB): product-free shared test code of the converted evidence-pipeline harnesses
# (contract: specs/970-mg-970-convert-bundle-cleanroom-selfcheck/contracts/hb-common.md). Links only mg_test_harness;
# converted programs link it through `ALLOW_LINKS hb_test_support` so governance.r7_test_oracle_allowlist sees it.
# Included by tests/r6/experiments.cmake.
if(NOT TARGET hb_test_support)
    add_library(hb_test_support STATIC
        "${CMAKE_CURRENT_LIST_DIR}/hb_claims_root.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/hb_evidence.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/hb_pipeline_root.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/hb_planted_repo.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/hb_zip.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/proc_tree.cpp")
    set_target_properties(hb_test_support PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_include_directories(hb_test_support PUBLIC "${CMAKE_CURRENT_LIST_DIR}" "${PROJECT_SOURCE_DIR}/tests/support")
    target_link_libraries(hb_test_support PUBLIC mg_test_harness)
    mg_apply_flags(hb_test_support)
endif()
