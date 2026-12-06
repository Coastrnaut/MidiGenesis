# Round 6 experiment-pipeline tests (MG-786 pipeline, MG-776 holdout unseal, MG-778 E13, MG-777 E14, MG-779 E15).
# Included by tests/governance/CMakeLists.txt inside its Python3_FOUND block (CMAKE_CURRENT_SOURCE_DIR is tests/).
# Every test is a stdlib Python script run with `python -I`; experiment tests reach the product only through the
# studio CLI binaries passed on the command line (the slot or gate Release build; never of record).
set(_mg_r6x_bins --midigenesis "$<TARGET_FILE:midigenesis>" --studio-core "$<TARGET_FILE:midigenesis_studio_core>")

# MG-786 (R6-076): unattended evidence pipeline orchestrator (scripts/experiments/evidence.py)
foreach(_mg_r6x IN ITEMS plan order not_run reuse)
    add_test(NAME governance.r6_pipeline_${_mg_r6x} COMMAND ${Python3_EXECUTABLE} -I
             "${CMAKE_CURRENT_SOURCE_DIR}/r6/pipeline/orchestrator/test_pipeline_${_mg_r6x}.py" ${_mg_r6x_bins})
    set_tests_properties(governance.r6_pipeline_${_mg_r6x} PROPERTIES LABELS governance
                         PASS_REGULAR_EXPRESSION "r6_pipeline_${_mg_r6x}: OK" TIMEOUT 900)
endforeach()
