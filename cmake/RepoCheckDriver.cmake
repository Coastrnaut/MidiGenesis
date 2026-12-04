# CTest driver for mg_add_repo_check (MG-836, R6-260); run as `cmake -P`.
# Inputs: MG_RC_EXE, MG_RC_CHECK, MG_RC_ROOT, MG_RC_LIST (empty: no file list), MG_RC_GIT, MG_RC_ARGC and MG_RC_ARG0..N (one argument each).
# The repository file list comes from git (tracked plus untracked files that are not ignored), so the C++ program
# starts no process. Portable: execute_process only; no cmd or powershell.
cmake_minimum_required(VERSION 3.25)
set(files_args "")
if(MG_RC_LIST AND MG_RC_GIT)
    get_filename_component(list_dir "${MG_RC_LIST}" DIRECTORY)
    file(MAKE_DIRECTORY "${list_dir}")
    execute_process(
        COMMAND "${MG_RC_GIT}" -C "${MG_RC_ROOT}" -c core.quotepath=off ls-files -z --cached --others --exclude-standard
        OUTPUT_FILE "${MG_RC_LIST}"
        ERROR_VARIABLE git_err
        RESULT_VARIABLE git_rc)
    if(git_rc EQUAL 0)
        set(files_args --files "${MG_RC_LIST}")
    else()
        message(STATUS "repo_check driver: git ls-files failed (${git_rc}); the check walks the tree instead")
    endif()
endif()
set(check_args "")
if(MG_RC_ARGC GREATER 0)
    math(EXPR last "${MG_RC_ARGC} - 1")
    foreach(i RANGE 0 ${last})
        list(APPEND check_args "${MG_RC_ARG${i}}")
    endforeach()
endif()
execute_process(
    COMMAND "${MG_RC_EXE}" ${MG_RC_CHECK} --root "${MG_RC_ROOT}" ${files_args} ${check_args}
    RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "mg_repo_check ${MG_RC_CHECK} exited with ${rc}")
endif()
