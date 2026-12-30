# MG-3555: midi-export --clips writes the sections of a song as clips, one MIDI file per track; nothing changes without it.
# cmake -DCLI=<midigenesis> -DORACLE=<mg_oracle_smf> -DWORK=<dir> -P midi_export_clips.cmake
cmake_minimum_required(VERSION 3.25)
set(PS_TEST midi_export_clips)
include("${CMAKE_CURRENT_LIST_DIR}/production_song.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
# Four bars of 1920 ticks: intro, chorus, chorus, outro. The bass plays in bars 1 and 3 only; the muted pad in bar 2 only.
ps_track(_lead 10 Lead lead 0 80 false
         "[1,0,960,60,90,0,false,\"\"],[2,1920,960,62,90,0,false,\"\"],[3,3840,960,64,90,0,false,\"\"],[4,5760,960,65,90,0,false,\"\"]" "")
ps_track(_bass 11 Bass bass 1 33 false "[5,0,960,36,90,0,false,\"\"],[6,3840,960,38,90,0,false,\"\"]" "")
ps_track(_pad 12 Pad pad 2 89 true "[7,1920,960,48,70,0,false,\"\"]" "")
ps_project("${WORK}/song.mgproj" 4 "" "${_lead},${_bass},${_pad}")
# Replace the one section of the helper by four, and seal the file again.
file(STRINGS "${WORK}/song.mgproj" _lines)
list(GET _lines 1 _body)
set(_sec "{\"bars\":1,\"energy\":0.5,\"label\":\"@L@\",\"locked\":false,\"startBar\":@B@,\"tension\":0.5,\"type\":\"custom\"}")
set(_all "")
foreach(_pair "intro;0" "chorus;1" "chorus;2" "outro;3")
    list(GET _pair 0 _l)
    list(GET _pair 1 _b)
    string(REPLACE "@L@" "${_l}" _one "${_sec}")
    string(REPLACE "@B@" "${_b}" _one "${_one}")
    list(APPEND _all "${_one}")
endforeach()
list(JOIN _all "," _all)
string(REGEX REPLACE "\"sections\":\\[[^]]*\\]" "\"sections\":[${_all}]" _body "${_body}")
string(SHA256 _sha "${_body}")
# file(WRITE) writes CRLF on Windows, which breaks the body hash; file(CONFIGURE) keeps LF and adds the final newline.
set(_ps_text "{\"contentSha256\":\"${_sha}\",\"format\":\"midigenesis.project\",\"formatVersion\":1}\n${_body}")
file(CONFIGURE OUTPUT "${WORK}/song.mgproj" CONTENT "@_ps_text@" @ONLY NEWLINE_STYLE UNIX)
file(SHA256 "${WORK}/song.mgproj" _before)

macro(run dir)
    execute_process(COMMAND "${CLI}" midi-export "${WORK}/song.mgproj" --dir "${WORK}/${dir}" --name song ${ARGN}
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
endmacro()

# Without the option: the same files as a second export, no clips folder, no clips word.
run(plain)
ps_check("plain: exit ${_rc}: ${_err}" _rc EQUAL 0)
ps_check("plain: the result line names clips: ${_out}" NOT _out MATCHES "clips=")
ps_check("plain: a clips folder" NOT EXISTS "${WORK}/plain/song/clips")
# The bytes of the plain song.mid, recorded once: an export without --clips (MG-3555 FR-011) and without --preview (MG-1431
# FR-006) stays as it is. A new hash needs the reason beside it. The .mid holds whole numbers only, so it is the same on every platform.
file(SHA256 "${WORK}/plain/song/song.mid" _plain)
ps_check("plain: the bytes of song.mid changed: ${_plain}" _plain STREQUAL "828f75112581b280cd4b744630083fac3a24b8e46064a3778abcfa974d8b0640")

# All sections.
run(all --clips all)
ps_check("all: exit ${_rc}: ${_err}" _rc EQUAL 0 AND _out MATCHES " clips=4\n")
file(GLOB _folders RELATIVE "${WORK}/all/song/clips" "${WORK}/all/song/clips/*")
list(SORT _folders)
set(_want_folders "chorus;chorus 2;intro;outro")  # by name: ps_check passes its condition as a list, which splits list values
ps_check("all: folders ${_folders}" _folders STREQUAL _want_folders)
foreach(_f song.mid stems/01-Lead.mid stems/02-Bass.mid stems/03-Pad.mid)
    file(SHA256 "${WORK}/plain/song/${_f}" _a)
    file(SHA256 "${WORK}/all/song/${_f}" _b)
    ps_check("all: ${_f} changed with clips" _a STREQUAL _b)
endforeach()
# Each clip is one bar long, as its section; the bass has no file in the first chorus, the muted pad one in the first chorus.
foreach(_clip intro chorus "chorus 2" outro)
    ps_events(_ev "${ORACLE}" "${WORK}/all/song/clips/${_clip}/01-Lead.mid")
    set(_end "${_ev}")
    list(FILTER _end INCLUDE REGEX "kind=meta type=47")
    ps_check("${_clip}: no end of track: ${_ev}" _end)
    list(GET _end -1 _last)
    ps_check("${_clip}: the clip is not one bar long: ${_last}" _last MATCHES "tick=1920( |$)")
endforeach()
ps_check("the bass has a file in the first chorus" NOT EXISTS "${WORK}/all/song/clips/chorus/02-Bass.mid")
ps_check("the bass has no file in the second chorus" EXISTS "${WORK}/all/song/clips/chorus 2/02-Bass.mid")
ps_check("the bass has no file in the intro" EXISTS "${WORK}/all/song/clips/intro/02-Bass.mid")
ps_check("the pad has no file in the first chorus" EXISTS "${WORK}/all/song/clips/chorus/03-Pad.mid")
file(READ "${WORK}/all/song/stems.json" _stems)
string(JSON _n LENGTH "${_stems}" clips)
string(JSON _name GET "${_stems}" clips 2 name)
string(JSON _empty GET "${_stems}" clips 1 empty)
ps_check("stems.json: ${_n} clips, the third ${_name}, empty in the first chorus ${_empty}" _n EQUAL 4 AND _name STREQUAL "chorus 2" AND _empty MATCHES "2")

# A list: the second chorus by its numbered name, and a range.
run(list --clips "chorus 2, hook=3-4")
ps_check("list: exit ${_rc}: ${_err}" _rc EQUAL 0 AND _out MATCHES " clips=2\n")
file(GLOB _folders RELATIVE "${WORK}/list/song/clips" "${WORK}/list/song/clips/*")
list(SORT _folders)
set(_want_folders "chorus 2;hook")
ps_check("list: folders ${_folders}" _folders STREQUAL _want_folders)
file(SHA256 "${WORK}/all/song/clips/chorus 2/01-Lead.mid" _a)
file(SHA256 "${WORK}/list/song/clips/chorus 2/01-Lead.mid" _b)
ps_check("the second chorus differs between all and the list" _a STREQUAL _b)

# Muted tracks left out: no pad file in any clip.
run(muted --clips all --exclude-muted)
ps_check("muted: exit ${_rc}: ${_err}" _rc EQUAL 0 AND NOT EXISTS "${WORK}/muted/song/clips/chorus/03-Pad.mid")

# Preview: one line per clip, nothing written.
execute_process(COMMAND "${CLI}" midi-export "${WORK}/song.mgproj" --preview --clips "chorus 2,hook=3-4"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
ps_check("preview: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0 AND _out MATCHES "clip \"chorus 2\" bars=3-3 files=2 folder=clips/chorus 2\n"
         AND _out MATCHES "clip \"hook\" bars=3-4 files=2 folder=clips/hook\n")

# Refusals: nothing written, the right exit and code.
foreach(_case "bridge;5;production.clip_range;the sections are: intro, chorus, chorus 2, outro" "hook=4-2;5;production.clip_range;comes before"
              "late=3-9;5;production.clip_range;last bar" "chorus,chorus;5;production.clip_range;duplicate" "chorus,,outro;2;production.clip_text;empty")
    list(GET _case 0 _text)
    list(GET _case 1 _want)
    list(GET _case 2 _code)
    list(GET _case 3 _says)
    run(refused --clips "${_text}")
    ps_check("${_text}: exit ${_rc}, wanted ${_want}: ${_err}" _rc EQUAL _want)
    string(FIND "${_err}" "${_code}" _at1)
    string(FIND "${_err}" "${_says}" _at2)
    ps_check("${_text}: the message lacks ${_code} or '${_says}': ${_err}" _at1 GREATER -1 AND _at2 GREATER -1)
    ps_check("${_text}: something was written" NOT EXISTS "${WORK}/refused")
    execute_process(COMMAND "${CLI}" midi-export "${WORK}/song.mgproj" --preview --clips "${_text}" RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_QUIET)
    ps_check("${_text}: preview exit ${_rc}, wanted ${_want}" _rc EQUAL _want)
endforeach()
run(refused --clips "")
ps_check("empty --clips: exit ${_rc}" _rc EQUAL 2 AND NOT EXISTS "${WORK}/refused")

file(SHA256 "${WORK}/song.mgproj" _after)
ps_check("the song file changed" _before STREQUAL _after)
message("midi_export_clips: OK")
