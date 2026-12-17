# MG-1156: static check of tools/daw/reaper_import_check.lua (lead, 2026-12-16: run 5's load wait never let REAPER load
# the project). REAPER loads a project only between script steps, so the script must:
#   - hold no loop that waits on REAPER: every while/repeat loop is one of the reviewed loops below, each bounded by its
#     data (file bytes, an event buffer, a number), and no loop condition reads a clock (time_precise, os.clock, os.time);
#   - never sleep or busy-wait (no "while true", "until false", os.execute, sleep);
#   - start from the main script only by scheduling reaper.defer(next_job), and advance the load wait one
#     reaper.defer(function() step(j) end) tick at a time.
# The same check runs on planted busy-wait texts, which must fail. A new loop fails here until it is reviewed and listed.
cmake_minimum_required(VERSION 3.25)
set(allowed
    "repeat"
    "while pos + 7 <= #d do"
    "while p <= e do"
    "while n > 0 do table.insert(bytes, 1, (n & 0x7F) | 0x80)<sc> n = n >> 7 end"  # <sc> stands for ';' (a CMake list separator)
    "while pow < 8 and (1 << pow) < den do pow = pow + 1 end"
    "while ok and pos + 8 <= #buf do")

function(check_script text out)
    set(problems "")
    string(REPLACE ";" "<sc>" text "${text}")
    string(REPLACE "\r" "" text "${text}")
    string(REPLACE "\n" ";" lines "${text}")
    foreach(line IN LISTS lines)
        string(STRIP "${line}" s)  # still with <sc> for ';', as in the allowed list
        if(s MATCHES "^--")
            continue()
        endif()
        if(s MATCHES "(^|[^a-z_])(while|repeat)([^a-z_]|$)")
            list(FIND allowed "${s}" at)
            if(at EQUAL -1)
                string(APPEND problems "unreviewed loop: ${s}\n")
            endif()
            if(s MATCHES "time_precise|os\\.clock|os\\.time")
                string(APPEND problems "loop reads a clock: ${s}\n")
            endif()
        endif()
        if(s MATCHES "while true|until false|os\\.execute|[^a-z_]sleep\\(")
            string(APPEND problems "busy wait or sleep: ${s}\n")
        endif()
        if(s STREQUAL "next_job()")
            string(APPEND problems "the main script runs a job itself instead of scheduling reaper.defer(next_job)\n")
        endif()
    endforeach()
    string(REPLACE "<sc>" ";" text "${text}")
    foreach(need "reaper.defer(next_job)" "reaper.defer(function() step(j) end)")
        string(FIND "${text}" "${need}" at)
        if(at EQUAL -1)
            string(APPEND problems "missing ${need}\n")
        endif()
    endforeach()
    set(${out} "${problems}" PARENT_SCOPE)
endfunction()

set(_failures 0)
file(READ "${SCRIPT}" real)
check_script("${real}" p)
if(NOT p STREQUAL "")
    message(STATUS "FAIL: reaper_import_check.lua:\n${p}")
    math(EXPR _failures "${_failures} + 1")
endif()
set(good_tail "reaper.defer(next_job)\nreaper.defer(function() step(j) end)\n")
foreach(bad
        "local t = reaper.time_precise()\nwhile reaper.time_precise() - t < 60 do end\n"
        "while true do if reaper.CountTracks(0) > 0 then break end end\n"
        "repeat\n  n = reaper.CountTracks(0)\nuntil false\n"
        "local st = load_state()\nwhile st.tracks == 0 do st = load_state() end\n")
    check_script("${bad}${good_tail}" p)
    if(p STREQUAL "")
        message(STATUS "FAIL: planted busy wait passed: ${bad}")
        math(EXPR _failures "${_failures} + 1")
    endif()
endforeach()
check_script("local x = 1\nnext_job()\n" p)
if(NOT p MATCHES "instead of scheduling")
    message(STATUS "FAIL: a synchronous start passed")
    math(EXPR _failures "${_failures} + 1")
endif()
if(_failures)
    message(FATAL_ERROR "reaper_script_loops: ${_failures} failure(s)")
endif()
message(STATUS "reaper_script_loops: OK")
