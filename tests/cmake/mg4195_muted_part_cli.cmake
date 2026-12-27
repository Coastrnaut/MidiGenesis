# MG-4195: `export` and `midi-export` name each muted part and whether it is in the MIDI files; the files do not change.
# cmake -DCLI=<midigenesis> -DWORK=<dir> -P mg4195_muted_part_cli.cmake
# The projects are written here by hand: Lead (2 notes), Pad (muted, 1 note), Bass (2 notes), Sketch (muted, no notes).
#   lines     both commands, with and without --exclude-muted, print exactly the two lines of
#             specs/4195-mg-4195-muted-part-named-on-export/contracts/muted-part-lines.md, in song order, in their place;
#             PF-1 "silent": the same line check refuses the output with the muted_part lines taken out;
#   none      the same song with nothing muted prints no muted_part line;
#   bytes     without the option every written .mid file equals the one of the song with nothing muted; PF-2: the same
#             comparison refuses a folder in which one .mid file has one byte more.
#   --out     `export SONG --out OUT.mid` (which refuses --exclude-muted) prints the same two lines without the hint to the
#             option, before its "wrote" line; PF-1 there too; OUT.mid equals the one of the song with nothing muted.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(check what)
    if(NOT (${ARGN}))
        message(FATAL_ERROR "mg4195_muted_part_cli: ${what}")
    endif()
endfunction()
function(track out id name role channel muted notes)
    set(${out} "{\"channel\":${channel},\"controls\":[],\"engine\":\"\",\"id\":${id},\"locked\":false,\"muted\":${muted},\"name\":\"${name}\",\"notes\":[${notes}],\"program\":0,\"role\":\"${role}\",\"solo\":false}" PARENT_SCOPE)
endfunction()
function(write_project path muted)
    track(_lead 10 "Lead" "lead" 0 false "[1,0,480,60,90,0,false,\"\"],[2,480,480,62,90,0,false,\"\"]")
    track(_pad 11 "Pad" "pad" 1 ${muted} "[3,0,3840,48,80,0,false,\"\"]")
    track(_bass 12 "Bass" "bass" 2 false "[4,0,960,36,100,0,false,\"\"],[5,960,960,38,100,0,false,\"\"]")
    track(_sketch 13 "Sketch" "other" 3 ${muted} "")
    set(_body "{\"chords\":[],\"key\":{\"scale\":\"major\",\"tonic\":0},\"keyChanges\":[],\"metadata\":{},\"motifs\":[],\"nextId\":20,\"schema\":\"midigenesis.composition\",\"schemaVersion\":1,\"sections\":[{\"bars\":2,\"energy\":0.5,\"label\":\"a\",\"locked\":false,\"startBar\":0,\"tension\":0.5,\"type\":\"a\"}],\"seed\":1,\"time\":{\"meters\":[{\"bar\":0,\"denominator\":4,\"numerator\":4}],\"ppq\":480,\"tempos\":[{\"microsPerQuarter\":500000,\"tick\":0}]},\"title\":\"Muted parts\",\"tracks\":[${_lead},${_pad},${_bass},${_sketch}]}")
    string(SHA256 _sha "${_body}")
    # file(WRITE) writes CRLF on Windows, which breaks the body hash; file(CONFIGURE) keeps LF.
    set(_ps_text "{\"contentSha256\":\"${_sha}\",\"format\":\"midigenesis.project\",\"formatVersion\":1}\n${_body}")
    file(CONFIGURE OUTPUT "${path}" CONTENT "@_ps_text@" @ONLY NEWLINE_STYLE UNIX)
endfunction()

set(_in_1 "muted_part: track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there (--exclude-muted leaves it out)")
set(_in_2 "muted_part: track 4 'Sketch' is muted in the song but is in the MIDI files with no notes (--exclude-muted leaves it out)")
set(_out_1 "muted_part: track 2 'Pad' is muted in the song and is left out of the MIDI files (1 note)")
set(_out_2 "muted_part: track 4 'Sketch' is muted in the song and is left out of the MIDI files (no notes)")

# The line check: TRUE when `text` has exactly the two expected lines, the first before the second, both after `after`.
function(lines_ok result text first second after)
    set(_ok TRUE)
    string(REGEX MATCHALL "muted_part: [^\n]*" _all "${text}")
    list(LENGTH _all _n)
    if(NOT _n EQUAL 2)
        set(_ok FALSE)
    endif()
    string(FIND "${text}" "${first}\n" _a)
    string(FIND "${text}" "${second}\n" _b)
    string(FIND "${text}" "${after}" _c)
    if(_a LESS 0 OR _b LESS 0 OR _c LESS 0 OR NOT _a LESS _b OR NOT _c LESS _a)
        set(_ok FALSE)
    endif()
    set(${result} ${_ok} PARENT_SCOPE)
endfunction()
function(without_lines out text)
    string(REGEX REPLACE "muted_part: [^\n]*\n" "" _t "${text}")
    set(${out} "${_t}" PARENT_SCOPE)
endfunction()
# The byte check: TRUE when both folders hold the same .mid files (relative names) with the same bytes.
function(same_midi result a b)
    file(GLOB_RECURSE _fa RELATIVE "${a}" "${a}/*.mid")
    file(GLOB_RECURSE _fb RELATIVE "${b}" "${b}/*.mid")
    list(SORT _fa)
    list(SORT _fb)
    set(_ok TRUE)
    if(NOT _fa OR NOT "${_fa}" STREQUAL "${_fb}")
        set(_ok FALSE)
    else()
        foreach(_f IN LISTS _fa)
            file(SHA256 "${a}/${_f}" _ha)
            file(SHA256 "${b}/${_f}" _hb)
            if(NOT _ha STREQUAL _hb)
                set(_ok FALSE)
            endif()
        endforeach()
    endif()
    set(${result} ${_ok} PARENT_SCOPE)
endfunction()

write_project("${WORK}/muted.mgproj" true)
write_project("${WORK}/plain.mgproj" false)

# export (the bundle) and midi-export, with and without the option.
foreach(_cmd IN ITEMS export midi-export)
    if(_cmd STREQUAL "export")
        set(_extra --no-audio)
        set(_after "register_check: ")
    else()
        set(_extra "")
        set(_after "")  # before the summary line: checked below
    endif()
    foreach(_side IN ITEMS in out)
        set(_option "")
        set(_first "${_in_1}")
        set(_second "${_in_2}")
        if(_side STREQUAL "out")
            set(_option --exclude-muted)
            set(_first "${_out_1}")
            set(_second "${_out_2}")
        endif()
        execute_process(COMMAND "${CLI}" ${_cmd} "${WORK}/muted.mgproj" --dir "${WORK}/${_cmd}-${_side}" --name song ${_extra} ${_option}
                        RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
        check("${_cmd} ${_side}: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
        lines_ok(_ok "${_out}" "${_first}" "${_second}" "${_after}")
        check("${_cmd} ${_side}: the muted parts are not named as expected:\n${_out}" _ok)
        if(_cmd STREQUAL "midi-export")
            string(FIND "${_out}" "${_second}\nmidi-export " _at)
            check("midi-export ${_side}: the lines are not just before the summary line:\n${_out}" _at GREATER_EQUAL 0)
        endif()
        # PF-1 "silent": the output of the command before MG-4195 (no muted_part line) is refused by the same check.
        without_lines(_silent "${_out}")
        lines_ok(_ok "${_silent}" "${_first}" "${_second}" "${_after}")
        check("${_cmd} ${_side}: PF-1, output without the lines is accepted" NOT _ok)
    endforeach()
    # Nothing muted: no line.
    execute_process(COMMAND "${CLI}" ${_cmd} "${WORK}/plain.mgproj" --dir "${WORK}/${_cmd}-plain" --name song ${_extra}
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    check("${_cmd} plain: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
    check("${_cmd} plain: a muted_part line for a song with nothing muted:\n${_out}" NOT _out MATCHES "muted_part:")
    # The bytes: without the option the MIDI files are those of the song with nothing muted.
    same_midi(_same "${WORK}/${_cmd}-in" "${WORK}/${_cmd}-plain")
    check("${_cmd}: the MIDI files of the muted song differ from those of the song with nothing muted" _same)
    # PF-2: one byte more in one file is refused by the same comparison.
    file(COPY "${WORK}/${_cmd}-plain/" DESTINATION "${WORK}/${_cmd}-changed")
    file(GLOB_RECURSE _mids "${WORK}/${_cmd}-changed/*.mid")
    list(GET _mids 0 _one)
    file(APPEND "${_one}" "x")
    same_midi(_same "${WORK}/${_cmd}-in" "${WORK}/${_cmd}-changed")
    check("${_cmd}: PF-2, a changed MIDI file is accepted" NOT _same)
endforeach()
# `export SONG --out OUT.mid`: the same lines, without the hint (this form refuses --exclude-muted).
set(_out_in_1 "muted_part: track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there")
set(_out_in_2 "muted_part: track 4 'Sketch' is muted in the song but is in the MIDI files with no notes")
file(MAKE_DIRECTORY "${WORK}/out-muted" "${WORK}/out-plain")
execute_process(COMMAND "${CLI}" export "${WORK}/muted.mgproj" --out "${WORK}/out-muted/song.mid"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
check("export --out: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
lines_ok(_ok "${_out}" "${_out_in_1}" "${_out_in_2}" "")
check("export --out: the muted parts are not named as expected:\n${_out}" _ok)
string(FIND "${_out}" "${_out_in_2}\nwrote " _at)
check("export --out: the lines are not just before the wrote line:\n${_out}" _at GREATER_EQUAL 0)
check("export --out: a line names --exclude-muted, which this form refuses:\n${_out}" NOT _out MATCHES "muted_part: [^\n]*--exclude-muted")
without_lines(_silent "${_out}")
lines_ok(_ok "${_silent}" "${_out_in_1}" "${_out_in_2}" "")
check("export --out: PF-1, output without the lines is accepted" NOT _ok)
execute_process(COMMAND "${CLI}" export "${WORK}/muted.mgproj" --out "${WORK}/out-refused.mid" --exclude-muted
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
check("export --out --exclude-muted: exit ${_rc}, expected 2: ${_err}" _rc EQUAL 2)
execute_process(COMMAND "${CLI}" export "${WORK}/plain.mgproj" --out "${WORK}/out-plain/song.mid"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
check("export --out plain: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
check("export --out plain: a muted_part line for a song with nothing muted:\n${_out}" NOT _out MATCHES "muted_part:")
same_midi(_same "${WORK}/out-muted" "${WORK}/out-plain")
check("export --out: the MIDI file of the muted song differs from the one of the song with nothing muted" _same)
message("mg4195_muted_part_cli: OK")
