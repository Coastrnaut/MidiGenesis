# `midigenesis experiment` with a folder where the plan file belongs: an ordinary refusal on every system. Windows doesn't open a
# folder as a file; Linux and macOS open it and fail at the first read, which ended the program before it could answer.
# Script mode: cmake -DEXE=<midigenesis> -DDIR=<scratch folder> -P experiment_folder_as_plan.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}/plan.json")
foreach(words "experiment" "experiment;resume")
    set(work "${DIR}/work")
    file(MAKE_DIRECTORY "${work}")
    file(WRITE "${work}/experiment.json" "{}")  # resume asks for an earlier run
    execute_process(COMMAND "${EXE}" ${words} "${DIR}/plan.json" --workspace "${work}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc MATCHES "^[23]$" OR err STREQUAL "")  # 2: the review runner's refusal, 3: the review tools aren't installed
        message(FATAL_ERROR "experiment_folder_as_plan: ${words} on a folder ended with '${rc}': ${out}${err}")
    endif()
endforeach()
message(STATUS "experiment_folder_as_plan: OK")
