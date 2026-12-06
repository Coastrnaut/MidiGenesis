# cmake -P negative control for the MG-169 key-file amendment secret scan in repo_hygiene_test.cmake.
# Builds throw-away fixtures under WORK_DIR at test time (the real-looking key is assembled from pieces so no such
# literal exists in any tracked file) and requires the scan to
#   1. fail on a tracked file containing a real-looking key,
#   2. fail when claude-api.txt (or *.keys.txt / *-api-keys.txt) is tracked,
#   3. pass on clearly fake fixtures (containing FAKE) and on untracked key files.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
if(NOT WORK_DIR)
    message(FATAL_ERROR "WORK_DIR is required")
endif()
set(SCAN "${CMAKE_CURRENT_LIST_DIR}/repo_hygiene_test.cmake")
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

# Pieces of a key-shaped string that is not marked fake (never a real key; generated, never committed).
string(RANDOM LENGTH 32 ALPHABET "abcdeghijkmnopqrstuvwxyzABCDEGHIJKLMNOPQRSUVWXYZ0123456789" _body)
set(_real "sk-" "ant-" "api03-" "${_body}")
string(CONCAT _real ${_real})
set(_fake "sk-ant-api03-FAKEFAKEFAKE-0123456789abcdefghij")

function(run_scan name expect_fail expect_text)
    execute_process(COMMAND "${CMAKE_COMMAND}" -DHYGIENE_ROOT=${WORK_DIR}/${name} -DTRACKED_FILES_LIST=${WORK_DIR}/${name}/tracked.txt -DSECRETS_ONLY=ON
                            -P "${SCAN}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(expect_fail AND rc EQUAL 0)
        message(FATAL_ERROR "secret scan case '${name}' passed but must fail")
    endif()
    if(NOT expect_fail AND NOT rc EQUAL 0)
        message(FATAL_ERROR "secret scan case '${name}' failed but must pass:\n${err}")
    endif()
    if(expect_text AND NOT "${out}${err}" MATCHES "${expect_text}")
        message(FATAL_ERROR "secret scan case '${name}' did not report '${expect_text}':\n${out}${err}")
    endif()
    if("${out}${err}" MATCHES "${_body}")
        message(FATAL_ERROR "secret scan case '${name}' echoed key text")
    endif()
endfunction()

# 1. real-looking key in a tracked file
file(WRITE "${WORK_DIR}/real/docs/notes.md" "config: ${_real}\n")
file(WRITE "${WORK_DIR}/real/tracked.txt" "docs/notes.md\n")
run_scan(real TRUE "real-looking API key in docs/notes.md")

# 2. a local key file is tracked (content irrelevant)
file(WRITE "${WORK_DIR}/tracked/claude-api.txt" "alice@example.com\n${_fake}\n")
file(WRITE "${WORK_DIR}/tracked/team.keys.txt" "x\n")
file(WRITE "${WORK_DIR}/tracked/tracked.txt" "claude-api.txt\nsub/team.keys.txt\n")
run_scan(tracked TRUE "local API key file is tracked: claude-api.txt")
run_scan(tracked TRUE "local API key file is tracked: sub/team.keys.txt")

# 3. fake fixtures and untracked key files pass
file(WRITE "${WORK_DIR}/clean/tests/fixture.cpp" "const char* k = \"${_fake}\"; // and sk-ant-api03-test-key-not-real-000000\n")
file(WRITE "${WORK_DIR}/clean/claude-api.txt" "alice@example.com\n${_real}\n")
file(WRITE "${WORK_DIR}/clean/tracked.txt" "tests/fixture.cpp\n")
run_scan(clean FALSE "")

file(REMOVE_RECURSE "${WORK_DIR}")
message(STATUS "secret_scan_negative: OK")
