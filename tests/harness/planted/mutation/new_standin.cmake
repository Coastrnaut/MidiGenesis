# Planted (MG-966): stand-in "new test" for governance.r7_harness_mutation_driver.
# Passes (prints `new_standin: OK`) only when INPUT holds the line `good`.
cmake_minimum_required(VERSION 3.25)
file(READ "${INPUT}" _t)
if(_t MATCHES "^good")
    message("new_standin: OK")
else()
    message(FATAL_ERROR "new_standin: FAIL input is not good")
endif()
