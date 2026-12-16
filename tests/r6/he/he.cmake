# MG-980..MG-982 (the platform plan HE): product-free shared test code of the converted in-process entry tests (he_entry.h):
# recorded run folders as the runner writes them (MG-909), the mg_evidence entry subprocess calls, the row O10
# plantings, the planted entry root for the runner dry runs and the residual step. Links only hb_test_support (and so
# mg_test_harness); converted programs link it through `ALLOW_LINKS he_test_support hb_test_support` so
# governance.r7_test_oracle_allowlist sees it. Included by tests/r6/experiments.cmake after hb.cmake.
if(NOT TARGET he_test_support)
    add_library(he_test_support STATIC "${CMAKE_CURRENT_LIST_DIR}/he_entry.cpp")
    set_target_properties(he_test_support PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_include_directories(he_test_support PUBLIC "${CMAKE_CURRENT_LIST_DIR}")
    target_link_libraries(he_test_support PUBLIC hb_test_support)
    mg_apply_flags(he_test_support)
endif()
# Arguments of every converted entry test: mg_evidence, Python (the residual step and the retained runner), the
# source root, and the slot binaries for the runner dry-run part only when the build has the studio CLI.
set(_mg_he_args --evidence "$<TARGET_FILE:mg_evidence>" --python "${Python3_EXECUTABLE}" --src "${PROJECT_SOURCE_DIR}")
if(TARGET midigenesis_ws)
    list(APPEND _mg_he_args --dev-bin "$<TARGET_FILE_DIR:midigenesis_ws>")
endif()
