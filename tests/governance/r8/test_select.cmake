# MG-1036 (Round 8 R8F26-AC01..AC04, R8F03-AC03/AC04) CTest governance.r8_test_select_fixture.
#   cmake -DREPO_CHECK=<mg_repo_check> -DSOURCE=<repo> -DWORK=<dir> [-DGIT=<git>] [-DCTEST=<ctest>]
#         [-DBUILD_DIR=<build> -DCONFIG=<cfg>] -P test_select.cmake
# Skeleton (test-first): fails until cmake/test_select.cmake exists.
cmake_minimum_required(VERSION 3.25)
foreach(v REPO_CHECK SOURCE WORK)
    if(NOT ${v})
        message(FATAL_ERROR "test_select_fixture: FAIL ${v} is required")
    endif()
endforeach()
if(NOT GIT)
    find_program(GIT NAMES git)
endif()
if(NOT GIT)
    message("SKIPPED: git not found (the planted repository needs git)")
    return()
endif()
if(NOT EXISTS "${SOURCE}/cmake/test_select.cmake")
    message(FATAL_ERROR "test_select_fixture: FAIL cmake/test_select.cmake is missing")
endif()
message("test_select_fixture: OK")
