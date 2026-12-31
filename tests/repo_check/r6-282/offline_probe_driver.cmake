# governance.offline_probe_negative (MG-297; batch plan item 282, MG-857): the former tests/scripts/test_offline_probe.py.
# 1. `mg_repo_check offline-probe --self-test`: endpoint classification fixtures (RFC 1122 / RFC 4291 loopback
#    definitions), environment scrubbing (names only, values never recorded) and the MG-585 pre-acceptance verdict.
# 2. The seeded loopback child is detected when loopback is denied (exit 1, violation, not ok) and clean when allowed.
# 3. A quiet child: samples taken, zero endpoints, ok. 4. Expected-exit mismatch fails; an expected non-zero exit passes.
# 5. The counting proxy sink counts every attempt (2 of 2). 6. The `selftest` mode.
# Loopback traffic only; nothing leaves the machine. The helper children are `mg_repo_check offline-probe child ...`.
#   cmake -DEXE=<mg_repo_check> -DROOT=<repo> -P offline_probe_driver.cmake
cmake_minimum_required(VERSION 3.25)

foreach(var EXE ROOT)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "offline_probe_driver.cmake: -D${var} is required")
    endif()
endforeach()
# Forward slashes: the macro below re-reads its arguments, where a backslash would start an escape sequence.
file(TO_CMAKE_PATH "${EXE}" EXE)
file(TO_CMAKE_PATH "${ROOT}" ROOT)

set(failures 0)
set(checks 0)
function(check cond_var what)
    math(EXPR n "${checks} + 1")
    set(checks ${n} PARENT_SCOPE)
    if(NOT ${cond_var})
        message("FAIL: ${what}")
        math(EXPR f "${failures} + 1")
        set(failures ${f} PARENT_SCOPE)
    endif()
endfunction()

set(probe "${EXE}" offline-probe --root "${ROOT}")
set(child "${EXE}" offline-probe --root "${ROOT}" child)

# probe <args...>: sets rc, out, err.
macro(probe)
    execute_process(COMMAND ${probe} ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
endmacro()

# json_get(<out var> <json> <key...>): value or NOTFOUND.
function(json_get var json)
    string(JSON v ERROR_VARIABLE e GET "${json}" ${ARGN})
    if(e)
        set(v NOTFOUND)
    endif()
    set(${var} "${v}" PARENT_SCOPE)
endfunction()

# ---- 1. pure cases
probe(--self-test)
message("${out}")
set(ok FALSE)
if(rc EQUAL 0 AND out MATCHES "offline-probe self-test: OK")
    set(ok TRUE)
endif()
check(ok "offline-probe --self-test exit ${rc}: ${out}${err}")

# ---- 2. seeded child, loopback denied: the observer sees the connection and reports a violation
probe(watch --deny-loopback --timeout 30 -- ${child} seeded)
json_get(samples "${out}" samples)
json_get(nviol "${out}" violations)
json_get(okv "${out}" ok)
set(ok FALSE)
if(rc EQUAL 1 AND samples GREATER 0 AND NOT nviol STREQUAL "[]" AND NOT nviol STREQUAL "NOTFOUND" AND okv STREQUAL "OFF")
    set(ok TRUE)
endif()
check(ok "seeded/deny: exit 1, samples, violation and not ok (exit ${rc}, samples ${samples}): ${err}")
set(loop_tcp FALSE)
string(JSON n ERROR_VARIABLE e LENGTH "${out}" endpoints)
if(NOT e AND n GREATER 0)
    math(EXPR last "${n} - 1")
    foreach(i RANGE 0 ${last})
        json_get(p "${out}" endpoints ${i} proto)
        json_get(c "${out}" endpoints ${i} class)
        if(p STREQUAL "tcp4" AND c STREQUAL "loopback")
            set(loop_tcp TRUE)
        endif()
    endforeach()
endif()
check(loop_tcp "seeded/deny: loopback tcp4 endpoint observed")

# ---- 3. same child, loopback allowed: endpoints observed, no violation
probe(watch --allow-loopback --timeout 30 -- ${child} seeded)
string(JSON n ERROR_VARIABLE e LENGTH "${out}" endpoints)
json_get(nviol "${out}" violations)
json_get(okv "${out}" ok)
set(ok FALSE)
if(rc EQUAL 0 AND NOT e AND n GREATER 0 AND nviol STREQUAL "[]" AND okv STREQUAL "ON")
    set(ok TRUE)
endif()
check(ok "seeded/allow: exit 0, endpoints observed, ok (exit ${rc}): ${err}")

# ---- 3a. the listener rule on the command line (MG-3079, FR-003): the same child, whose listener on 127.0.0.1 is now a
# violation although loopback is allowed, and the report says that the rule was on
# Without the option the record has no deny_listeners field (contracts/offline-probe-listeners.md). A text that is no watch
# record has none either, so the field allow_loopback, which every record has, must be there.
function(rule_off var json)
    json_get(loopback "${json}" allow_loopback)
    json_get(rule "${json}" deny_listeners)
    set(${var} FALSE PARENT_SCOPE)
    if(loopback STREQUAL "ON" AND rule STREQUAL "NOTFOUND")
        set(${var} TRUE PARENT_SCOPE)
    endif()
endfunction()
rule_off(ok "${out}")
check(ok "seeded/allow: not a watch record, or it says that the listener rule was on: ${out}")
foreach(_planted "" "{}" "{\"allow_loopback\": true, \"deny_listeners\": true}")
    rule_off(accepted "${_planted}")
    set(ok TRUE)
    if(accepted)
        set(ok FALSE)
    endif()
    check(ok "planted record accepted as one with the listener rule off: '${_planted}'")
endforeach()
probe(watch --deny-listeners --timeout 30 -- ${child} seeded)
json_get(nviol "${out}" violations)
json_get(rule "${out}" deny_listeners)
json_get(okv "${out}" ok)
set(ok FALSE)
if(rc EQUAL 1 AND nviol MATCHES "LISTEN" AND rule STREQUAL "ON" AND okv STREQUAL "OFF")
    set(ok TRUE)
endif()
check(ok "seeded/deny-listeners: exit 1, the listener is a violation, the rule is recorded (exit ${rc}, rule ${rule}): ${err}")

# ---- 4. quiet child: samples, zero endpoints, ok (the command-line exit code is 0)
probe(watch --timeout 30 -- ${child} quiet)
json_get(samples "${out}" samples)
json_get(eps "${out}" endpoints)
json_get(okv "${out}" ok)
set(ok FALSE)
if(rc EQUAL 0 AND samples GREATER 0 AND eps STREQUAL "[]" AND okv STREQUAL "ON")
    set(ok TRUE)
endif()
check(ok "quiet: exit 0, samples, zero endpoints, ok (exit ${rc}, samples ${samples}, endpoints ${eps}): ${err}")
json_get(skipped "${out}" pids_skipped)
set(ok FALSE)
if(skipped MATCHES "^[0-9]+$")
    set(ok TRUE)
endif()
check(ok "quiet: the record counts the processes it left out for an unreadable start time (pids_skipped ${skipped})")

# ---- 5. expected-exit mismatch is not ok even without endpoints; an expected non-zero exit is ok
probe(watch --timeout 30 -- ${child} exit 3)
json_get(code "${out}" exit_code)
json_get(okv "${out}" ok)
set(ok FALSE)
if(rc EQUAL 1 AND code EQUAL 3 AND okv STREQUAL "OFF")
    set(ok TRUE)
endif()
check(ok "exit mismatch: not ok (exit ${rc}, child exit ${code})")
probe(watch --expect-exit 3 --timeout 30 -- ${child} exit 3)
json_get(okv "${out}" ok)
set(ok FALSE)
if(rc EQUAL 0 AND okv STREQUAL "ON")
    set(ok TRUE)
endif()
check(ok "expected non-zero exit: ok (exit ${rc})")

# ---- 6. the proxy sink counts every attempt and refuses it
execute_process(COMMAND ${probe} sink-check 2 RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60)
set(ok FALSE)
if(rc EQUAL 0)
    set(ok TRUE)
endif()
check(ok "proxy sink counted 2 of 2 (exit ${rc}): ${out}${err}")

# ---- 7. the selftest mode
probe(selftest)
set(ok FALSE)
if(rc EQUAL 0 AND out MATCHES "offline_probe selftest: OK")
    set(ok TRUE)
endif()
check(ok "selftest exit ${rc}: ${out}${err}")

if(failures GREATER 0)
    message(FATAL_ERROR "test_offline_probe: FAILED (${failures} of ${checks})")
endif()
message("test_offline_probe: OK (${checks} checks)")
