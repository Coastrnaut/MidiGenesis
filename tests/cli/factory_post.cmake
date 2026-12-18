# MG-3657: `midigenesis factory post|state` on MG-3659 song records (factory record init), the funk-002 dev fixture and
# planted replies: the MIDI equals midi-export's bytes, every input and output is named by sha256, credit is none, attempts
# are never overwritten, the post-step's step/repair/state events go into the record, a repair without an owner order is
# held, likeness against a catalogue, accept binding missing/mismatch/strict, override events (record events), and a
# hand-changed file or a broken event chain refused through the record check.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
function(run expected)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    if(NOT status STREQUAL "${expected}")
        message(FATAL_ERROR "factory ${ARGN}: expected ${expected}, got ${status}\n${reply}\n${err}")
    endif()
    set(out "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()
function(expect cond_text)
    if(NOT (${ARGN}))
        message(FATAL_ERROR "${cond_text}")
    endif()
endfunction()
# An MG-3659 record for a song folder (dev purpose, mock) before the first post.
set(h64 "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")
file(WRITE "${DIR}/header.json" "{\"schema\":\"mg.factory.song/1\",\"run_id\":\"run-post\",\"cell\":1,\"purpose\":\"dev\",\"mock\":true,
\"build\":{\"version\":\"0.0.0-test\",\"commit\":\"0000000\"},\"brief\":{\"sha256\":\"${h64}\",\"seed\":\"7\"},
\"prompt\":{\"schema\":\"mg.factory.prompt/1\",\"sha256\":\"${h64}\"},
\"arm\":{\"label\":\"api dev\",\"route\":\"api\",\"model\":\"test-model\",\"effort\":\"default\",\"tools\":\"none\"},
\"api\":{\"model_id\":\"test-model\",\"key_label\":\"dev\"},\"consent\":\"consent-dev\"}")
function(init song)
    run(0 factory record init "${song}" --header "${DIR}/header.json")
endfunction()
# An override (a record event) of RULE for ATTEMPT by person:dev.
function(override song attempt rule why)
    file(WRITE "${DIR}/override.json" "{\"rule\":\"${rule}\",\"attempt\":${attempt}}")
    run(0 factory record event "${song}" --kind override --author-kind person --author dev --reason "${why}" --data "${DIR}/override.json")
endfunction()

# 1. The first reply (the dev chart wrapped in BEGIN/END CHART with talk around it) becomes attempt 1.
file(READ "${FIXTURE}" chart)
file(WRITE "${DIR}/reply.txt" "Here is the song.\nBEGIN CHART\n${chart}\nEND CHART\nThanks.\n")
file(WRITE "${DIR}/brief.txt" "dev brief\n")
set(A "${DIR}/song-a/002")
run(5 factory post "${DIR}/reply.txt" --dialect funk --song "${A}")
expect("no record: ${err}" err MATCHES "factory.record_missing")
init("${A}")
execute_process(COMMAND "${EXE}" factory post "${DIR}/reply.txt" --dialect funk --song "${A}" --pin "brief=${DIR}/brief.txt" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE post ERROR_VARIABLE err)
if(NOT rc MATCHES "^(0|5)$")
    message(FATAL_ERROR "first post failed ${rc}: ${err}")
endif()
set(first_post "${post}")
string(JSON state GET "${post}" state)
string(JSON credit GET "${post}" credit)
string(JSON first GET "${post}" first_pass)
string(JSON number GET "${post}" number)
string(JSON built GET "${post}" built)
string(JSON acc GET "${post}" accept state)
string(JSON midi_sha GET "${post}" outputs midi)
string(JSON reply_sha GET "${post}" inputs reply)
string(JSON pin_sha GET "${post}" inputs pin:brief)
string(JSON judged GET "${post}" judge midi_sha256)
file(SHA256 "${DIR}/reply.txt" want_reply)
file(SHA256 "${DIR}/brief.txt" want_pin)
expect("post record: ${post}" credit STREQUAL "none" AND first STREQUAL "ON" AND number STREQUAL "002" AND built STREQUAL "ON"
       AND acc STREQUAL "not_applicable" AND reply_sha STREQUAL want_reply AND pin_sha STREQUAL want_pin AND judged STREQUAL midi_sha)
if(rc EQUAL 0)
    expect("exit 0 must be ready" state STREQUAL "ready")
else()
    expect("exit 5 must be held" state STREQUAL "held")
endif()
# The MIDI is midi-export's bytes.
run(0 midi-export "${FIXTURE}" --dialect funk --out "${DIR}/export.mid")
file(SHA256 "${DIR}/export.mid" export_sha)
file(SHA256 "${A}/attempt-1/song.mid" attempt_sha)
expect("song.mid differs from midi-export (${attempt_sha} vs ${export_sha})" attempt_sha STREQUAL export_sha AND midi_sha STREQUAL export_sha)
# MG-3671: the extras name the delivered MIDI and the bend guard read it.
string(JSON ex_sha GET "${post}" extras midi_sha256)
string(JSON bend_v GET "${post}" extras bend_reset verdict)
string(JSON uni GET "${post}" extras unisons summary)
string(JSON ans_code GET "${post}" extras answers code)
expect("extras: ${post}" ex_sha STREQUAL midi_sha AND bend_v STREQUAL "pass" AND uni MATCHES "^matched [0-9]+ of [0-9]+" AND ans_code STREQUAL "factory.answers")
run(0 factory record check "${A}")
execute_process(COMMAND "${EXE}" factory state "${A}" --json OUTPUT_VARIABLE out)
string(JSON ok GET "${out}" ok)
expect("fresh song must check clean: ${out}" ok STREQUAL "ON")
# The record names the attempt's files in step events (chart, midi, scores).
run(0 factory record show "${A}")
expect("step events: ${out}" out MATCHES "1 step tool:midigenesis attempt-1/reply.txt attempt-1/chart.mgchart" AND out MATCHES "2 step tool:midigenesis attempt-1/song.mid"
       AND out MATCHES "3 step tool:midigenesis attempt-1/[^\n]*post.json")

# 2. A later attempt needs a kind; a repair without an owner order is held with a code no override clears.
run(2 factory post "${DIR}/reply.txt" --dialect funk --song "${A}")
run(5 factory post "${DIR}/reply.txt" --dialect funk --song "${A}" --kind repair --reason "fix bar 12" --author person:dev --json)
string(JSON kind GET "${out}" kind)
string(JSON parent GET "${out}" parent)
string(JSON first GET "${out}" first_pass)
expect("repair attempt: ${out}" kind STREQUAL "repair" AND parent EQUAL 1 AND first STREQUAL "OFF" AND out MATCHES "factory.repair.no_owner_order")
expect("attempt 1 kept" EXISTS "${A}/attempt-1/post.json" AND EXISTS "${A}/attempt-2/post.json")
run(0 factory record show "${A}")
expect("repair event in the record: ${out}" out MATCHES "[0-9]+ repair person:dev attempt-2/reply.txt attempt-2/chart.mgchart" AND out MATCHES "[0-9]+ state person:dev")
override("${A}" 2 factory.repair.no_owner_order "try")
run(5 factory state "${A}" --json)
expect("no_owner_order must stay after an override" out MATCHES "factory.repair.no_owner_order")
# With an owner order the repair holds only on what the judge finds.
execute_process(COMMAND "${EXE}" factory post "${DIR}/reply.txt" --dialect funk --song "${A}" --kind repair --reason "fix bar 12"
                --author person:dev --owner-order "decision 999 (dev fixture)" --json RESULT_VARIABLE rc OUTPUT_VARIABLE post)
expect("repair with an owner order: ${post}" NOT post MATCHES "no_owner_order" AND post MATCHES "decision 999")

# 3. A hand-changed file is refused by the record check and by the next post; a hand_edit event records it and clears it.
file(APPEND "${A}/attempt-1/song.mid" "x")
run(5 factory state "${A}")
expect("mismatch must be named: ${out}" out MATCHES "factory.record_mismatch: attempt-1/song.mid")
run(5 factory post "${DIR}/reply.txt" --dialect funk --song "${A}" --kind rebuild --reason "r")
expect("post must refuse a mismatched folder: ${err}" err MATCHES "factory.record_mismatch")
run(0 factory record event "${A}" --kind hand_edit --author-kind person --author dev --reason "test edit" --file attempt-1/song.mid)
run(0 factory record check "${A}")
# A stray file is unrecorded.
file(WRITE "${A}/attempt-1/stray.txt" "stray")
run(5 factory state "${A}")
expect("stray: ${out}" out MATCHES "factory.record_unrecorded")
file(REMOVE "${A}/attempt-1/stray.txt")

# 4. A broken event chain is refused.
file(COPY_FILE "${A}/events.jsonl" "${DIR}/events.keep")
file(READ "${A}/events.jsonl" events)
string(REPLACE "\"dev\"" "\"eve\"" bad "${events}")
file(WRITE "${A}/events.jsonl" "${bad}")
run(5 factory state "${A}")
expect("chain break must be named: ${out}" out MATCHES "factory.record_chain")
file(COPY_FILE "${DIR}/events.keep" "${A}/events.jsonl")
run(0 factory record check "${A}")

# 5. A reply with no chart is held; a reply with an unreadable line is held with the located line.
file(WRITE "${DIR}/talk.txt" "Sorry, I cannot write that.\n")
foreach(x song-b/003 song-c/004 song-c4/004 song-c5/004 song-d/005 song-e/006)
    init("${DIR}/${x}")
endforeach()
run(5 factory post "${DIR}/talk.txt" --dialect funk --song "${DIR}/song-b/003" --json)
expect("no chart: ${out}" out MATCHES "factory.reply.no_chart")
string(REPLACE "TEMPO 102" "TEMPO 102\nBOGUS LINE HERE" broken "${chart}")
file(WRITE "${DIR}/broken.txt" "${broken}")
run(5 factory post "${DIR}/broken.txt" --dialect funk --song "${DIR}/song-c/004" --json)
expect("check error: ${out}" out MATCHES "factory.check.error")
expect("no MIDI for an unreadable chart" NOT EXISTS "${DIR}/song-c/004/attempt-1/song.mid")
# MG-3670: under judge-400 one unreadable line is a remark and the song is built; an unknown rule set is a usage error.
execute_process(COMMAND "${EXE}" factory post "${DIR}/broken.txt" --dialect funk --song "${DIR}/song-c4/004" --rules judge-400 --json
                OUTPUT_VARIABLE out RESULT_VARIABLE rc)
string(JSON rs GET "${out}" rule_set)
string(JSON bwe GET "${out}" built_with_errors)
string(JSON jrs GET "${out}" judge rule_set)
expect("judge-400 build: ${out}" rs STREQUAL "judge-400" AND jrs STREQUAL "judge-400" AND bwe EQUAL 1 AND NOT out MATCHES "factory.check.error"
       AND EXISTS "${DIR}/song-c4/004/attempt-1/song.mid")
string(JSON nr LENGTH "${out}" reasons)
if(nr GREATER 0)
    math(EXPR last "${nr} - 1")
    foreach(i RANGE ${last})
        string(JSON code GET "${out}" reasons ${i} code)
        expect("judge-400 must not hold on one unreadable line" NOT code STREQUAL "factory.judge.unreadable")
    endforeach()
endif()
string(JSON g0 GET "${out}" judge guards 0 verdict)
expect("unreadable remark under judge-400: ${g0}" g0 STREQUAL "remark")
run(2 factory post "${DIR}/broken.txt" --dialect funk --song "${DIR}/song-c5/004" --rules strict)

# 6. Likeness: the same chart under another number is held against the catalogue of song A; an override shows as one.
run(5 factory post "${DIR}/reply.txt" --dialect funk --song "${DIR}/song-d/005" --catalogue "${DIR}/song-a" --json)
expect("likeness hold: ${out}" out MATCHES "factory.likeness.riff" AND out MATCHES "\"number\" *: *\"002\"")
string(JSON cat_sha GET "${out}" inputs "catalogue:${DIR}/song-a")
if(cat_sha STREQUAL "")
    message(FATAL_ERROR "catalogue not hashed")
endif()
override("${DIR}/song-d/005" 1 factory.likeness.riff "same song on purpose")
run(5 factory state "${DIR}/song-d/005" --json)
string(JSON n_over LENGTH "${out}" overrides)
expect("override listed, riff 1.0 above the 0.90 cap still held: ${out}" n_over EQUAL 1 AND out MATCHES "factory.likeness.riff")
# Its own number in the catalogue is skipped (and the record still checks clean).
run(0 factory record check "${A}")

# 7. Accept binding: missing, mismatched, strict.
set(E "${DIR}/song-e/006")
run(5 factory post "${DIR}/reply.txt" --dialect funk --song "${E}" --parent "${FIXTURE}" --json)
expect("binding missing: ${out}" out MATCHES "factory.accept.missing")
file(WRITE "${DIR}/bad-binding.json" "{\"schema\":\"mg.binding/1\",\"chart_sha256\":\"00\",\"midi_sha256\":\"00\",\"verdict\":\"strict pass\"}")
run(5 factory post "${DIR}/reply.txt" --dialect funk --song "${E}" --kind rebuild --reason r --parent "${FIXTURE}" --binding "${DIR}/bad-binding.json" --json)
expect("binding mismatch: ${out}" out MATCHES "factory.accept.mismatch")
string(JSON chart_sha GET "${out}" inputs chart)
file(WRITE "${DIR}/cov.json" "{\"schema\":\"mg.coverage.receipt/1\",\"summary\":\"dev\"}")
file(SHA256 "${DIR}/cov.json" cov_sha)
set(h64 "0000000000000000000000000000000000000000000000000000000000000000")
file(WRITE "${DIR}/binding.json" "{\"schema\":\"mg.binding/1\",\"chart\":{\"path\":\"c\",\"sha256\":\"${chart_sha}\"},\"midi\":{\"path\":\"m\",\"sha256\":\"${export_sha}\"},\"verdict\":{\"sha256\":\"${h64}\",\"outcome\":\"strict pass\"},\"rules_stamp\":\"s\",\"rule_hashes\":{\"constants_sha256\":\"${h64}\"},\"build\":{\"id\":\"dev\"},\"coverage\":{\"path\":\"cov.json\",\"sha256\":\"${cov_sha}\"},\"trace\":null,\"credit_label\":\"strict\",\"drop_sha\":null}")
execute_process(COMMAND "${EXE}" factory post "${DIR}/reply.txt" --dialect funk --song "${E}" --kind rebuild --reason r --parent "${FIXTURE}"
                --binding "${DIR}/binding.json" --coverage "${DIR}/cov.json" --json OUTPUT_VARIABLE out)
string(JSON acc GET "${out}" accept state)
string(JSON cov GET "${out}" coverage state)
expect("strict binding: ${out}" acc STREQUAL "strict_pass" AND cov STREQUAL "recorded" AND NOT out MATCHES "factory.accept")
file(SHA256 "${DIR}/binding.json" bsha)
string(JSON rec_b GET "${out}" inputs binding)
expect("binding hashed" rec_b STREQUAL bsha)
run(2 factory post "${DIR}/reply.txt" --dialect funk --song "${E}" --kind rebuild --reason r --binding "${DIR}/binding.json")

# 8. MG-3678: sound with the render setup's kit key map. Without one: pending, never pass (held only with --require-sound).
string(JSON snd GET "${first_post}" sound status)
string(JSON snd_why GET "${first_post}" sound reason)
expect("no keymap is pending: ${first_post}" snd STREQUAL "pending" AND snd_why STREQUAL "no keymap" AND NOT first_post MATCHES "factory.sound_")
set(G "${DIR}/song-g/007")
init("${G}")
set(lanes "")
foreach(n 02 03 04 05 06 07 08 10 11 13 14 15 17 18 19 27)
    string(APPEND lanes ",\"${n}\":{\"ranges\":[[0,127]]}")
endforeach()
file(WRITE "${DIR}/kit-pass.json" "{\"schema\":\"mg.kit.keymap/1\",\"lanes\":{\"01\":{\"ranges\":[[0,127]]}${lanes}}}")
file(WRITE "${DIR}/kit-silent.json" "{\"schema\":\"mg.kit.keymap/1\",\"lanes\":{\"01\":{\"keys\":[]}${lanes}}}")
execute_process(COMMAND "${EXE}" factory post "${DIR}/reply.txt" --dialect funk --song "${G}" --keymap "${DIR}/kit-pass.json" --require-sound --json
                OUTPUT_VARIABLE out)
string(JSON snd GET "${out}" sound status)
string(JSON snd_sha GET "${out}" sound keymap_sha256)
string(JSON snd_silent GET "${out}" sound silent)
string(JSON kin GET "${out}" inputs keymap)
file(SHA256 "${DIR}/kit-pass.json" kit_sha)
string(LENGTH "${snd_sha}" snd_len)
expect("kit that sounds every lane passes: ${out}" snd STREQUAL "pass" AND snd_len EQUAL 64 AND snd_silent EQUAL 0 AND kin STREQUAL kit_sha
       AND NOT out MATCHES "factory.sound_")
file(READ "${G}/events.jsonl" events)
expect("the scores step event carries sound with the key map hash" events MATCHES "\"sound\":{[^}]*\"keymap_sha256\":\"${snd_sha}\"")
run(5 factory post "${DIR}/reply.txt" --dialect funk --song "${G}" --kind rebuild --reason r --keymap "${DIR}/kit-silent.json" --json)
string(JSON snd GET "${out}" sound status)
string(JSON snd_lane GET "${out}" sound lanes "01 Kick" silent)
expect("a lane the kit does not sound fails and holds: ${out}" snd STREQUAL "fail" AND snd_lane GREATER 0 AND out MATCHES "factory.sound_silent")
run(5 factory post "${DIR}/reply.txt" --dialect funk --song "${G}" --kind rebuild --reason r --require-sound --json)
expect("no keymap with --require-sound holds: ${out}" out MATCHES "factory.sound_pending")
file(WRITE "${DIR}/kit-bad.json" "{\"schema\":\"mg.kit.keymap/1\",\"lanes\":{\"01\":{\"shift\":200}}}")
run(2 factory post "${DIR}/reply.txt" --dialect funk --song "${G}" --kind rebuild --reason r --keymap "${DIR}/kit-bad.json")
run(0 factory record check "${G}")

# MG-3689: a version 2 record: the chart event carries the trace state (none for a first reply, pending for a repair
# without a trace, recorded with the trace file's sha256); another schema is refused before anything is written; the
# version 1 songs above carry no trace.
set(b64 "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb")
file(WRITE "${DIR}/header2.json" "{\"schema\":\"mg.factory.song/2\",\"run_id\":\"run-post\",\"cell\":1,\"purpose\":\"dev\",\"mock\":true,
\"build\":{\"version\":\"0.0.0-test\",\"commit\":\"0000000\",\"binary_sha256\":\"${b64}\",\"gated\":false},\"brief\":{\"sha256\":\"${h64}\",\"seed\":\"7\"},
\"prompt\":{\"schema\":\"mg.factory.prompt/1\",\"sha256\":\"${h64}\"},
\"arm\":{\"label\":\"api dev\",\"route\":\"api\",\"model\":\"test-model\",\"effort\":\"default\",\"tools\":\"none\"},
\"api\":{\"model_id\":\"test-model\",\"key_label\":\"dev\"},\"consent\":\"consent-dev\",\"protocol_sha256\":\"${h64}\"}")
set(V "${DIR}/song-v2/009")
run(0 factory record init "${V}" --header "${DIR}/header2.json")
execute_process(COMMAND "${EXE}" factory post "${DIR}/reply.txt" --dialect funk --song "${V}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
expect("v2 first post: ${rc} ${err}" rc MATCHES "^(0|5)$")
file(READ "${V}/events.jsonl" vlog)
expect("v2 first: trace none: ${vlog}" vlog MATCHES "\"trace\":{\"state\":\"none\"}")
execute_process(COMMAND "${EXE}" factory post "${DIR}/reply.txt" --dialect funk --song "${V}" --kind repair --reason "fix bar 12"
                --owner-order "order-1" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
expect("v2 repair post: ${rc} ${err}" rc MATCHES "^(0|5)$")
file(READ "${V}/events.jsonl" vlog)
expect("v2 repair: trace pending: ${vlog}" vlog MATCHES "\"trace\":{\"state\":\"pending\"}")
run(5 factory record check "${V}" --study)
expect("v2 study: pending refused: ${out}" out MATCHES "record factory.record_trace_pending")
file(WRITE "${DIR}/trace.json" "{\"schema\":\"mg.edit.trace/1\",\"lane\":\"BS\",\"section\":1,\"occurrences\":[]}")
file(SHA256 "${DIR}/trace.json" tsha)
execute_process(COMMAND "${EXE}" factory post "${DIR}/reply.txt" --dialect funk --song "${V}" --kind repair --reason "fix bar 13"
                --owner-order "order-2" --trace "${DIR}/trace.json" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
expect("v2 traced repair: ${rc} ${err}" rc MATCHES "^(0|5)$")
file(READ "${V}/events.jsonl" vlog)
expect("v2 recorded trace: ${vlog}" vlog MATCHES "\"trace\":{\"sha256\":\"${tsha}\",\"state\":\"recorded\"}")
run(5 factory record check "${V}" --study)
expect("v2 study: resolved: ${out}" NOT out MATCHES "factory.record_trace_pending")
file(WRITE "${DIR}/nottrace.json" "{\"schema\":\"mg.chart.review/1\"}")
run(3 factory post "${DIR}/reply.txt" --dialect funk --song "${V}" --kind repair --reason "x" --owner-order "o" --trace "${DIR}/nottrace.json")
expect("v2 wrong trace schema: ${err}" err MATCHES "factory.post_trace")
expect("v2 wrong trace: nothing written" NOT EXISTS "${V}/attempt-4")
run(0 factory record check "${V}")
file(READ "${A}/events.jsonl" alog)
expect("v1 events carry no trace" NOT alog MATCHES "\"trace\":")

message(STATUS "cli.factory_post: OK")
