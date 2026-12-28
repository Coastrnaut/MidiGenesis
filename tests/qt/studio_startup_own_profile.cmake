# MG-5234 studio.startup_own_profile: the real studio program with a profile of its own.
#   cmake -DSTUDIO=<midigenesis_studio> -DWS=<midigenesis_ws> -DWORK=<scratch folder> -P studio_startup_own_profile.cmake
# Every start here has --profile, also those that must be refused. Whether the person's own places stay as they are is
# judged in tests/gui/test_studio_own_profile.cpp with a stand-in person; the real ones are not looked at.
#   1. A first start opens a song: exit 0, the lines "main window shown: yes" and "own profile: <folder>", and the settings,
#      the recent songs (naming that song) and the app data are in the folder.
#   2. A second start with the same folder ends well and keeps the song in the recent songs.
#   3. Refused, with exit code 2, the code on the error output and no line about a window: no folder, a misspelt switch, a
#      file in place of the folder.
cmake_minimum_required(VERSION 3.25)
foreach(v STUDIO WS WORK)
    if(NOT ${v})
        message(FATAL_ERROR "studio_startup_own_profile: -D${v}= is required")
    endif()
endforeach()
set(profile "${WORK}/own")
set(song "${WORK}/Song In The Profile")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/plan.mgl" "MGL 1\nCOMPOSITION \"Own Profile\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 2 BARS\n"
    "HARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK MEL { ROLE lead; THEME T }\n")
execute_process(COMMAND "${WS}" import "${WORK}/plan.mgl" --into "${song}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "studio_startup_own_profile: import exited ${rc}: ${out}${err}")
endif()

function(must_hold what text part)
    string(FIND "${text}" "${part}" at)
    if(at LESS 0)
        message(FATAL_ERROR "studio_startup_own_profile: ${what} lacks '${part}': ${text}")
    endif()
endfunction()

set(first --workspace "${song}")
set(second "")
foreach(start first second)
    execute_process(COMMAND "${STUDIO}" --smoke-window --profile "${profile}" ${${start}} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 50)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "studio_startup_own_profile: the ${start} start exited ${rc}: ${out}${err}")
    endif()
    must_hold("the ${start} start's output" "${out}" "main window shown: yes")
    must_hold("the ${start} start's output" "${out}" "own profile: ${profile}")
    foreach(kept "MidiGenesis/MidiGenesis Studio.recent.ini" "data/library.sqlite")
        if(NOT EXISTS "${profile}/${kept}")
            message(FATAL_ERROR "studio_startup_own_profile: after the ${start} start ${kept} is not in the profile")
        endif()
    endforeach()
    file(READ "${profile}/MidiGenesis/MidiGenesis Studio.recent.ini" recent)
    must_hold("the recent songs after the ${start} start" "${recent}" "Song In The Profile")
endforeach()

# refused(<what> <code> <arguments...>)
function(refused what code)
    execute_process(COMMAND "${STUDIO}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 50)
    if(NOT rc EQUAL 2 OR out MATCHES "main window shown")
        message(FATAL_ERROR "studio_startup_own_profile: ${what} was not refused (exit ${rc}): ${out}${err}")
    endif()
    must_hold("the refusal of ${what}" "${err}" "[${code}]")
endfunction()
file(WRITE "${WORK}/a file" "x")
refused("a file in place of the folder" profile.folder --smoke-window --profile "${WORK}/a file")
refused("a misspelt switch" profile.arguments --smoke-window --profiles "${WORK}/never")
refused("no folder" profile.arguments --smoke-window --profile)
if(EXISTS "${WORK}/never")
    message(FATAL_ERROR "studio_startup_own_profile: a refused start made its folder")
endif()
message("studio_startup_own_profile: OK (two starts with one profile, 3 refusals)")
