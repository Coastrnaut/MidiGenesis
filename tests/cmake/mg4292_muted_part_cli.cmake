# MG-4292: the workspace CLI export names each muted part; the files do not change.
# cmake -DWS=<midigenesis_ws> -DCLI=<midigenesis> -DWORK=<dir> -P mg4292_muted_part_cli.cmake
# The projects are written here by hand: LEAD (2 notes), PAD (muted, 1 note), BASS (2 notes).
#   ws        `midigenesis_ws import` then `export --out ws.mid` prints the line of
#             specs/4292-mg-4292-muted-part-named-everywhere/contracts/muted-parts.md (no option hint) before its
#             "exported version" line; `--json` has `muted_parts` with the same text; the song with nothing muted prints
#             no line and has no field; ws.mid equals the one of the song with nothing muted.
#   mgl       `mgl compile plan.mgl --base muted.mgproj --out out.mid` keeps the locked, muted PAD as it is and prints the
#             same line (no option hint) before its "wrote" line; over plain.mgproj no line, and out.mid is byte for byte
#             the one compiled over plain.mgproj.
# Planted faults "silent": C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-commands-silent.patch (ws part) and
# planted-4292-mgl-silent.patch (mgl part).
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(check what)
    if(NOT (${ARGN}))
        message(FATAL_ERROR "mg4292_muted_part_cli: ${what}")
    endif()
endfunction()
function(track out id name role channel muted locked notes)
    set(${out} "{\"channel\":${channel},\"controls\":[],\"engine\":\"\",\"id\":${id},\"locked\":${locked},\"muted\":${muted},\"name\":\"${name}\",\"notes\":[${notes}],\"program\":0,\"role\":\"${role}\",\"solo\":false}" PARENT_SCOPE)
endfunction()
# muted: the mute flag of PAD; PAD is locked (so that `mgl compile --base` keeps it as it is).
function(write_project path muted)
    track(_lead 10 "LEAD" "lead" 0 false false "[1,0,480,60,90,0,false,\"\"],[2,480,480,62,90,0,false,\"\"]")
    track(_pad 11 "PAD" "pad" 1 ${muted} true "[3,0,3840,48,80,0,false,\"\"]")
    track(_bass 12 "BASS" "bass" 2 false false "[4,0,960,36,100,0,false,\"\"],[5,960,960,38,100,0,false,\"\"]")
    set(_body "{\"chords\":[],\"key\":{\"scale\":\"major\",\"tonic\":0},\"keyChanges\":[],\"metadata\":{},\"motifs\":[],\"nextId\":20,\"schema\":\"midigenesis.composition\",\"schemaVersion\":1,\"sections\":[{\"bars\":2,\"energy\":0.5,\"label\":\"A\",\"locked\":false,\"startBar\":0,\"tension\":0.5,\"type\":\"a\"}],\"seed\":1,\"time\":{\"meters\":[{\"bar\":0,\"denominator\":4,\"numerator\":4}],\"ppq\":480,\"tempos\":[{\"microsPerQuarter\":500000,\"tick\":0}]},\"title\":\"Muted parts\",\"tracks\":[${_lead},${_pad},${_bass}]}")
    string(SHA256 _sha "${_body}")
    # file(WRITE) writes CRLF on Windows, which breaks the body hash; file(CONFIGURE) keeps LF.
    set(_ps_text "{\"contentSha256\":\"${_sha}\",\"format\":\"midigenesis.project\",\"formatVersion\":1}\n${_body}")
    file(CONFIGURE OUTPUT "${path}" CONTENT "@_ps_text@" @ONLY NEWLINE_STYLE UNIX)
endfunction()

write_project("${WORK}/muted.mgproj" true)
write_project("${WORK}/plain.mgproj" false)
set(_line "track 2 'PAD' is muted in the song but is in the MIDI files with its 1 note, so it plays there")

# ---- ws: midigenesis_ws export ----
foreach(_side IN ITEMS muted plain)
    execute_process(COMMAND "${WS}" import "${WORK}/${_side}.mgproj" --into "${WORK}/ws-${_side}"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    check("ws import ${_side}: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
    execute_process(COMMAND "${WS}" export "${WORK}/ws-${_side}" --out "${WORK}/ws-${_side}.mid"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    check("ws export ${_side}: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
    set(_text_${_side} "${_out}")
    execute_process(COMMAND "${WS}" export "${WORK}/ws-${_side}" --out "${WORK}/ws-${_side}-json.mid" --json
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    check("ws export --json ${_side}: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
    set(_json_${_side} "${_out}")
endforeach()
string(FIND "${_text_muted}" "muted_part: ${_line}\nexported version " _at)
check("ws export: the muted part is not named just before the summary line:\n${_text_muted}" _at GREATER_EQUAL 0)
string(REGEX MATCHALL "muted_part: [^\n]*" _all "${_text_muted}")
list(LENGTH _all _n)
check("ws export: ${_n} muted_part lines instead of 1:\n${_text_muted}" _n EQUAL 1)
check("ws export plain: a muted_part line for a song with nothing muted:\n${_text_plain}" NOT _text_plain MATCHES "muted_part:")
string(JSON _n ERROR_VARIABLE _jerr LENGTH "${_json_muted}" muted_parts)
check("ws export --json: no muted_parts array (${_jerr}):\n${_json_muted}" NOT _jerr AND _n EQUAL 1)
string(JSON _first ERROR_VARIABLE _jerr GET "${_json_muted}" muted_parts 0)
check("ws export --json: muted_parts[0] is '${_first}'" "${_first}" STREQUAL "${_line}")
string(JSON _none ERROR_VARIABLE _jerr GET "${_json_plain}" muted_parts)
check("ws export --json plain: a muted_parts field for a song with nothing muted:\n${_json_plain}" _jerr)
file(SHA256 "${WORK}/ws-muted.mid" _a)
file(SHA256 "${WORK}/ws-plain.mid" _b)
check("ws export: ws.mid of the muted song differs from the one of the song with nothing muted" _a STREQUAL _b)

# ---- mgl: midigenesis mgl compile --base --out ----
set(_plan_text [=[MGL 1
COMPOSITION "Muted parts"
TEMPO 120
KEY C_MAJOR
METER 4/4
SECTION A 2 BARS
HARMONY main { C | G }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
TRACK PAD { ROLE pad; ENGINE pad_voice_led }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER C2..C3 }
]=])
file(CONFIGURE OUTPUT "${WORK}/plan.mgl" CONTENT "@_plan_text@" @ONLY NEWLINE_STYLE UNIX)
foreach(_side IN ITEMS muted plain)
    execute_process(COMMAND "${CLI}" mgl compile "${WORK}/plan.mgl" --base "${WORK}/${_side}.mgproj" --out "${WORK}/mgl-${_side}.mid"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    check("mgl compile ${_side}: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
    set(_mgl_${_side} "${_out}")
endforeach()
string(FIND "${_mgl_muted}" "muted_part: ${_line}\nwrote " _at)
check("mgl compile: the locked muted PAD is not named just before the wrote line:\n${_mgl_muted}" _at GREATER_EQUAL 0)
string(REGEX MATCHALL "muted_part: [^\n]*" _all "${_mgl_muted}")
list(LENGTH _all _n)
check("mgl compile: ${_n} muted_part lines instead of 1:\n${_mgl_muted}" _n EQUAL 1)
check("mgl compile plain: a muted_part line with nothing muted:\n${_mgl_plain}" NOT _mgl_plain MATCHES "muted_part:")
file(SHA256 "${WORK}/mgl-muted.mid" _a)
file(SHA256 "${WORK}/mgl-plain.mid" _b)
check("mgl compile: out.mid over the muted base differs from the one over the unmuted base" _a STREQUAL _b)

message("mg4292_muted_part_cli: OK")
