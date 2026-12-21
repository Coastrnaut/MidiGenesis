# MG-542 smoke driver: run studio_baseline with a small repetition count into OUT (removed first), then the checker.
# -DEXE=<studio_baseline> -DOUT=<report> -DCHECK=<mg_repo_check> -DSUB=perf-baseline -DROOT=<source dir>
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
file(REMOVE "${OUT}")
execute_process(COMMAND "${EXE}" ${PROGRAM} baseline --out "${OUT}" --revision ctest-smoke --warmup 1 --reps 3
                        --growth-edits 20 --growth-step 5
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
message("${out}${err}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "studio_baseline exited ${rc}")
endif()
execute_process(COMMAND "${CHECK}" ${SUB} --root "${ROOT}" "${OUT}" --smoke RESULT_VARIABLE rc2 OUTPUT_VARIABLE out2 ERROR_VARIABLE err2)
message("${out2}${err2}")
if(NOT rc2 EQUAL 0)
    message(FATAL_ERROR "perf_baseline_check exited ${rc2}")
endif()
# Refusal to overwrite: the report now exists, a second run must exit 3 and leave it unchanged.
file(SHA256 "${OUT}" before)
execute_process(COMMAND "${EXE}" ${PROGRAM} baseline --out "${OUT}" --revision ctest-smoke --warmup 0 --reps 1 --journeys generate RESULT_VARIABLE rc3)
file(SHA256 "${OUT}" after)
if(NOT rc3 EQUAL 3 OR NOT before STREQUAL after)
    message(FATAL_ERROR "existing report not refused (exit ${rc3})")
endif()
message("studio_baseline smoke: OK")
