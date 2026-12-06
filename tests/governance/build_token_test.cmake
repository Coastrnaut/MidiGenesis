# governance.build_token: the machine-wide build token wrapper (cmake/build_token.cmake, owner approval C 2026-12-05).
# Inputs: ROOT (source dir), WORK (scratch dir). Uses its own TOKEN_DIR so it never touches the real tokens.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
set(_wrap "${ROOT}/cmake/build_token.cmake")
set(_dir "${WORK}/tokens")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${_dir}")

function(_case name expect)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc STREQUAL "${expect}")
        message(FATAL_ERROR "build_token case '${name}': expected exit ${expect}, got ${rc}\n${out}\n${err}")
    endif()
    message(STATUS "build_token case '${name}': exit ${rc} as expected")
endfunction()

# 1. A command that succeeds passes its exit code 0 through.
_case(success 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 2. A failing command's exit code is passed through, not swallowed.
_case(failure 1 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" -- "${CMAKE_COMMAND}" -E false)
# 3. With one slot held by an outer wrapper, an inner try-mode wrapper gets exit 2 (busy) and the outer returns it.
_case(busy_try 2 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -DMODE=try -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 4. With two slots, the inner wrapper gets the second token and runs.
_case(second_slot 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=2 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=2 -DMODE=try -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 5. Wait mode gives up with exit 3 after MAX_WAIT when the only slot stays taken.
_case(wait_timeout 3 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -DMAX_WAIT=0 -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 6. The token is released when the holder exits: a fresh try-mode run succeeds afterwards.
_case(released 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -DMODE=try -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 7. No command is a usage error.
_case(no_command 1 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}")
# 8-12. A command text that starts a bare batch file with `start` (the token leak, chore 2026-12-06) is refused with
# exit 4 before a token is taken (case 9: the only slot is held, yet the answer is 4, not 2). The command never runs
# (cmake -E echo stands in). `start ... cmd /c <file>.cmd` and `start` of a program run unchanged.
_case(start_bare_cmd 4 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E echo "start /belownormal /wait /b slot2-build.cmd & call exit %^errorlevel%")
_case(start_bare_bat_before_token 4 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -DMODE=try -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E echo "START \"\" /B \"C:/a b/Build.BAT\"")
_case(start_cmd_c_ok 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E echo "start /belownormal /wait /b cmd /c slot2-build.cmd & call exit %^errorlevel%")
_case(start_program_ok 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E echo "start /belownormal /wait /b cmake --build --preset agent-ninja-release")
_case(cmd_without_start_ok 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E echo "call slot2-build.cmd")
message(STATUS "build token: OK (12 cases)")
