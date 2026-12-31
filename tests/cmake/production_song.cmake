# Shared by the production export tests: small hand-written songs, and the events of a MIDI file as plain lines.
# include() it and set PS_TEST to the name shown in failures.

function(ps_check what)  # ps_check(<text> <condition...>)
    if(NOT (${ARGN}))
        message(FATAL_ERROR "${PS_TEST}: ${what}")
    endif()
endfunction()

# One track as JSON. notes: [id,start,length,key,velocity,articulation,false,""] (articulation 0 normal, 1 staccato,
# 2 legato, 3 accent, 4 tenuto, 5 marcato); controls: [tick,type,a,b] (type 0 program, 1 controller, 2 bend, 3 pressure).
function(ps_track out id name role channel program muted notes controls)
    set(${out} "{\"channel\":${channel},\"controls\":[${controls}],\"engine\":\"\",\"id\":${id},\"locked\":false,\"muted\":${muted},\"name\":\"${name}\",\"notes\":[${notes}],\"program\":${program},\"role\":\"${role}\",\"solo\":false}" PARENT_SCOPE)
endfunction()

# A project file: 4/4, 480 ticks per quarter note, 120 BPM, C major (or the tonic 0..11 given next, and then its key changes as JSON), one section of `bars` bars. `chords` and `tracks` are
# JSON texts without the outer brackets.
function(ps_project path bars chords tracks)
    set(_tonic 0)
    if(ARGC GREATER 4)
        set(_tonic "${ARGV4}")
    endif()
    set(_changes "")
    if(ARGC GREATER 5)
        set(_changes "${ARGV5}")
    endif()
    set(_body "{\"chords\":[${chords}],\"key\":{\"scale\":\"major\",\"tonic\":${_tonic}},\"keyChanges\":[${_changes}],\"metadata\":{},\"motifs\":[],\"nextId\":900,\"schema\":\"midigenesis.composition\",\"schemaVersion\":1,\"sections\":[{\"bars\":${bars},\"energy\":0.5,\"label\":\"a\",\"locked\":false,\"startBar\":0,\"tension\":0.5,\"type\":\"a\"}],\"seed\":1,\"time\":{\"meters\":[{\"bar\":0,\"denominator\":4,\"numerator\":4}],\"ppq\":480,\"tempos\":[{\"microsPerQuarter\":500000,\"tick\":0}]},\"title\":\"Small song\",\"tracks\":[${tracks}]}")
    string(SHA256 _sha "${_body}")
    # file(WRITE) writes CRLF on Windows, which breaks the body hash; file(CONFIGURE) keeps LF and adds the final newline.
    set(_ps_text "{\"contentSha256\":\"${_sha}\",\"format\":\"midigenesis.project\",\"formatVersion\":1}\n${_body}")
    file(CONFIGURE OUTPUT "${path}" CONTENT "@_ps_text@" @ONLY NEWLINE_STYLE UNIX)
endfunction()

# The events of a MIDI file, read by the independent reader (mg_oracle_smf --dump), one list entry per event:
#   t=1 tick=0 kind=cc ch=0 num=20 value=40      (t counts the tracks of the file from 0; the conductor is 0)
function(ps_events out oracle path)
    execute_process(COMMAND "${oracle}" --dump "${path}" OUTPUT_VARIABLE _text ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "${PS_TEST}: the independent reader refuses ${path}: ${_text}${_err}")
    endif()
    string(REPLACE "\r" "" _text "${_text}")
    string(REPLACE "[" "<" _text "${_text}")  # square brackets would join list entries
    string(REPLACE "]" ">" _text "${_text}")
    string(REPLACE "\n" ";" _rows "${_text}")
    set(_t -1)
    set(_event "")
    set(_all "")
    foreach(_row IN LISTS _rows)
        if(_row STREQUAL "  <" OR _row MATCHES "^  <>")
            math(EXPR _t "${_t} + 1")
        elseif(_row STREQUAL "   {")
            set(_event "t=${_t}")
        elseif(_row MATCHES "^    \"([a-z]+)\": \"?([^\",]*)\"?,?$")
            string(APPEND _event " ${CMAKE_MATCH_1}=${CMAKE_MATCH_2}")
        elseif(_row MATCHES "^   }")
            list(APPEND _all "${_event}")
        endif()
    endforeach()
    ps_check("no event was read from ${path}" _all)
    set(${out} "${_all}" PARENT_SCOPE)
endfunction()

# "name=hash" lines of every file below a folder.
function(ps_tree out dir)
    file(GLOB_RECURSE _files RELATIVE "${dir}" "${dir}/*")
    list(SORT _files)
    set(_lines "")
    foreach(_f IN LISTS _files)
        file(SHA256 "${dir}/${_f}" _h)
        list(APPEND _lines "${_f}=${_h}")
    endforeach()
    set(${out} "${_lines}" PARENT_SCOPE)
endfunction()
