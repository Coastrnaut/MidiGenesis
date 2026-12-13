# MG-1126: lower the documentation count record and its limit after a cleanup. It never raises them.
#   cmake -DREPO_CHECK=<path of mg_repo_check> -P cmake/docs_count_record.cmake
# Counts the files git tracks, as CTest governance.r8_docs_count_live does. When nothing else is wrong and the number is
# not higher than before, it rewrites the count record of MG-1126 and tools/repo_check/data/docs-count-max.txt; commit
# both with the cleanup.
cmake_minimum_required(VERSION 3.25)
if(NOT REPO_CHECK)
    message(FATAL_ERROR "docs_count_record: REPO_CHECK (the path of mg_repo_check) is required")
endif()
find_package(Git REQUIRED)
get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
string(RANDOM LENGTH 8 id)
set(list "${root}/build/docs-count-${id}.files")
file(MAKE_DIRECTORY "${root}/build")
execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${root}" -c core.quotepath=off ls-files -z --cached
                OUTPUT_FILE "${list}" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "docs_count_record: git ls-files exited with ${rc}")
endif()
execute_process(COMMAND "${REPO_CHECK}" docs-count --live --root "${root}" --files "${list}" --update-record
                        --rules "${root}/tools/repo_check/data/docs-count-rules.tsv"
                        --max-file "${root}/tools/repo_check/data/docs-count-max.txt"
                        --ratchet-record "${root}/specs/1126-mg-1126-permanent-count-check-final-recount/count-record-2.tsv"
                RESULT_VARIABLE rc)
file(REMOVE "${list}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "docs_count_record: nothing is lowered (exit ${rc})")
endif()
