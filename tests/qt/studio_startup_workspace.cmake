# MG-3531 (W7-60) studio.startup_workspace: the real studio program opens an existing song workspace folder made by the
# workspace command line, shows the window on that song, exits normally and lets go of the folder.
#   cmake -DSTUDIO=<midigenesis_studio> -DWS=<midigenesis_ws> -DWORK=<scratch folder> -P studio_startup_workspace.cmake
# Steps: a small MGL song without locks (written into WORK: compose on a song with a locked chord stops with
# ws.service.not_permitted, see the MG-3531 evidence) is imported with midigenesis_ws import --into WORK/song;
# midigenesis_studio --smoke-window --workspace WORK/song must exit 0
# and print "main window shown: yes" with the song's title; afterwards the workspace lock description
# (WORK/song/workspace.lock, mg.workspace.lock/1) must be the studio's own (a new session, not the command line's) and read
# "released" (a normal close; a crashed or still-running studio leaves "held"); then midigenesis_ws compose must write
# to the workspace (exit 0). Planted fault: a copy of the description with the state set to held must be refused by the
# same release check. Any failure ends with FATAL_ERROR; the OK line is the last line.
cmake_minimum_required(VERSION 3.25)
foreach(v STUDIO WS WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "studio_startup_workspace: -D${v}= is required")
    endif()
endforeach()
set(song "${WORK}/song")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(TITLE "Flow W7-60")
set(PLAN "${WORK}/flow.mgl")
file(WRITE "${PLAN}" "MGL 1\nCOMPOSITION \"${TITLE}\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS\n"
    "HARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK MEL { ROLE lead; THEME T }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE bass }\n")

execute_process(COMMAND "${WS}" import "${PLAN}" --into "${song}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "studio_startup_workspace: import exited ${rc}: ${out}${err}")
endif()
file(READ "${song}/workspace.lock" before)
string(JSON before_session GET "${before}" session)

# The release check: the description is the studio's (its session differs from the command line's) and reads released.
function(released_check text label out_ok out_why)
    string(JSON state ERROR_VARIABLE e1 GET "${text}" state)
    string(JSON session ERROR_VARIABLE e2 GET "${text}" session)
    if(e1 OR e2)
        set(${out_ok} FALSE PARENT_SCOPE)
        set(${out_why} "${label}: the lock description cannot be read" PARENT_SCOPE)
    elseif(session STREQUAL before_session)
        set(${out_ok} FALSE PARENT_SCOPE)
        set(${out_why} "${label}: the lock description is still the command line's (the studio did not open the workspace)" PARENT_SCOPE)
    elseif(NOT state STREQUAL "released")
        set(${out_ok} FALSE PARENT_SCOPE)
        set(${out_why} "${label}: the lock description reads ${state}, not released" PARENT_SCOPE)
    else()
        set(${out_ok} TRUE PARENT_SCOPE)
        set(${out_why} "" PARENT_SCOPE)
    endif()
endfunction()

execute_process(COMMAND "${STUDIO}" --smoke-window --workspace "${song}" --profile "${WORK}/profile" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err
                TIMEOUT 50)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "studio_startup_workspace: the studio exited ${rc}: ${out}${err}")
endif()
string(FIND "${out}" "main window shown: yes title=\"MidiGenesis Studio - ${TITLE}\"" at)
if(at LESS 0)
    message(FATAL_ERROR "studio_startup_workspace: the window did not show the song '${TITLE}': ${out}")
endif()

file(READ "${song}/workspace.lock" after)
released_check("${after}" "after the studio" ok why)
if(NOT ok)
    message(FATAL_ERROR "studio_startup_workspace: ${why}")
endif()

# Planted fault: the same description left reading held (as after a crash) must be refused.
string(JSON planted SET "${after}" state "\"held\"")
released_check("${planted}" "planted held copy" ok why)
if(ok)
    message(FATAL_ERROR "studio_startup_workspace: the planted held description was not refused")
endif()

execute_process(COMMAND "${WS}" compose "${song}" --seed 1 --rounds 0 RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "studio_startup_workspace: a write after the studio exited failed (exit ${rc}): ${out}${err}")
endif()
message("studio_startup_workspace: OK (window shown on '${TITLE}', lock released by the studio, workspace written after exit; planted held refused)")
