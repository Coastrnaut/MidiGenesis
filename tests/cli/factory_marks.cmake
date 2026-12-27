cmake_minimum_required(VERSION 3.25)
# MG-4188 on the user's way, made-up charts (tests/fixtures/factory_marks) in mock song folders of a planted run; nothing is
# sent, no route is started.
#   1. `factory post`: a song with marks that have no effect prints one "note <code>: <count> <unit> on line(s) L" line
#      per code, post.json holds the entries, and the exit code and state are those of its twin without the marks;
#      a song without such a remark prints no remark line and its post.json has no remarks list.
#   2. `factory rebuild`: prints "note <code>: ..." per entry (a note, never a warning) and records them in the rebuild event.
#   3. `factory status --run`: one "marks with no effect:" line per song and code and one total per code; a rebuild from
#      a chart without the marks clears the song's lines; a run whose songs have none prints no such line and its --json
#      has no ignored_marks.
# Planted (PLANT=1): the expectations are checked against the twins without the marks, and every one must miss.
if(NOT EXE OR NOT DIR OR NOT FIXTURES)
    message(FATAL_ERROR "EXE, DIR and FIXTURES are required")
endif()
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
set(missed 0)
set(expected 0)
function(run)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    set(status "${status}" PARENT_SCOPE)
    set(out "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()
# The patterns write [.] and [(] instead of backslashes: a macro argument loses its backslashes (policy CMP0219 OLD).
macro(expect text)
    math(EXPR expected "${expected} + 1")
    if(NOT (${ARGN}))
        if(PLANT)
            math(EXPR missed "${missed} + 1")
        else()
            message(FATAL_ERROR "${text}")
        endif()
    endif()
endmacro()
macro(must text)  # holds in both runs (set-up and the planted twins alike)
    if(NOT (${ARGN}))
        message(FATAL_ERROR "${text}")
    endif()
endmacro()

# The twins: the same charts without the marks (the short mark taken out; an @ on the later line).
file(READ "${FIXTURES}/factory_marks/short.mgchart" short)
string(REPLACE "'" "" shortTwin "${short}")
file(READ "${FIXTURES}/factory_marks/two.mgchart" two)
string(REPLACE "'" "" twoTwin "${two}")
string(REPLACE "M G4 8 C5 8" "M @60 G4 8 C5 8" twoTwin "${twoTwin}")
file(MAKE_DIRECTORY "${DIR}/charts")
if(PLANT)
    file(WRITE "${DIR}/charts/short.mgchart" "${shortTwin}")
    file(WRITE "${DIR}/charts/two.mgchart" "${twoTwin}")
else()
    file(WRITE "${DIR}/charts/short.mgchart" "${short}")
    file(WRITE "${DIR}/charts/two.mgchart" "${two}")
endif()
file(WRITE "${DIR}/charts/twin.mgchart" "${shortTwin}")
configure_file("${FIXTURES}/factory_marks/plain1.mgchart" "${DIR}/charts/plain.mgchart" COPYONLY)

set(run "${DIR}/run")
file(MAKE_DIRECTORY "${run}")
file(WRITE "${run}/run.json" "{\"arm\":{\"route\":\"mock\",\"model\":\"m\"},\"pilot\":0,\"cells\":[{\"number\":1,\"title\":\"one\"}]}")
file(WRITE "${run}/status.json" "{\"state\":\"done\"}")
set(h64 "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")
file(WRITE "${DIR}/header.json" "{\"schema\":\"mg.factory.song/1\",\"run_id\":\"run-marks\",\"cell\":1,\"purpose\":\"dev\",\"mock\":true,
\"build\":{\"version\":\"0.0.0-test\",\"commit\":\"0000000\"},\"brief\":{\"sha256\":\"${h64}\",\"seed\":\"7\",\"title\":\"Made-up\"},
\"prompt\":{\"schema\":\"mg.factory.prompt/1\",\"sha256\":\"${h64}\"},
\"arm\":{\"label\":\"api dev\",\"route\":\"api\",\"model\":\"test-model\",\"effort\":\"default\",\"tools\":\"none\"},
\"api\":{\"model_id\":\"test-model\",\"key_label\":\"dev\"},\"consent\":\"consent-dev\"}")

# 1. factory post
foreach(pair "001 short" "002 two" "003 plain" "004 twin")
    string(REPLACE " " ";" pair "${pair}")
    list(GET pair 0 song)
    list(GET pair 1 chart)
    run(factory record init "${run}/songs/${song}" --header "${DIR}/header.json")
    must("record init ${song}: ${status} ${err}" status EQUAL 0)
    run(factory post "${DIR}/charts/${chart}.mgchart" --dialect funk --song "${run}/songs/${song}" --number ${song})
    must("post ${song}: ${status} ${out}${err}" status MATCHES "^(0|5)$")
    set(status_${song} "${status}")
    set(posted_${song} "${out}")
endforeach()
expect("post 001 prints the remark: ${posted_001}" posted_001 MATCHES "\nnote chart[.]mark[.]short_ignored: 4 notes on line[(]s[)] 7\n")
expect("post 002 prints both: ${posted_002}" posted_002 MATCHES "note chart[.]mark[.]short_ignored: 4 notes on line[(]s[)] 7\nnote chart[.]velocity[.]not_carried: 2 notes on line[(]s[)] 10\n")
must("a song without such a remark prints none: ${posted_003}" NOT posted_003 MATCHES "(note|remark) chart[.](mark|velocity|control)")
# AC-2: the same exit code and first line (state and reasons) as the twin without the marks
string(REGEX REPLACE "\n.*" "" first_001 "${posted_001}")
string(REGEX REPLACE "\n.*" "" first_004 "${posted_004}")
string(REPLACE " 001 " " X " first_001 "${first_001}")
string(REPLACE " 004 " " X " first_004 "${first_004}")
must("the remark changes nothing: ${first_001} / ${first_004}" first_001 STREQUAL first_004 AND status_001 STREQUAL status_004)
file(READ "${run}/songs/001/attempt-1/post.json" post)
string(JSON n ERROR_VARIABLE noRemarks LENGTH "${post}" remarks)
if(noRemarks)
    set(n 0)
endif()
expect("post.json of 001 holds the entry: ${post}" n EQUAL 1)
if(n EQUAL 1)
    string(JSON code GET "${post}" remarks 0 code)
    string(JSON count GET "${post}" remarks 0 count)
    string(JSON unit GET "${post}" remarks 0 unit)
    string(JSON line GET "${post}" remarks 0 lines 0)
    expect("the entry: ${post}" code STREQUAL "chart.mark.short_ignored" AND count EQUAL 4 AND unit STREQUAL "notes" AND line EQUAL 7)
endif()
# AC-3: a song without such a remark has no remarks list in post.json and none in its scores event
file(READ "${run}/songs/003/attempt-1/post.json" plainPost)
file(READ "${run}/songs/003/events.jsonl" plainEvents)
must("no remarks for the plain song: ${plainPost}" NOT plainPost MATCHES "\"remarks\"" AND NOT plainEvents MATCHES "\"remarks\"")

# 2. factory rebuild
set(rebuild --dialect funk --builder mgchart-timing/1 --author-kind person --author dev --reason "made-up song")
run(factory rebuild "${run}/songs/001" --chart attempt-1/chart.mgchart --midi again.mid ${rebuild})
must("rebuild 001: ${status} ${err}" status EQUAL 0)
expect("rebuild names the mark: ${err}" err MATCHES "note chart[.]mark[.]short_ignored: 4 notes on line[(]s[)] 7")
file(READ "${run}/songs/001/events.jsonl" events)
expect("the rebuild event records it: ${events}" events MATCHES "chart[.]mark[.]short_ignored: 4 notes on line[(]s[)] 7[^\n]*\"kind\":\"rebuild\"")  # keys sorted: data before kind
run(factory rebuild "${run}/songs/003" --chart attempt-1/chart.mgchart --midi again.mid ${rebuild})
must("rebuild 003: ${status} ${err}" status EQUAL 0 AND NOT err MATCHES "(note|warning) chart[.](mark|velocity|control)")

# 3. factory status
run(factory status --run "${run}")
must("status: ${status} ${err}" status EQUAL 0)
expect("status names song 002's marks: ${out}" out MATCHES "marks with no effect: songs/002  Made-up  chart[.]velocity[.]not_carried: 2 notes on line[(]s[)] 10\n")
expect("status gives the run total: ${out}" out MATCHES "marks with no effect in this run: chart[.]mark[.]short_ignored: 8 notes in 2 song[(]s[)]\n")
run(factory status --run "${run}" --json)
must("status --json: ${status}" status EQUAL 0)
string(JSON totals ERROR_VARIABLE noMarks LENGTH "${out}" ignored_marks totals)
expect("status --json lists the totals: ${out}" NOT noMarks AND totals EQUAL 2)

# A rebuild from the twin without the marks clears the song's entries (reader V 4188-6): status names none for 002.
file(WRITE "${run}/songs/002/attempt-1/twin.mgchart" "${twoTwin}")
# A chart that no event names is refused; recorded as a person's edit it is a chart of the song.
run(factory rebuild "${run}/songs/002" --chart attempt-1/twin.mgchart --midi twin.mid ${rebuild})
must("an unrecorded chart is not rebuilt: ${status} ${err}" NOT status EQUAL 0 AND err MATCHES "not a recorded file of this song")
run(factory record event "${run}/songs/002" --kind hand_edit --author-kind person --author dev --reason "the marks taken out" --file attempt-1/twin.mgchart)
must("record the twin: ${status} ${err}" status EQUAL 0)
run(factory rebuild "${run}/songs/002" --chart attempt-1/twin.mgchart --midi twin.mid ${rebuild})
must("rebuild 002 from its twin: ${status} ${err}" status EQUAL 0)
run(factory status --run "${run}")
must("status after the rebuild: ${status} ${err}" status EQUAL 0 AND NOT out MATCHES "marks with no effect: songs/002 ")

# A run whose songs have no such remark: the status prints no such line and its JSON has no ignored_marks.
set(quiet "${DIR}/quiet")
file(MAKE_DIRECTORY "${quiet}")
file(COPY "${run}/run.json" "${run}/status.json" DESTINATION "${quiet}")
run(factory record init "${quiet}/songs/001" --header "${DIR}/header.json")
run(factory post "${DIR}/charts/plain.mgchart" --dialect funk --song "${quiet}/songs/001" --number 001)
run(factory status --run "${quiet}" --json)
must("a quiet run has no ignored_marks: ${out}" NOT out MATCHES "ignored_marks")

if(PLANT)
    if(expected LESS 8 OR NOT missed EQUAL expected)
        message(FATAL_ERROR "planted: only ${missed} of ${expected} expectations missed on the twins without the marks")
    endif()
    message(STATUS "cli.factory_marks planted: all ${expected} expectations missed on the twins: OK")
    return()
endif()
message(STATUS "cli.factory_marks: post, rebuild and status name the marks with no effect: OK")
