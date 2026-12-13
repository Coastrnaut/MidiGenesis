# MG-1123, CTest governance.removed_pages_in_history: the pages that the documentation cleanup removed are still in the
# git history with the recorded content.
#   cmake -DREPO_CHECK=<mg_repo_check> -DGIT=<git> -DROOT=<checkout> -DWORK=<dir> -P removed_pages.cmake
# Reads the local git objects only. Without git, outside a git checkout (a source archive) or in a shallow clone the test
# prints a line that starts with SKIPPED, and the registration shows it as skipped, not as passed.
cmake_minimum_required(VERSION 3.25)
foreach(v REPO_CHECK ROOT WORK)
    if(NOT ${v})
        message(FATAL_ERROR "removed_pages: ${v} is required")
    endif()
endforeach()
if(NOT GIT OR NOT EXISTS "${ROOT}/.git")
    message("SKIPPED: no git checkout")
    return()
endif()
execute_process(COMMAND "${GIT}" -C "${ROOT}" rev-parse --is-shallow-repository OUTPUT_VARIABLE shallow
                RESULT_VARIABLE rc OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "removed_pages: git rev-parse exited with ${rc}")
endif()
if(NOT shallow STREQUAL "false")
    message("SKIPPED: shallow clone, history not complete")
    return()
endif()
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${REPO_CHECK}" removed-pages --root "${ROOT}" --queries "${WORK}/queries.txt" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "removed_pages: the page tables cannot be read (exit ${rc})")
endif()
execute_process(COMMAND "${GIT}" -C "${ROOT}" cat-file --batch-check
                INPUT_FILE "${WORK}/queries.txt" OUTPUT_FILE "${WORK}/objects.txt" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "removed_pages: git cat-file exited with ${rc}")
endif()
execute_process(COMMAND "${REPO_CHECK}" removed-pages --root "${ROOT}" --objects "${WORK}/objects.txt" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "removed_pages: exit ${rc}")
endif()
