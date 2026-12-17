# MG-3672: midigenesis factory rebuild and factory decision. A first build from a recorded chart, an unchanged rebuild,
# a rebuild after a recorded chart edit, refusals (unknown builder, unrecorded MIDI change) with nothing written, and a
# run decision log that checks clean and fails when edited. Synthetic chart and record only.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
function(run expected)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    if(NOT status STREQUAL "${expected}")
        message(FATAL_ERROR "Expected exit ${expected}, got ${status} for ${ARGN}: ${err}${reply}")
    endif()
    set(out "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()

set(h64 "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")
file(WRITE "${DIR}/header.json" "{\"schema\":\"mg.factory.song/1\",\"run_id\":\"run-cli\",\"cell\":1,\"purpose\":\"dev\",\"mock\":false,
\"build\":{\"version\":\"0.0.0-test\",\"commit\":\"0000000\"},\"brief\":{\"sha256\":\"${h64}\",\"seed\":\"7\"},
\"prompt\":{\"schema\":\"mg.factory.prompt/1\",\"sha256\":\"${h64}\"},
\"arm\":{\"label\":\"t\",\"route\":\"api\",\"model\":\"test-model\",\"effort\":\"default\",\"tools\":\"none\"},
\"api\":{\"model_id\":\"test-model\",\"key_label\":\"key-test\"},\"consent\":\"consent-cli\"}")
set(song "${DIR}/song")
run(0 factory record init "${song}" --header "${DIR}/header.json")
file(WRITE "${song}/chart.txt" "CHART 3
SONG \"Test Groove\"
TEMPO 98
METRE 4/4
SWING 55
KEY D E F G A B C
PAT low BASS
G X..x ..x. X... x.x. : D2
PAT drums KIT
kick  X... ..X. X... ....
snare .... X... .... X...
SECTION \"Groove\" bars=4
CHORDS 1-4 Dm7
1-4 low, drums
END OF SONG
")
set(who --author-kind person --author tester)
run(0 factory record event "${song}" --kind hand_edit ${who} --reason "first chart" --file chart.txt)
run(0 factory record show "${song}")
set(rb factory rebuild "${song}" --chart chart.txt --midi out/song.mid --dialect funk ${who})

run(5 ${rb} --builder mgchart-timing/0 --reason "wrong builder")
if(NOT err MATCHES "\\[factory.rebuild_builder\\]" OR EXISTS "${song}/out/song.mid")
    message(FATAL_ERROR "builder: ${err}")
endif()
run(0 ${rb} --builder mgchart-timing/1 --reason "first build")
if(NOT out MATCHES "rebuild: out/song.mid changed [0-9a-f]+ event 2")
    message(FATAL_ERROR "first build: ${out}")
endif()
file(SHA256 "${song}/out/song.mid" first)
run(0 ${rb} --builder mgchart-timing/1 --reason "second pass")
if(NOT out MATCHES "unchanged ${first} event 3")
    message(FATAL_ERROR "unchanged: ${out}")
endif()
run(0 factory record check "${song}")

file(WRITE "${song}/out/song.mid" "MThd hand change")
run(5 ${rb} --builder mgchart-timing/1 --reason "over a hand change")
file(READ "${song}/out/song.mid" kept)
if(NOT err MATCHES "\\[factory.record_mismatch\\]" OR NOT kept STREQUAL "MThd hand change")
    message(FATAL_ERROR "mismatch: ${err}")
endif()

# Run decisions.
set(rd "${DIR}/run")
run(0 factory decision add "${rd}" --rule likeness.threshold --value 0.90 ${who} --reason "guard set" --ref "decision 121")
run(0 factory decision add "${rd}" --rule likeness.exempt --value 003+017 ${who} --reason "pair allowed")
run(0 factory decision check "${rd}")
if(NOT out MATCHES "check: 2 decisions, 0 problems")
    message(FATAL_ERROR "decisions: ${out}")
endif()
run(0 factory decision show "${rd}")
if(NOT out MATCHES "1 likeness.threshold = \"0.90\" by tester: guard set")
    message(FATAL_ERROR "show: ${out}")
endif()
file(READ "${rd}/decisions.jsonl" log)
string(REPLACE "003+017" "003+018" log "${log}")
file(WRITE "${rd}/decisions.jsonl" "${log}")
run(5 factory decision check "${rd}")
if(NOT out MATCHES "record factory.record_chain")
    message(FATAL_ERROR "edited decision: ${out}")
endif()
message("cli.factory_rebuild: OK")
