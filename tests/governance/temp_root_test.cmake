# core.test_temp_root (MG-4426): each run of a test program gets a temporary folder of its own (tests/support/
# mg_temp_root.h). It goes at the end; after a kill the next run of the same program removes it, and nothing else.
#
#   cmake -DRUNNER=<mg_core_tests> [-DQT_RUNNER=<mg_qt_tests>] -DWORK=<scratch dir> -P temp_root_test.cmake
#
# The planted programs are tests/core_standalone/temp_root_probe.cpp and tests/qt/temp_root_qt_probe.cpp. Every folder
# here is made by this test: below WORK, and with QT_RUNNER one folder in Qt's test area of the user's data.
cmake_minimum_required(VERSION 3.25)
set(failures 0)
set(T "${WORK}/temp")
unset(ENV{MG_KEEP_TEMP})
unset(ENV{MG_TEST_TEMP_ROOT})

function(check cond msg)
    cmake_language(EVAL CODE "if(${cond})\n set(ok ON)\nelse()\n set(ok OFF)\nendif()")
    if(ok)
        message("PASS ${msg}")
    else()
        message("FAIL ${msg}")
        math(EXPR failures "${failures} + 1")
        set(failures ${failures} PARENT_SCOPE)
    endif()
endfunction()

# An empty temporary folder for the next case.
function(fresh)
    file(REMOVE_RECURSE "${T}")
    file(MAKE_DIRECTORY "${T}")
    foreach(v TEMP TMP TMPDIR)
        file(TO_NATIVE_PATH "${T}" n)
        set(ENV{${v}} "${n}")
    endforeach()
endfunction()

# probe(<args...>): runs the planted program; sets rc, out (standard output), err and folder (its run folder).
# Files, not pipes: a child that goes on would keep a pipe open.
function(probe)
    execute_process(COMMAND "${RUNNER}" temp_root_probe ${ARGN} RESULT_VARIABLE rc
                    OUTPUT_FILE "${WORK}/out.txt" ERROR_FILE "${WORK}/err.txt")
    file(READ "${WORK}/out.txt" out)
    file(READ "${WORK}/err.txt" err)
    string(REGEX MATCH "temp=([^\r\n]*)" m "${out}")
    string(REGEX REPLACE "/+$" "" folder "${CMAKE_MATCH_1}")
    foreach(v rc out err folder)
        set(${v} "${${v}}" PARENT_SCOPE)
    endforeach()
endfunction()

# Names in the temporary folder.
function(names out)
    file(GLOB found LIST_DIRECTORIES true RELATIVE "${T}" "${T}/*")
    set(${out} "${found}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")

# --- 1. A run leaves nothing behind -----------------------------------------------------------------------------------
foreach(code 0 1)
    fresh()
    probe(leave ${code})
    check("rc EQUAL ${code}" "leave: the result ${code} of the program is passed on (${rc})")
    cmake_path(IS_PREFIX T "${folder}" NORMALIZE inside)
    check("inside AND NOT folder STREQUAL T" "leave: the program has a temporary folder of its own (${folder})")
    names(left)
    check("left STREQUAL \"\"" "leave: nothing is left after result ${code} (${left})")
endforeach()
fresh()
probe(exit 3)
names(left)
check("rc EQUAL 3 AND left STREQUAL \"\"" "exit: nothing is left after std::exit from inside the folder (${rc}; ${left})")
fresh()
execute_process(COMMAND "${RUNNER}" --list OUTPUT_QUIET)
execute_process(COMMAND "${RUNNER}" --planted-marker OUTPUT_QUIET)
names(left)
check("left STREQUAL \"\"" "list: --list and --planted-marker make no folder")

# --- 2. MG_KEEP_TEMP=1 ------------------------------------------------------------------------------------------------
fresh()
probe(die)
set(killed "${folder}")
set(ENV{MG_KEEP_TEMP} 1)
probe(leave 0)
unset(ENV{MG_KEEP_TEMP})
check("EXISTS \"${folder}/probe/below/file.txt\"" "keep: the folder of the run stays")
string(FIND "${err}" "MG_KEEP_TEMP=1: kept " at)
check("at GREATER -1" "keep: its path is printed")
check("EXISTS \"${killed}/probe/below/file.txt\"" "keep: a left-over stays as well")

# --- 3. No temporary folder: the program runs as before ---------------------------------------------------------------
fresh()
foreach(v TEMP TMP TMPDIR)
    set(ENV{${v}} "${WORK}/not-there")
endforeach()
execute_process(COMMAND "${RUNNER}" temp_root_probe plain RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err)
check("rc EQUAL 0" "missing: the program runs without a temporary folder (${rc} ${err})")

# --- 4. A killed run is cleaned up by the next run of the same program ------------------------------------------------
fresh()
probe(die)
set(killed "${folder}")
check("rc EQUAL 9 AND EXISTS \"${killed}/mg-run\" AND EXISTS \"${killed}/probe/read-only.txt\"" "killed: its folder is there")
cmake_path(GET killed FILENAME name)
string(REGEX MATCH "^mgt-[0-9a-f]+-" prefix "${name}")
file(READ "${killed}/mg-run" note)

# Folders that would go wrongly if one of the rules were missing.
file(MAKE_DIRECTORY "${T}/${prefix}nonote")
file(WRITE "${T}/${prefix}nonote/keep.txt" "no note\n")
string(REPLACE "temp_root_probe" "another_program" other "${note}")
file(WRITE "${T}/${prefix}other/mg-run" "${other}")
file(MAKE_DIRECTORY "${T}/mgt-000000-zz")
file(COPY_FILE "${killed}/mg-run" "${T}/mgt-000000-zz/mg-run")  # this program's note under the name of another program
file(WRITE "${T}/mgt-notes/keep.txt" "similar name\n")
file(WRITE "${T}/${name}x/deep/keep.txt" "a left-over with an entry that is never opened\n")
file(COPY_FILE "${killed}/mg-run" "${T}/${name}x/mg-run")  # byte for byte: file(WRITE) ends lines with CRLF on Windows
string(CONCAT word "hold" "out")  # put together here: no such path is in the repository
file(WRITE "${T}/${name}x/deep/r6-${word}/keep.txt" "protected\n")

probe(leave 0)
check("NOT EXISTS \"${killed}\"" "killed: the next run removes it, read-only file included")
check("EXISTS \"${T}/${prefix}nonote/keep.txt\"" "no note: a folder without a note stays")
check("EXISTS \"${T}/${prefix}other/mg-run\"" "other program: the left-over of another program stays")
check("EXISTS \"${T}/mgt-000000-zz/mg-run\"" "other name: a folder under another program's name stays")
check("EXISTS \"${T}/mgt-notes/keep.txt\"" "similar name: a folder with a similar name stays")
check("EXISTS \"${T}/${name}x/deep/r6-${word}/keep.txt\"" "protected: an entry with a protected name stays")
check("NOT EXISTS \"${T}/${name}x/deep/keep.txt\"" "protected: the rest around it goes")

# --- 5. A folder in use stays -----------------------------------------------------------------------------------------
fresh()
probe(second)
string(FIND "${out}" "second run: 0, own files: there" at)
check("at GREATER -1" "in use: a second run leaves the folder of a run that goes on (${out})")
names(left)
check("left STREQUAL \"\"" "in use: both are gone at the end (${left})")

# --- 6. A child that outlives its run keeps the folder ----------------------------------------------------------------
fresh()
probe(parent "${WORK}/go")
set(killed "${folder}")
set(parent_rc ${rc})
probe(leave 0)
set(kept OFF)
if(EXISTS "${killed}/probe/below/file.txt")
    set(kept ON)
endif()
file(WRITE "${WORK}/go" "end\n")  # before any check: the child must not go on
check("parent_rc EQUAL 9" "child: it was running when its run ended (${parent_rc})")
check("kept" "child: the folder stays while the child is running")
foreach(i RANGE 50)
    probe(leave 0)
    if(NOT EXISTS "${killed}")
        break()
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.2)
endforeach()
check("NOT EXISTS \"${killed}\"" "child: the folder goes once the child has ended")

# --- 7. Many runs at once ---------------------------------------------------------------------------------------------
fresh()
set(runs "")
foreach(i RANGE 1 8)
    list(APPEND runs COMMAND "${RUNNER}" temp_root_probe leave 0)
endforeach()
execute_process(${runs} RESULTS_VARIABLE results OUTPUT_QUIET ERROR_VARIABLE err)
names(left)
check("results STREQUAL \"0;0;0;0;0;0;0;0\" AND left STREQUAL \"\"" "at once: eight runs pass and leave nothing (${results}; ${left}; ${err})")

# --- 8. Qt: the folder in the user's data -----------------------------------------------------------------------------
if(QT_RUNNER)
    function(qt_probe die)
        execute_process(COMMAND "${CMAKE_COMMAND}" -E env MG_PROBE_DIE=${die} "${QT_RUNNER}" temp_root_qt_probe
                        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
        string(REGEX MATCH "data=([^\r\n]*)" m "${out}")
        set(rc "${rc}" PARENT_SCOPE)
        set(data "${CMAKE_MATCH_1}" PARENT_SCOPE)
    endfunction()
    fresh()
    qt_probe(1)
    set(killed "${data}")
    string(REGEX MATCH "^(.*/[.]?qttest/)(.*/)?(mg-qtest-[^/]+)" m "${killed}")
    set(own "${CMAKE_MATCH_0}")
    check("NOT own STREQUAL \"\" AND EXISTS \"${killed}/probe.txt\"" "qt: the folder of the killed run is there (${killed})")
    if(NOT own STREQUAL "")
        string(RANDOM LENGTH 12 r)
        file(WRITE "${own}-${r}/keep.txt" "belongs to another run\n")
        qt_probe(0)
        check("rc EQUAL 0 AND NOT EXISTS \"${own}\"" "qt: the next run removes it (${rc})")
        check("EXISTS \"${own}-${r}/keep.txt\"" "qt: the folder of another run stays")
        file(REMOVE_RECURSE "${own}-${r}")
    endif()
endif()

file(REMOVE_RECURSE "${WORK}")
if(failures GREATER 0)
    message(FATAL_ERROR "test_temp_root: ${failures} checks failed")
endif()
message("test_temp_root: OK")
