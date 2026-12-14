# MG-1008 (reengineering backlog R8F28-AC01..AC03 tooling) CTest governance.r8_build_timing_fixture (judged by its exit code).
#   cmake -DSOURCE=<repo root> -DWORK=<dir> -P build_timing_fixture.cmake
# Runs cmake/build_timing.cmake on a copy of the planted fixture project tests/repo_check/r6-288/timing-project (no
# compiler language; it measures nothing about the product) with a planted build-token folder, and checks the sample
# manifest <LABEL>.manifest.json: sample kinds, comparability under a held gate lock and without a token folder, the
# stale edit check, the test-set map, generation output hashes, a missing output and the refusals. The report keeps
# the the Paper v2 plan field list. The real build-token folder is never probed (every run names its own TOKEN_DIR).
# Portable: execute_process and file() only. No network.
cmake_minimum_required(VERSION 3.25)
foreach(v SOURCE WORK)
    if(NOT ${v})
        message(FATAL_ERROR "r8_build_timing_fixture: ${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
set(P "${WORK}/p")
file(COPY "${SOURCE}/tests/repo_check/r6-288/timing-project/" DESTINATION "${P}")
file(WRITE "${P}/src/unrelated.txt" "not a dependency of fixture.stamp\n")
set(TOK "${WORK}/tokens")
file(MAKE_DIRECTORY "${TOK}")
foreach(f gate.lock token-1.lock token-2.lock test-1.lock)
    file(TOUCH "${TOK}/${f}")
endforeach()
set(RUNNER "${SOURCE}/cmake/build_timing.cmake")
set(FAILURES 0)

function(fail text)
    message("FAIL ${text}")
    math(EXPR n "${FAILURES} + 1")
    set(FAILURES ${n} PARENT_SCOPE)
endfunction()

# run(<label> <expected exit> <expected output regex> <-D...>...): one runner call; OUT and RC for the caller.
function(run label want regex)
    if(LIST_DEF STREQUAL "")
        execute_process(COMMAND "${CMAKE_COMMAND}" -DPRESET=windows-msvc "-DSOURCE_ROOT=${P}" -DOUT_DIR=timing
                                "-DLABEL=${label}" ${ARGN} -P "${RUNNER}"
                        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 300)
    else()
        execute_process(COMMAND "${CMAKE_COMMAND}" -DPRESET=windows-msvc "-DSOURCE_ROOT=${P}" -DOUT_DIR=timing
                                "-DLABEL=${label}" "${LIST_DEF}" ${ARGN} -P "${RUNNER}"
                        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 300)
    endif()
    set(all "${o}${e}")
    set(ok_rc FALSE)
    if("${rc}" STREQUAL "${want}")
        set(ok_rc TRUE)
    elseif(NOT want EQUAL 0 AND "${rc}" STREQUAL "1" AND CMAKE_VERSION VERSION_LESS 3.29)
        set(ok_rc TRUE)  # pr_exit before CMake 3.29 ends every non-zero exit with 1
    endif()
    if(NOT ok_rc)
        fail("${label}: exit ${rc}, expected ${want}\n${all}")
    elseif(NOT all MATCHES "${regex}")
        fail("${label}: output does not match '${regex}'\n${all}")
    endif()
    set(FAILURES ${FAILURES} PARENT_SCOPE)
endfunction()

# manifest(<label> <out var>): the manifest text, "" when missing.
function(manifest label out)
    set(f "${P}/timing/${label}.manifest.json")
    set(t "")
    if(EXISTS "${f}")
        file(READ "${f}" t)
    endif()
    set(${out} "${t}" PARENT_SCOPE)
endfunction()

# expect_json(<label> <text> <expected> <path>...): one JSON value equals <expected>.
function(expect_json label text want)
    string(JSON got ERROR_VARIABLE err GET "${text}" ${ARGN})
    if(err OR NOT "${got}" STREQUAL "${want}")
        list(JOIN ARGN "." path)
        fail("${label}: ${path} is '${got}' (${err}), expected '${want}'")
        set(FAILURES ${FAILURES} PARENT_SCOPE)
    endif()
    set(FAILURES ${FAILURES} PARENT_SCOPE)
endfunction()

# ---- US1: clean, warm and no-op samples; report unchanged; host id; comparable ----------------------------------
run(s1 0 "wrote .*s1[.]json" -DBINARY_DIR=b1 "-DSTEPS=configure,clean-build,warm-rebuild,noop-build" "-DTOKEN_DIR=${TOK}")
manifest(s1 m1)
if(m1 STREQUAL "")
    fail("s1: no manifest")
else()
    expect_json(s1 "${m1}" "mg.timing_sample/1" schema)
    expect_json(s1 "${m1}" "probed" competing state)
    expect_json(s1 "${m1}" "OFF" competing gate_lock)
    # The fixture copy sits inside the checkout, so its revision and dirty state are the checkout's: comparable is
    # expected exactly when the tree is clean.
    string(JSON dirty1 GET "${m1}" source_dirty)
    if(dirty1 STREQUAL "ON")
        expect_json(s1 "${m1}" "OFF" comparable)
        expect_json(s1 "${m1}" "source tree dirty" not_comparable_reasons 0)
    else()
        expect_json(s1 "${m1}" "ON" comparable)
    endif()
    string(JSON n LENGTH "${m1}" samples)
    set(kinds "")
    math(EXPR last "${n} - 1")
    foreach(i RANGE 0 ${last})
        string(JSON k GET "${m1}" samples ${i} kind)
        list(APPEND kinds "${k}")
    endforeach()
    if(NOT kinds STREQUAL "configure;clean;warm;noop")
        fail("s1: sample kinds ${kinds}")
    endif()
    string(JSON hid GET "${m1}" host_id)
    if(NOT hid MATCHES "^[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]$")
        fail("s1: host_id '${hid}' is not 16 hex digits")
    endif()
    cmake_host_system_information(RESULT host QUERY HOSTNAME)
    string(LENGTH "${host}" hl)
    string(TOLOWER "${m1}" ml)
    string(TOLOWER "${host}" hostl)
    if(hl GREATER 3)
        string(FIND "${ml}" "${hostl}" at)
        if(NOT at EQUAL -1)
            fail("s1: manifest contains the host name")
        endif()
    endif()
endif()
if(EXISTS "${P}/timing/s1.json")
    file(READ "${P}/timing/s1.json" r1)
    file(READ "${SOURCE}/tests/repo_check/r6-288/expected-fields.json" ef)
    string(JSON nf LENGTH "${ef}" timing)
    string(JSON nr LENGTH "${r1}")
    if(NOT nf EQUAL nr)
        fail("s1: report has ${nr} fields, the Round 6 list has ${nf}")
    endif()
    math(EXPR last "${nf} - 1")
    foreach(i RANGE 0 ${last})
        string(JSON key GET "${ef}" timing ${i})
        string(JSON v ERROR_VARIABLE err GET "${r1}" "${key}")
        if(err)
            fail("s1: report has no field ${key}")
        endif()
    endforeach()
else()
    fail("s1: no report")
endif()

# Held gate lock (this process holds it; the runner is a child process).
file(LOCK "${TOK}/gate.lock" GUARD PROCESS RESULT_VARIABLE lr TIMEOUT 10)
if(NOT lr STREQUAL "0")
    fail("could not hold the planted gate lock: ${lr}")
endif()
run(s2 0 "wrote .*s2[.]json" -DBINARY_DIR=b1 -DSTEPS=noop-build "-DTOKEN_DIR=${TOK}")
file(LOCK "${TOK}/gate.lock" RELEASE)
manifest(s2 m2)
expect_json(s2 "${m2}" "ON" competing gate_lock)
expect_json(s2 "${m2}" "OFF" comparable)
expect_json(s2 "${m2}" "a gate was running" not_comparable_reasons 0)

run(s3 0 "wrote .*s3[.]json" -DBINARY_DIR=b1 -DSTEPS=noop-build "-DTOKEN_DIR=${WORK}/no-such-folder")
manifest(s3 m3)
expect_json(s3 "${m3}" "unknown" competing state)
expect_json(s3 "${m3}" "OFF" comparable)
run(s3b 0 "wrote .*s3b[.]json" -DBINARY_DIR=b1 -DSTEPS=noop-build -DTOKEN_DIR=NONE)
manifest(s3b m3b)
expect_json(s3b "${m3b}" "declared" competing state)
string(JSON dirty3 GET "${m3b}" source_dirty)
if(NOT dirty3 STREQUAL "ON")
    expect_json(s3b "${m3b}" "ON" comparable)
endif()

# ---- US2: edit loop, fresh and stale ------------------------------------------------------------------------------
run(s4 0 "wrote .*s4[.]json" -DBINARY_DIR=b1 -DSTEPS=edit -DEDIT_FILE=src/test.txt -DEDIT_OUTPUT=fixture.stamp
    "-DTOKEN_DIR=${TOK}")
manifest(s4 m4)
expect_json(s4 "${m4}" "edit" samples 0 kind)
expect_json(s4 "${m4}" "OFF" samples 0 stale)
# Stale: the declared output exists but nothing in the build writes it (independent of the generator's incremental
# rules), so the edit build cannot make it newer.
file(WRITE "${P}/b1/static.out" "written once by the test, never by the build\n")
run(s5 1 "stale edit sample" -DBINARY_DIR=b1 -DSTEPS=edit -DEDIT_FILE=src/unrelated.txt -DEDIT_OUTPUT=static.out
    "-DTOKEN_DIR=${TOK}")
manifest(s5 m5)
expect_json(s5 "${m5}" "ON" samples 0 stale)

# ---- US3: test-set map and generation samples ---------------------------------------------------------------------
run(s6 0 "wrote .*s6[.]json" -DBINARY_DIR=b1 -DSTEPS=ctest-list "-DTOKEN_DIR=${TOK}")
manifest(s6 m6)
string(SHA256 want_set "fixture.ok")
expect_json(s6 "${m6}" "1" test_set count)
expect_json(s6 "${m6}" "${want_set}" test_set sha256)
expect_json(s6 "${m6}" "list" samples 0 kind)

# A command list keeps its semicolons only as one quoted argument, so it is passed through LIST_DEF (not ARGN).
set(LIST_DEF "-DSKETCH_COMMAND=${CMAKE_COMMAND};-E;copy;${P}/src/test.txt;${P}/b1/sketch.out")
run(s7 0 "wrote .*s7[.]json" -DBINARY_DIR=b1 -DSTEPS=generate-sketch -DSKETCH_OUTPUTS=sketch.out "-DTOKEN_DIR=${TOK}")
manifest(s7 m7)
file(SHA256 "${P}/src/test.txt" want_out)
expect_json(s7 "${m7}" "generation" samples 0 kind)
expect_json(s7 "${m7}" "sketch.out" samples 0 outputs 0 path)
expect_json(s7 "${m7}" "${want_out}" samples 0 outputs 0 sha256)

set(LIST_DEF "-DVARIANT_COMMAND=${CMAKE_COMMAND};-E;true")
run(s8 1 "missing output nothing[.]out" -DBINARY_DIR=b1 -DSTEPS=generate-variant -DVARIANT_OUTPUTS=nothing.out
    "-DTOKEN_DIR=${TOK}")
set(LIST_DEF "")

# ---- refusals (exit 2 before any step) ----------------------------------------------------------------------------
run(r1 2 "edit needs EDIT_FILE and EDIT_OUTPUT" -DBINARY_DIR=b1 -DSTEPS=edit -DEDIT_FILE=src/test.txt)
run(r2 2 "generate-export needs EXPORT_COMMAND" -DBINARY_DIR=b1 -DSTEPS=generate-export)
run(r3 2 "touch file not found: src/missing.txt" -DBINARY_DIR=b1 -DSTEPS=edit -DEDIT_FILE=src/missing.txt
    -DEDIT_OUTPUT=fixture.stamp)
run(r4 2 "refusing the preset's own build tree" -DBINARY_DIR=build/timing-ninja-release -DSTEPS=noop-build)
run(r5 2 "unknown preset windows-gcc" -DPRESET=windows-gcc -DBINARY_DIR=b1 -DSTEPS=noop-build)
run(r6 2 "unknown step warm-build" -DBINARY_DIR=b1 -DSTEPS=warm-build)

if(FAILURES GREATER 0)
    message(FATAL_ERROR "r8_build_timing_fixture: ${FAILURES} failure(s)")
endif()
message("r8_build_timing_fixture: OK (clean/warm/noop kinds, gate lock, unknown and declared competing, fresh and "
        "stale edit, test set, generation hash, missing output, 6 refusals)")
