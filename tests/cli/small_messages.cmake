# MG-4264 cli.small_messages: five replies name what is missing (midigenesis and midigenesis_ws, offline, made-up songs).
#  1. tracks that a MIDI header does not count: `chart-import` and `studio album add-track --song`
#  2. a part that a section lists and nobody plays: `song-from-source`
#  3. words of a request without effect: `studio song create`
#  4. the plan file of `mgl fill` is the plan without the fill
#  5. a part that a score lists and has no music for: `score-check` and `validate`
# Each part also runs a good case, which has no such text and no new field.
# Inputs: -DEXE= -DWS= -DWRITER=<mg_core_tests, song_open_check write_left_out> -DWORK= -DROOT=<source folder, for the pages>
cmake_minimum_required(VERSION 3.25)

set_property(GLOBAL PROPERTY failures 0)
function(fail msg)
    message(STATUS "FAIL: ${msg}")
    get_property(_n GLOBAL PROPERTY failures)
    math(EXPR _n "${_n} + 1")
    set_property(GLOBAL PROPERTY failures ${_n})
endfunction()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# Runs a program that must end well; `out` and `err` are what it writes.
macro(run what)
    execute_process(COMMAND ${ARGN} OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc WORKING_DIRECTORY "${WORK}")
    if(NOT rc EQUAL 0)
        fail("${what}: exit ${rc}: ${err}")
    endif()
endmacro()
# The value at this place of the JSON text; empty when it is not there.
function(value var json)
    string(JSON _v ERROR_VARIABLE _e GET "${json}" ${ARGN})
    if(_e)
        set(_v "")
    endif()
    set(${var} "${_v}" PARENT_SCOPE)
endfunction()
function(expect_same actual wanted what)
    if(NOT actual STREQUAL wanted)
        fail("${what}: '${actual}', want '${wanted}'")
    endif()
endfunction()
function(expect_in text part what)
    string(FIND "${text}" "${part}" _at)
    if(_at EQUAL -1)
        fail("${what}: '${text}' has no '${part}'")
    endif()
endfunction()
function(expect_not_in text part what)
    string(FIND "${text}" "${part}" _at)
    if(NOT _at EQUAL -1)
        fail("${what}: '${part}' is there")
    endif()
endfunction()

file(WRITE "${WORK}/song.mgl" "MGL 1
COMPOSITION \"One\"
KEY C_MAJOR
TEMPO 100
METER 4/4
SECTION A 4 BARS { TYPE VERSE; ENERGY 0.5 }
SECTION B 4 BARS { TYPE CHORUS; ENERGY 0.7 }
HARMONY main { C | F | G | C }
TRACK DRUMS { ENGINE drums_four_on_floor; ROLE DRUMS }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }
")
run("the song" "${EXE}" mgl compile song.mgl --seed 1 --out song.mid --project song.mgproj)
run("the project" "${WS}" import "${WORK}/song.mgl" --into "${WORK}/project" --json)

# ---- 1. tracks that the header does not count ----
set(_sentence "the file has 2 more tracks than its header names, not imported: \"KEYS\" (track 3), track 4")
run("a header of two tracks" "${WRITER}" song_open_check write_left_out "${WORK}/two.mid" 2)
run("a header of all tracks" "${WRITER}" song_open_check write_left_out "${WORK}/all.mid" 4)

run("chart-import, two" "${EXE}" chart-import two.mid --out two.mgchart --report two.json)
expect_in("${err}" "warning: chart.import.tracks_left_out: ${_sentence}\n" "chart-import, two")
file(READ "${WORK}/two.json" _report)
string(JSON _count LENGTH "${_report}" losses)
set(_loss "")
if(_count GREATER 0)
    math(EXPR _last "${_count} - 1")
    foreach(_i RANGE ${_last})
        value(_code "${_report}" losses ${_i} code)
        if(_code STREQUAL "chart.import.tracks_left_out")
            value(_loss "${_report}" losses ${_i})
        endif()
    endforeach()
endif()
value(_v "${_loss}" count)
expect_same("${_v}" 2 "chart-import, two: count")
value(_v "${_loss}" left_out 0 name)
expect_same("${_v}" "KEYS" "chart-import, two: the first name")
value(_v "${_loss}" left_out 0 number)
expect_same("${_v}" 3 "chart-import, two: the first number")
value(_v "${_loss}" left_out 1 number)
expect_same("${_v}" 4 "chart-import, two: the second number")
run("chart-import, all" "${EXE}" chart-import all.mid --out all.mgchart --report all.json)
expect_not_in("${err}" "tracks_left_out" "good: chart-import")
file(READ "${WORK}/all.json" _report)
expect_not_in("${_report}" "left_out" "good: chart-import report")

run("the album" "${WS}" studio album create --project "${WORK}/project" --title Two --keys "C major" --json)
run("add-track, two" "${WS}" studio album add-track --project "${WORK}/project" --song "${WORK}/two.mid" --id two --json)
value(_v "${out}" warnings 0)
expect_in("${_v}" "import.tracks_left_out: ${_sentence}" "studio album add-track, two")
run("add-track, all" "${WS}" studio album add-track --project "${WORK}/project" --song "${WORK}/all.mid" --id all --json)
expect_not_in("${out}" "tracks_left_out" "good: studio album add-track")

# ---- 2. a listed part that nobody plays ----
file(WRITE "${WORK}/missing.json" "{\"preset\": \"pop\", \"seed\": 3, \"sections\": [
 {\"label\": \"one\", \"type\": \"verse\", \"bars\": 8, \"energy\": 0.6, \"roles\": [\"drums\", \"bass\", \"piano\", \"strings\", \"strings\"], \"carries_source\": true},
 {\"label\": \"two\", \"type\": \"chorus\", \"bars\": 8, \"energy\": 0.9, \"roles\": [\"piano\", \"lead\"], \"carries_source\": false}]}")
file(WRITE "${WORK}/complete.json" "{\"preset\": \"pop\", \"seed\": 3, \"sections\": [
 {\"label\": \"one\", \"type\": \"verse\", \"bars\": 8, \"energy\": 0.6, \"roles\": [\"drums\", \"bass\", \"piano\"], \"carries_source\": true},
 {\"label\": \"two\", \"type\": \"chorus\", \"bars\": 8, \"energy\": 0.9, \"roles\": [\"drums\", \"bass\", \"piano\", \"lead\"], \"carries_source\": true}]}")
run("song-from-source, missing" "${EXE}" song-from-source song.mgproj --plan missing.json --out missing.mid)
string(REGEX MATCHALL "arrangement[.]role_missing: " _notes "${out}")
list(LENGTH _notes _count)
expect_same("${_count}" 2 "song-from-source: the number of notes")
expect_in("${out}" "note: arrangement.role_missing: section \"one\" lists strings, but no note of it sounds there: neither the source nor the preset pop has this part\n"
          "song-from-source: strings")
expect_in("${out}" "note: arrangement.role_missing: section \"two\" lists piano, but no note of it sounds there: the part comes from the source, and the section does not carry the source\n"
          "song-from-source: piano")
# The keys of the source start in bar 5, so section "one" has none. The drums of "two" are only the fill at its end: they sound.
file(READ "${WORK}/song.mgl" _late)
string(REPLACE "REGISTER C3..C5 }" "REGISTER C3..C5; IN A { MUTE } }" _late "${_late}")
file(WRITE "${WORK}/late.mgl" "${_late}")
run("the song with late keys" "${EXE}" mgl compile late.mgl --seed 1 --out late.mid --project late.mgproj)
file(WRITE "${WORK}/fill.json" "{\"preset\": \"pop\", \"seed\": 3, \"sections\": [
 {\"label\": \"one\", \"type\": \"verse\", \"bars\": 4, \"energy\": 0.6, \"roles\": [\"drums\", \"bass\", \"piano\"], \"carries_source\": true},
 {\"label\": \"two\", \"type\": \"verse\", \"bars\": 8, \"energy\": 0.6, \"roles\": [\"drums\", \"lead\"], \"carries_source\": false},
 {\"label\": \"three\", \"type\": \"chorus\", \"bars\": 8, \"energy\": 0.9, \"roles\": [\"drums\", \"bass\", \"piano\"], \"carries_source\": true, \"transition_in\": \"fill\"}]}")
run("song-from-source, late keys" "${EXE}" song-from-source late.mgproj --plan fill.json --out fill.mid)
string(REGEX MATCHALL "arrangement[.]role_missing: " _notes "${out}")
list(LENGTH _notes _count)
expect_same("${_count}" 1 "song-from-source, late keys: the number of notes")
expect_in("${out}" "note: arrangement.role_missing: section \"one\" lists piano, but no note of it sounds there: the source has no note of it there\n"
          "song-from-source: late keys")
# The lead of this preset is a riser, which only plays before every fourth bar line: a section of three bars has none.
file(WRITE "${WORK}/short.json" "{\"preset\": \"halftime_bass\", \"seed\": 3, \"sections\": [
 {\"label\": \"one\", \"type\": \"verse\", \"bars\": 3, \"energy\": 0.6, \"roles\": [\"drums\", \"bass\", \"lead\"], \"carries_source\": true}]}")
run("song-from-source, short" "${EXE}" song-from-source song.mgproj --plan short.json --out short.mid)
string(REGEX MATCHALL "arrangement[.]role_missing: " _notes "${out}")
list(LENGTH _notes _count)
expect_same("${_count}" 1 "song-from-source, short: the number of notes")
expect_in("${out}" "note: arrangement.role_missing: section \"one\" lists lead, but no note of it sounds there: its engine wrote no note\n"
          "song-from-source: an engine without a note")
run("song-from-source, complete" "${EXE}" song-from-source song.mgproj --plan complete.json --out complete.mid)
expect_not_in("${out}" "role_missing" "good: song-from-source")

# ---- 3. words without effect ----
file(WRITE "${WORK}/unused.json" "{\"schema\": \"mg.composer.brief/1\", \"prompt\": \"A funk song with tuba, violin and drums\"}")
file(WRITE "${WORK}/used.json" "{\"schema\": \"mg.composer.brief/1\", \"prompt\": \"A funk song with drums\"}")
run("song create, unused" "${WS}" studio song create --project "${WORK}/project" --brief "${WORK}/unused.json" --until plan --json)
value(_v "${out}" result unused_words 0)
expect_same("${_v}" "tuba" "song create: the first word")
value(_v "${out}" result unused_words 1)
expect_same("${_v}" "violin" "song create: the second word")
value(_v "${out}" result unused_words 2)
expect_same("${_v}" "" "song create: no third word")
value(_v "${out}" warnings)
expect_in("${_v}" "\"no effect on this song: tuba, violin\"" "song create: the warning")
run("song create, used" "${WS}" studio song create --project "${WORK}/project" --brief "${WORK}/used.json" --until plan --json)
expect_not_in("${out}" "unused_words" "good: song create")
expect_not_in("${out}" "no effect on this song" "good: song create")

# ---- 4. the plan file of a fill ----
set(_fill "${EXE}" mgl fill song.mgl song.mgproj --track DRUMS --before B --seed 3)
run("mgl fill" ${_fill} --out-plan filled.mgl --out-project filled.mgproj)
value(_v "${out}" note)
expect_same("${_v}" "the fill is only in the project file; the plan file is the plan without it, so compiling that plan gives the song without the fill" "mgl fill: note")
file(STRINGS "${WORK}/song.mgl" _before)
file(STRINGS "${WORK}/filled.mgl" _after)
expect_same("${_after}" "${_before}" "mgl fill: the plan file is the old plan")
run("mgl fill, dry run" ${_fill} --dry-run)
value(_v "${out}" note)
expect_same("${_v}" "" "good: mgl fill as a dry run")
# No bass can be written on one note outside the key, so this fill changes no note, and the plan file misses nothing.
file(WRITE "${WORK}/silent.mgl" "MGL 1
COMPOSITION \"Silent\"
KEY G_MAJOR
TEMPO 120
METER 4/4
SECTION A 4 BARS { TYPE VERSE }
SECTION B 4 BARS { TYPE CHORUS }
HARMONY main { G | Em | C | D }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C#2..C#2 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }
")
run("the song with a silent bass" "${EXE}" mgl compile silent.mgl --seed 1 --out silent.mid --project silent.mgproj)
run("mgl fill, no note" "${EXE}" mgl fill silent.mgl silent.mgproj --track BASS --before B --seed 3 --strategy bass_root_fifth
    --out-plan silent2.mgl --out-project silent2.mgproj)
foreach(_field notesAdded notesRemoved notesModified)
    value(_v "${out}" ${_field})
    expect_same("${_v}" 0 "mgl fill, no note: ${_field}")
endforeach()
value(_v "${out}" note)
expect_same("${_v}" "" "good: mgl fill that changes no note")
execute_process(COMMAND "${EXE}" mgl fill OUTPUT_VARIABLE out ERROR_VARIABLE err)
expect_in("${out}${err}" "the fill goes into the project only; the plan file stays the plan without it" "mgl fill: help")

# ---- 5. a listed part without music ----
# A score of two parts, a bar each; the parts in ARGN have music.
function(score name)
    set(_music "")
    foreach(_id ${ARGN})
        string(APPEND _music "<part id=\"${_id}\"><measure number=\"1\"><attributes><divisions>1</divisions><time><beats>4</beats><beat-type>4</beat-type></time></attributes>"
                             "<note><pitch><step>C</step><octave>4</octave></pitch><duration>4</duration><type>whole</type></note></measure></part>\n")
    endforeach()
    file(WRITE "${WORK}/${name}.musicxml" "<?xml version=\"1.0\" encoding=\"UTF-8\"?>
<score-partwise version=\"4.0\">
<part-list><score-part id=\"P1\"><part-name>KEYS</part-name></score-part><score-part id=\"P2\"><part-name>BASS</part-name></score-part></part-list>
${_music}</score-partwise>
")
endfunction()
score(cut P1)
score(whole P1 P2)
set(_sentence "the score lists the part \"BASS\", but the file has no music for it")
run("score-check, cut" "${EXE}" score-check cut.musicxml --json)
value(_v "${out}" not_read 0 kind)
expect_same("${_v}" "part_missing" "score-check: kind")
value(_v "${out}" not_read 0 part_name)
expect_same("${_v}" "BASS" "score-check: name")
value(_v "${out}" not_read 0 detail)
expect_same("${_v}" "${_sentence}" "score-check: detail")
run("validate, cut" "${EXE}" validate cut.musicxml)
expect_in("${err}" "score_not_read: ${_sentence}\n" "validate")
# A part without a name goes by its identifier, a part that is listed twice is told once, and a part of rests has its music.
file(READ "${WORK}/cut.musicxml" _score)
string(REPLACE "<part-name>BASS</part-name></score-part>" "</score-part><score-part id=\"P2\"></score-part><score-part id=\"P3\"><part-name>REST</part-name></score-part>" _score "${_score}")
string(REPLACE "</score-partwise>" "<part id=\"P3\"><measure number=\"1\"><note><rest/><duration>4</duration></note></measure></part>\n</score-partwise>" _score "${_score}")
file(WRITE "${WORK}/odd.musicxml" "${_score}")
run("score-check, odd" "${EXE}" score-check odd.musicxml --json)
string(REGEX MATCHALL "\"part_missing\"" _kinds "${out}")
list(LENGTH _kinds _count)
expect_same("${_count}" 1 "score-check: one entry for a part that is listed twice")
expect_in("${out}" "the score lists the part \\\"P2\\\", but the file has no music for it" "score-check: a part without a name")
# A part that is there but has no bar is named like one that is not there.
file(READ "${WORK}/cut.musicxml" _score)
string(REPLACE "</score-partwise>" "<part id=\"P2\"/>\n</score-partwise>" _score "${_score}")
file(WRITE "${WORK}/hollow.musicxml" "${_score}")
run("score-check, hollow" "${EXE}" score-check hollow.musicxml --json)
value(_v "${out}" not_read 0 detail)
expect_same("${_v}" "${_sentence}" "score-check: a part without a bar")
run("score-check, whole" "${EXE}" score-check whole.musicxml --json)
expect_not_in("${out}" "part_missing" "good: score-check")
run("validate, whole" "${EXE}" validate whole.musicxml)
expect_not_in("${err}" "score_not_read" "good: validate")

# ---- 6. the command pages name the five messages (FR-009) ----
file(READ "${ROOT}/docs/cli/README.md" _page)
foreach(_name "`chart.import.tracks_left_out`" "`import.tracks_left_out`" "`note: arrangement.role_missing: " "`unused_words`"
              "`part_missing`" "a part that the score lists and has no music for")
    expect_in("${_page}" "${_name}" "docs/cli/README.md")
endforeach()
file(READ "${ROOT}/docs/mgl/README.md" _page)
expect_in("${_page}" "the fill goes into the project only; the plan file stays the plan without it" "docs/mgl/README.md")

get_property(_failures GLOBAL PROPERTY failures)
if(_failures GREATER 0)
    message(FATAL_ERROR "small_messages: ${_failures} failure(s)")
endif()
message(STATUS "small_messages: OK")
