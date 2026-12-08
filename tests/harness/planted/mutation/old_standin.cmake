# Planted (MG-966): stand-in "old harness" for governance.r7_harness_mutation_driver.
# Passes (prints `old_standin: OK`) only when INPUT holds the line `good`.
cmake_minimum_required(VERSION 3.25)
file(READ "${INPUT}" _t)
if(_t MATCHES "^good")
    message("old_standin: OK")
else()
    message(FATAL_ERROR "old_standin: FAIL input is not good")
endif()
