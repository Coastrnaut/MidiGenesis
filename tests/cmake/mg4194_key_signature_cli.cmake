# MG-4194 cli.mg4194.key_signature: `midigenesis midi-export` writes A minor_pentatonic and A blues with the key signature
# of A minor (FF 59 02 00 01: no sharps or flats, minor) and names it on stderr; a second midi-export of the written file
# names the same exact key, so it was read back. PF-1: the signature of the present choice (FF 59 02 03 00, A major) is
# given to the same byte check, which must refuse it. The projects are written here by hand; bytes are read from the file.
# cmake -DCLI=<midigenesis> -DWORK=<dir> -P mg4194_key_signature_cli.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(check what)
    if(NOT (${ARGN}))
        message(FATAL_ERROR "mg4194_key_signature_cli: ${what}")
    endif()
endfunction()
function(write_project path scale)
    set(_lead "{\"channel\":0,\"controls\":[],\"engine\":\"\",\"id\":10,\"locked\":false,\"muted\":false,\"name\":\"Lead\",\"notes\":[[1,0,480,57,90,0,false,\"\"],[2,480,480,60,90,0,false,\"\"]],\"program\":0,\"role\":\"lead\",\"solo\":false}")
    set(_body "{\"chords\":[],\"key\":{\"scale\":\"${scale}\",\"tonic\":9},\"keyChanges\":[],\"metadata\":{},\"motifs\":[],\"nextId\":20,\"schema\":\"midigenesis.composition\",\"schemaVersion\":1,\"sections\":[{\"bars\":2,\"energy\":0.5,\"label\":\"a\",\"locked\":false,\"startBar\":0,\"tension\":0.5,\"type\":\"a\"}],\"seed\":1,\"time\":{\"meters\":[{\"bar\":0,\"denominator\":4,\"numerator\":4}],\"ppq\":480,\"tempos\":[{\"microsPerQuarter\":500000,\"tick\":0}]},\"title\":\"Near key\",\"tracks\":[${_lead}]}")
    string(SHA256 _sha "${_body}")
    # file(CONFIGURE) keeps LF, so the body hash holds on Windows too (as midi_export_exclude_muted.cmake).
    set(_ps_text "{\"contentSha256\":\"${_sha}\",\"format\":\"midigenesis.project\",\"formatVersion\":1}\n${_body}")
    file(CONFIGURE OUTPUT "${path}" CONTENT "@_ps_text@" @ONLY NEWLINE_STYLE UNIX)
endfunction()
# TRUE when the hex of a file holds the key signature of A minor and not that of A major.
function(a_minor_signature out hex)
    string(FIND "${hex}" "ff59020001" _minor)
    string(FIND "${hex}" "ff59020300" _major)
    if(_minor GREATER_EQUAL 0 AND _major LESS 0)
        set(${out} TRUE PARENT_SCOPE)
    else()
        set(${out} FALSE PARENT_SCOPE)
    endif()
endfunction()

foreach(_scale IN ITEMS minor_pentatonic blues)
    write_project("${WORK}/${_scale}.mgproj" ${_scale})
    execute_process(COMMAND "${CLI}" midi-export "${WORK}/${_scale}.mgproj" --dir "${WORK}/${_scale}" --name song
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    check("${_scale}: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
    file(READ "${WORK}/${_scale}/song/song.mid" _hex HEX)
    a_minor_signature(_ok "${_hex}")
    check("${_scale}: the song file has no A minor key signature" _ok)
    string(HEX "mg:key A ${_scale}" _text)
    string(FIND "${_hex}" "${_text}" _at)
    check("${_scale}: the exact key text is missing" _at GREATER_EQUAL 0)
    check("${_scale}: the remark does not name A minor: ${_err}"
          _err MATCHES "key A ${_scale} at bar 1 written as a minor key signature \\(A minor, no sharps or flats\\)")
    # The written file read back: its own export names the same exact key.
    execute_process(COMMAND "${CLI}" midi-export "${WORK}/${_scale}/song/song.mid" --dir "${WORK}/${_scale}-again" --name song
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    check("${_scale} again: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
    check("${_scale} again: the key was not read back: ${_err}" _err MATCHES "key A ${_scale} at bar 1 written as a minor key signature")
endforeach()

# PF-1: the present choice (A major, three sharps) is refused by the same check.
string(REPLACE "ff59020001" "ff59020300" _planted "${_hex}")
a_minor_signature(_ok "${_planted}")
check("planted: the signature of the present choice passed the check" NOT _ok)
message("mg4194_key_signature_cli: OK")
