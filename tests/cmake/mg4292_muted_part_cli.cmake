# MG-4292: the commands that write an existing song as MIDI name each muted part; the files do not change.
# cmake -DWS=<midigenesis_ws> -DCLI=<midigenesis> -DWORK=<dir> -P mg4292_muted_part_cli.cmake
# The projects are written here by hand: LEAD (2 notes), PAD (muted, 1 note), BASS (2 notes).
#   ws        `midigenesis_ws import` then `export --out ws.mid` prints the line of
#             specs/4292-mg-4292-muted-part-named-everywhere/contracts/muted-parts.md (no option hint) before its
#             "exported version" line; `--json` has `muted_parts` with the same text; the song with nothing muted prints
#             no line and has no field; ws.mid equals the one of the song with nothing muted.
#   mgl       `mgl compile plan.mgl --base muted.mgproj --out out.mid` keeps the locked, muted PAD as it is and prints the
#             same line (no option hint) before its "wrote" line; over plain.mgproj no line, and out.mid is byte for byte
#             the one compiled over plain.mgproj.
#   song      `midigenesis shape`, `beat-feel`, `kick-lock` (text and --json), `harmonize`, `restyle`, `pipeline --project
#             --out`, `song-from-source` and `av` over a song of 8 bars with DRUMS as well: the same line just before the
#             summary line (kick-lock --json: in `muted_parts`); with nothing muted no line and no field; the .mid file
#             equals the one of the song with nothing muted; written as .mgproj, which keeps the mute, no line.
# Planted faults "silent": C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-commands-silent.patch (ws part),
# planted-4292-mgl-silent.patch (mgl part) and planted-4292-song-commands-silent.patch (song part).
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

# ---- song: the commands of midigenesis that change an existing song and write it as MIDI ----
function(write_song path muted)
    track(_lead 10 "LEAD" "lead" 0 false false "[1,0,480,60,90,0,false,\"\"],[2,480,480,62,90,0,false,\"\"]")
    track(_pad 11 "PAD" "pad" 1 ${muted} false "[3,0,3840,48,80,0,false,\"\"]")
    track(_bass 12 "BASS" "bass" 2 false false "[4,0,960,36,100,0,false,\"\"],[5,960,960,38,100,0,false,\"\"]")
    track(_drums 13 "DRUMS" "drums" 9 false false "[6,0,120,36,100,0,false,\"\"],[7,970,120,36,100,0,false,\"\"]")
    set(_chord "{\"bass\":0,\"duration\":15360,\"locked\":false,\"pitchClasses\":[0,4,7],\"roman\":\"I\",\"root\":0,\"start\":0,\"symbol\":\"C\"}")
    set(_body "{\"chords\":[${_chord}],\"key\":{\"scale\":\"major\",\"tonic\":0},\"keyChanges\":[],\"metadata\":{},\"motifs\":[],\"nextId\":20,\"schema\":\"midigenesis.composition\",\"schemaVersion\":1,\"sections\":[{\"bars\":8,\"energy\":0.5,\"label\":\"A\",\"locked\":false,\"startBar\":0,\"tension\":0.5,\"type\":\"a\"}],\"seed\":1,\"time\":{\"meters\":[{\"bar\":0,\"denominator\":4,\"numerator\":4}],\"ppq\":480,\"tempos\":[{\"microsPerQuarter\":500000,\"tick\":0}]},\"title\":\"Muted song\",\"tracks\":[${_lead},${_pad},${_bass},${_drums}]}")
    string(SHA256 _sha "${_body}")
    set(_ps_text "{\"contentSha256\":\"${_sha}\",\"format\":\"midigenesis.project\",\"formatVersion\":1}\n${_body}")
    file(CONFIGURE OUTPUT "${path}" CONTENT "@_ps_text@" @ONLY NEWLINE_STYLE UNIX)
endfunction()
write_song("${WORK}/song-muted.mgproj" true)
write_song("${WORK}/song-plain.mgproj" false)
file(WRITE "${WORK}/pipeline.json" "{\"schema\":\"midigenesis.pipeline\",\"version\":1,\"seed\":7,\"startBar\":0,\"bars\":2,\"stages\":[{\"id\":\"l\",\"op\":\"generate\",\"strategy\":\"contour_arch\",\"role\":\"lead\",\"low\":60,\"high\":84}],\"outputs\":[{\"layer\":\"l\",\"role\":\"lead\"}]}")
file(WRITE "${WORK}/sections.json" "{\"preset\":\"pop\",\"seed\":3,\"sections\":[{\"label\":\"verse\",\"type\":\"verse\",\"bars\":8,\"energy\":0.6,\"roles\":[\"lead\",\"pad\",\"bass\",\"drums\"],\"carries_source\":true}]}")

# song_command(<name> <start of the summary line> <arguments, SONG and OUT standing for the files>...)
function(song_command name summary)
    foreach(_side IN ITEMS muted plain)
        set(_args "")
        foreach(_a IN LISTS ARGN)
            string(REPLACE "SONG" "${WORK}/song-${_side}.mgproj" _a "${_a}")
            string(REPLACE "OUT" "${WORK}/${name}-${_side}" _a "${_a}")
            list(APPEND _args "${_a}")
        endforeach()
        execute_process(COMMAND "${CLI}" ${_args} RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
        check("${name} ${_side}: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
        set(_out_${_side} "${_out}")
        # `av` writes a folder with composition.mid in it, every other command the file itself.
        file(GLOB_RECURSE _mid "${WORK}/${name}-${_side}/*.mid" "${WORK}/${name}-${_side}.mid")
        list(LENGTH _mid _n)
        check("${name} ${_side}: ${_n} MIDI files instead of 1" _n EQUAL 1)
        file(SHA256 "${_mid}" _sha_${_side})
    endforeach()
    check("${name}: the .mid of the muted song differs from the one of the song with nothing muted" _sha_muted STREQUAL _sha_plain)
    check("${name}: the song with nothing muted names a muted part:\n${_out_plain}" NOT _out_plain MATCHES "muted_part[:s]")
    if(summary STREQUAL "json")
        string(JSON _n ERROR_VARIABLE _jerr LENGTH "${_out_muted}" muted_parts)
        check("${name}: no muted_parts array with one line, or loose text beside the JSON (${_jerr}):\n${_out_muted}" NOT _jerr AND _n EQUAL 1)
        string(JSON _first ERROR_VARIABLE _jerr GET "${_out_muted}" muted_parts 0)
        check("${name}: muted_parts[0] is '${_first}'" "${_first}" STREQUAL "${_line}")
        return()
    endif()
    string(FIND "${_out_muted}" "muted_part: ${_line}\n${summary}" _at)
    check("${name}: the muted part is not named just before the summary line:\n${_out_muted}" _at GREATER_EQUAL 0)
    string(REGEX MATCHALL "muted_part: [^\n]*" _all "${_out_muted}")
    list(LENGTH _all _n)
    check("${name}: ${_n} muted_part lines instead of 1:\n${_out_muted}" _n EQUAL 1)
endfunction()
song_command(shape "shaped track=" shape SONG --track LEAD --strategy ex_accent_shaping --seed 3 --out OUT.mid)
song_command(beat-feel "beat_feel track=" beat-feel SONG --track LEAD --delay-beats 1 --delay-ms 30 --out OUT.mid)
song_command(kick-lock "kick_lock bass=" kick-lock SONG --bass BASS --drums DRUMS --window 30 --out OUT.mid)
song_command(kick-lock-json json kick-lock SONG --bass BASS --drums DRUMS --window 30 --json --out OUT.mid)
song_command(harmonize "harmonize melody=" harmonize SONG --melody LEAD --out OUT.mid)
song_command(restyle "restyle track=" restyle SONG --track LEAD --bars 1-1 --seed 2 --octave 0 --out OUT.mid)
song_command(pipeline "wrote " pipeline "${WORK}/pipeline.json" --project SONG --out OUT.mid)
song_command(song-from-source "" song-from-source SONG --plan "${WORK}/sections.json" --out OUT.mid)
song_command(av "av " av SONG --dir OUT --name muted)
# A project keeps the mute flag, so nothing plays there that is silent in the song.
execute_process(COMMAND "${CLI}" beat-feel "${WORK}/song-muted.mgproj" --track LEAD --delay-beats 1 --delay-ms 30 --out "${WORK}/feel.mgproj"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
check("beat-feel to a project: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
check("beat-feel to a project: a muted_part line, though the project keeps the mute:\n${_out}" NOT _out MATCHES "muted_part")

message("mg4292_muted_part_cli: OK")
