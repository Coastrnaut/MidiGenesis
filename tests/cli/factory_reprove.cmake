# MG-3680: `midigenesis factory reprove` on dev songs (MG-3659 records posted from the funk-002 dev fixture) and synthetic
# title steps (the fixture chart, its midi-export MIDI, a planted mg.binding/1 and planted verdicts). A clean re-proof
# names both builds and keeps purpose dev and leaves the song folders unchanged; planted cases are quarantined with their
# codes: an edited archive (record_problem), a missing or different pin (input_mismatch), a build split, different MIDI,
# a binding that does not match, no fresh verdict, a verdict number off by 1e-6 (score) or a changed outcome (decision);
# 1e-15 drift is reproved. An existing report folder is refused.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
function(run expected)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    if(NOT status STREQUAL "${expected}")
        message(FATAL_ERROR "${ARGN}: expected ${expected}, got ${status}\n${reply}\n${err}")
    endif()
    set(out "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()
function(expect cond_text)
    if(NOT (${ARGN}))
        message(FATAL_ERROR "${cond_text}")
    endif()
endfunction()
# The codes of result INDEX of report JSON, joined with commas.
function(codes_of report index var)
    string(JSON n LENGTH "${report}" results ${index} codes)
    set(all "")
    if(n GREATER 0)
        math(EXPR last "${n} - 1")
        foreach(i RANGE 0 ${last})
            string(JSON c GET "${report}" results ${index} codes ${i} code)
            list(APPEND all "${c}")
        endforeach()
    endif()
    string(REPLACE ";" "," all "${all}")
    set(${var} "${all}" PARENT_SCOPE)
endfunction()
# Every file under DIR with its sha256 (to prove a song folder is unchanged).
function(snapshot dir var)
    file(GLOB_RECURSE files LIST_DIRECTORIES false "${dir}/*")
    list(SORT files)
    set(s "")
    foreach(f IN LISTS files)
        file(SHA256 "${f}" h)
        string(APPEND s "${f} ${h}\n")
    endforeach()
    set(${var} "${s}" PARENT_SCOPE)
endfunction()

set(P "${DIR}/plan")
set(h64 "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")
file(WRITE "${DIR}/header.json" "{\"schema\":\"mg.factory.song/1\",\"run_id\":\"run-reprove\",\"cell\":1,\"purpose\":\"dev\",\"mock\":true,
\"build\":{\"version\":\"0.0.0-test\",\"commit\":\"0000000\"},\"brief\":{\"sha256\":\"${h64}\",\"seed\":\"7\"},
\"prompt\":{\"schema\":\"mg.factory.prompt/1\",\"sha256\":\"${h64}\"},
\"arm\":{\"label\":\"api dev\",\"route\":\"api\",\"model\":\"test-model\",\"effort\":\"default\",\"tools\":\"none\"},
\"api\":{\"model_id\":\"test-model\",\"key_label\":\"dev\"},\"consent\":\"consent-dev\"}")
file(READ "${FIXTURE}" chart)
file(WRITE "${DIR}/reply.txt" "Here is the song.\nBEGIN CHART\n${chart}\nEND CHART\n")
file(WRITE "${P}/brief.txt" "dev brief\n")
file(WRITE "${P}/other-brief.txt" "another brief\n")

# Two dev songs: 002 with a pinned brief, 003 compared against 002's fingerprint as a catalogue.
foreach(song 002 003)
    run(0 factory record init "${P}/songs/${song}" --header "${DIR}/header.json")
endforeach()
execute_process(COMMAND "${EXE}" factory post "${DIR}/reply.txt" --dialect funk --song "${P}/songs/002" --pin "brief=${P}/brief.txt"
                RESULT_VARIABLE rc ERROR_VARIABLE err)
expect("post 002 failed ${rc}: ${err}" rc MATCHES "^(0|5)$")
file(COPY "${P}/songs/002/attempt-1/fingerprint.json" DESTINATION "${P}/cat")
execute_process(COMMAND "${EXE}" factory post "${DIR}/reply.txt" --dialect funk --song "${P}/songs/003" --catalogue "${P}/cat"
                RESULT_VARIABLE rc ERROR_VARIABLE err)
expect("post 003 failed ${rc}: ${err}" rc MATCHES "^(0|5)$")
snapshot("${P}/songs" before)

# 1. A clean re-proof on this build: both songs reproved, both builds, purpose dev, folders unchanged.
file(WRITE "${P}/plan.json" "{\"schema\":\"mg.factory.reprove.plan/1\",\"items\":[
 {\"id\":\"s002\",\"kind\":\"song\",\"dir\":\"songs/002\",\"pins\":{\"brief\":\"brief.txt\"}},
 {\"id\":\"s003\",\"kind\":\"song\",\"dir\":\"songs/003\",\"attempt\":1,\"catalogues\":[\"cat\"]}]}")
run(0 factory reprove --plan "${P}/plan.json" --out "${DIR}/out1" --json)
set(rep "${out}")
file(READ "${DIR}/out1/reprove.json" saved)
expect("--json prints the saved report" rep STREQUAL saved)
string(JSON n_reproved GET "${rep}" totals reproved)
string(JSON changed GET "${rep}" purpose_changed)
string(JSON purpose GET "${rep}" results 0 purpose)
string(JSON made GET "${rep}" results 0 builds made id)
string(JSON made_bin GET "${rep}" results 0 builds made program_sha256)
string(JSON by GET "${rep}" results 0 builds reproved id)
string(JSON by_bin GET "${rep}" results 0 builds reproved program_sha256)
string(JSON a_sha GET "${rep}" results 0 archived_post_sha256)
string(JSON r_sha GET "${rep}" results 0 reproved_post_sha256)
file(SHA256 "${P}/plan.json" plan_sha)
string(JSON rep_plan GET "${rep}" plan_sha256)
expect("clean re-proof: ${rep}" n_reproved EQUAL 2 AND changed STREQUAL "OFF" AND purpose STREQUAL "dev" AND made STREQUAL "0.0.0-test@0000000"
       AND made_bin STREQUAL "unknown" AND by MATCHES "@" AND by_bin MATCHES "^[0-9a-f]+$" AND a_sha STREQUAL r_sha AND rep_plan STREQUAL plan_sha)
snapshot("${P}/songs" after)
expect("the re-proof changed a song folder" before STREQUAL after)
# MG-3686: a new attempt's own provenance record credits the re-run chart and MIDI.
string(JSON prov0 GET "${rep}" results 0 provenance)
string(JSON prov1 GET "${rep}" results 1 provenance)
expect("provenance of the re-proved attempts: ${prov0} ${prov1}" prov0 STREQUAL "ok" AND prov1 STREQUAL "ok")

# 2. An existing report folder is refused.
run(2 factory reprove --plan "${P}/plan.json" --out "${DIR}/out1")

# 3. Inputs: a missing pin and a different pin quarantine the song (input_mismatch); a hand-edited archive is a record problem.
file(COPY "${P}/songs/002" DESTINATION "${P}/edited")
file(READ "${P}/edited/002/attempt-1/post.json" post)
string(JSON post SET "${post}" tempo "1")
file(WRITE "${P}/edited/002/attempt-1/post.json" "${post}")
file(WRITE "${P}/plan2.json" "{\"schema\":\"mg.factory.reprove.plan/1\",\"items\":[
 {\"id\":\"nopin\",\"kind\":\"song\",\"dir\":\"songs/002\"},
 {\"id\":\"otherpin\",\"kind\":\"song\",\"dir\":\"songs/002\",\"pins\":{\"brief\":\"other-brief.txt\"}},
 {\"id\":\"edited\",\"kind\":\"song\",\"dir\":\"edited/002\",\"pins\":{\"brief\":\"brief.txt\"}}]}")
run(5 factory reprove --plan "${P}/plan2.json" --out "${DIR}/out2" --json)
codes_of("${out}" 0 c0)
codes_of("${out}" 1 c1)
codes_of("${out}" 2 c2)
expect("input cases: ${c0} | ${c1} | ${c2}" c0 STREQUAL "reprove.input_mismatch" AND c1 STREQUAL "reprove.input_mismatch"
       AND c2 STREQUAL "reprove.record_problem")

# 4. Title steps: the fixture chart, its MIDI from midi-export, planted bindings and verdicts.
file(MAKE_DIRECTORY "${P}/t")
run(0 midi-export "${FIXTURE}" --dialect funk --out "${P}/t/final.mid")
file(COPY "${FIXTURE}" DESTINATION "${P}/t")
get_filename_component(chart_name "${FIXTURE}" NAME)
file(SHA256 "${P}/t/${chart_name}" chart_sha)
file(SHA256 "${P}/t/final.mid" midi_sha)
file(WRITE "${P}/t/other.mid" "MThd-not-the-song")
file(SHA256 "${P}/t/other.mid" other_sha)
file(WRITE "${P}/t/verdict.json" "{\"verdict\":\"strict pass\",\"score\":0.25,\"rules\":[\"E1\",\"HD1\"]}\n")
file(SHA256 "${P}/t/verdict.json" verdict_sha)
file(WRITE "${P}/t/same.json" "{\"verdict\":\"strict pass\",\"score\":0.25,\"rules\":[\"E1\",\"HD1\"]}\n")
file(WRITE "${P}/t/tiny.json" "{\"verdict\":\"strict pass\",\"score\":0.250000000000001,\"rules\":[\"E1\",\"HD1\"]}\n")
file(WRITE "${P}/t/drift.json" "{\"verdict\":\"strict pass\",\"score\":0.250001,\"rules\":[\"E1\",\"HD1\"]}\n")
file(WRITE "${P}/t/turned.json" "{\"verdict\":\"fail\",\"score\":0.25,\"rules\":[\"E1\",\"HD1\"]}\n")
function(binding name chart midi)
    file(WRITE "${P}/t/${name}" "{\"schema\":\"mg.binding/1\",\"chart\":{\"path\":\"final.mgchart\",\"sha256\":\"${chart}\"},
\"midi\":{\"path\":\"final.mid\",\"sha256\":\"${midi}\"},\"verdict\":{\"sha256\":\"${verdict_sha}\",\"outcome\":\"strict pass\"},
\"rules_stamp\":\"dev-stamp\",\"rule_hashes\":{\"constants_sha256\":\"${h64}\"},\"build\":{\"id\":\"0.0.0-test@0000000\",\"reader_sha256\":\"${h64}\"},
\"coverage\":null,\"trace\":null,\"credit_label\":\"none\",\"drop_sha\":null}\n")
endfunction()
binding(binding.json "${chart_sha}" "${midi_sha}")
binding(binding-other.json "${chart_sha}" "${other_sha}")
binding(binding-wrong.json "${h64}" "${midi_sha}")
set(made "{\"id\":\"0.0.0-test@0000000\",\"program_sha256\":\"unknown\"}")
set(step "\"kind\":\"step\",\"dialect\":\"funk\",\"chart\":\"t/${chart_name}\",\"purpose\":\"dev\"")
file(WRITE "${P}/plan3.json" "{\"schema\":\"mg.factory.reprove.plan/1\",\"items\":[
 {\"id\":\"same\",${step},\"midi\":\"t/final.mid\",\"binding\":\"t/binding.json\",\"reverdict\":\"t/same.json\",\"made_build\":${made}},
 {\"id\":\"tiny\",${step},\"midi\":\"t/final.mid\",\"binding\":\"t/binding.json\",\"reverdict\":\"t/tiny.json\",\"made_build\":${made}},
 {\"id\":\"split\",${step},\"midi\":\"t/final.mid\",\"binding\":\"t/binding.json\",\"reverdict\":\"t/same.json\",\"made_build\":{\"id\":\"0.0.0-proto@1111111\",\"program_sha256\":\"${h64}\"}},
 {\"id\":\"othermidi\",${step},\"midi\":\"t/other.mid\",\"binding\":\"t/binding-other.json\",\"reverdict\":\"t/same.json\",\"made_build\":${made}},
 {\"id\":\"wrongbinding\",${step},\"midi\":\"t/final.mid\",\"binding\":\"t/binding-wrong.json\",\"reverdict\":\"t/same.json\",\"made_build\":${made}},
 {\"id\":\"norescore\",${step},\"midi\":\"t/final.mid\",\"binding\":\"t/binding.json\",\"made_build\":${made}},
 {\"id\":\"drift\",${step},\"midi\":\"t/final.mid\",\"binding\":\"t/binding.json\",\"reverdict\":\"t/drift.json\",\"made_build\":${made}},
 {\"id\":\"turned\",${step},\"midi\":\"t/final.mid\",\"binding\":\"t/binding.json\",\"reverdict\":\"t/turned.json\",\"made_build\":${made}}]}")
run(5 factory reprove --plan "${P}/plan3.json" --out "${DIR}/out3" --json)
set(rep "${out}")
set(want "|split=reprove.build_split|othermidi=reprove.midi_differs|wrongbinding=reprove.binding|norescore=reprove.not_rescored|drift=reprove.score_differs|turned=reprove.decision_differs")
set(i 0)
foreach(item same tiny split othermidi wrongbinding norescore drift turned)
    codes_of("${rep}" ${i} got)
    string(JSON state GET "${rep}" results ${i} state)
    string(JSON purpose GET "${rep}" results ${i} purpose)
    string(JSON scored GET "${rep}" results ${i} builds scored id)
    expect("step ${item}: purpose ${purpose}, scored ${scored}" purpose STREQUAL "dev" AND scored STREQUAL "0.0.0-test@0000000")
    if(item STREQUAL "same" OR item STREQUAL "tiny")
        expect("step ${item} should be reproved: ${got}" state STREQUAL "reproved" AND "${got}x" STREQUAL "x")
    else()
        string(FIND "${want}" "|${item}=${got}" at)
        expect("step ${item}: got ${got}" state STREQUAL "quarantined" AND NOT at EQUAL -1)
    endif()
    math(EXPR i "${i} + 1")
endforeach()
string(JSON nsplit LENGTH "${rep}" build_splits)
string(JSON split_item GET "${rep}" build_splits 0 item)
string(JSON split_made GET "${rep}" build_splits 0 made id)
string(JSON split_scored GET "${rep}" build_splits 0 scored id)
expect("build splits: ${rep}" nsplit EQUAL 1 AND split_item STREQUAL "split" AND split_made STREQUAL "0.0.0-proto@1111111"
       AND split_scored STREQUAL "0.0.0-test@0000000")
string(JSON dpath GET "${rep}" results 6 differences 0 path)
string(JSON dkind GET "${rep}" results 6 differences 0 kind)
expect("drift difference: ${dpath} ${dkind}" dpath STREQUAL "/score" AND dkind STREQUAL "score")

# MG-3676 amendment 001: each step names its verdicts' rule version; the fixture verdicts carry no rule list ("none").
string(JSON rv_a GET "${rep}" results 0 rule_versions archived)
string(JSON rv_r GET "${rep}" results 0 rule_versions reproved)
string(JSON rv_none GET "${rep}" rule_versions archived none)
expect("rule versions: ${rv_a} ${rv_r} ${rv_none}" rv_a STREQUAL "none" AND rv_r STREQUAL "none" AND rv_none GREATER 0)

string(JSON tiny_drift GET "${rep}" results 1 drift 0 path)
expect("1e-15 drift is disclosed: ${tiny_drift}" tiny_drift STREQUAL "/score")

# 5. The named build-split cases (dev stand-ins with the ids 023-s003, 026-s003, 131-s003; never the private charts)
# stay quarantined until made/scored parity is proved; a stand-in with a passing proof is reproved, its drift disclosed.
set(proto "{\"id\":\"0.0.0-proto@1111111\",\"program_sha256\":\"${h64}\"}")
set(base "${step},\"midi\":\"t/final.mid\",\"binding\":\"t/binding.json\",\"reverdict\":\"t/same.json\",\"made_build\":${proto}")
file(WRITE "${P}/plan4.json" "{\"schema\":\"mg.factory.reprove.plan/1\",\"items\":[
 {\"id\":\"023-s003\",${base}},
 {\"id\":\"026-s003\",${base},\"made_verdict\":\"t/turned.json\"},
 {\"id\":\"131-s003\",${base},\"made_verdict\":\"t/drift.json\"},
 {\"id\":\"proved\",${base},\"made_verdict\":\"t/tiny.json\"}]}")
run(5 factory reprove --plan "${P}/plan4.json" --out "${DIR}/out4" --json)
set(rep "${out}")
set(i 0)
foreach(item 023-s003 026-s003 131-s003 proved)
    codes_of("${rep}" ${i} got)
    string(JSON state GET "${rep}" results ${i} state)
    string(JSON parity GET "${rep}" results ${i} parity state)
    string(JSON listed GET "${rep}" build_splits ${i} parity)
    if(item STREQUAL "proved")
        string(JSON pdrift GET "${rep}" results ${i} parity drift 0 path)
        expect("proved stand-in: ${got} ${parity} ${pdrift}" state STREQUAL "reproved" AND parity STREQUAL "proved"
               AND listed STREQUAL "proved" AND pdrift STREQUAL "/score")
    else()
        expect("${item} must stay quarantined: ${got} ${parity}" state STREQUAL "quarantined" AND got STREQUAL "reprove.build_split"
               AND NOT parity STREQUAL "proved" AND listed STREQUAL parity)
    endif()
    math(EXPR i "${i} + 1")
endforeach()
string(JSON p0 GET "${rep}" results 0 parity state)
string(JSON p1 GET "${rep}" results 1 parity state)
string(JSON p2 GET "${rep}" results 2 parity state)
expect("parity states: ${p0} ${p1} ${p2}" p0 STREQUAL "not_proved" AND p1 STREQUAL "failed" AND p2 STREQUAL "failed")

# 6. Amendment 001: re-export of a credited V2 sheet (the funk-002 dev chart) and census dispositions. The first run
# makes the "archived V2" bytes with credit "V1 credit" (kept in its report folder, archive untouched); the second
# re-exports with the same credit (reproved) and another credit (credit only), plus a record item, and writes census.tsv.
set(rx "\"kind\":\"reexport\",\"dialect\":\"funk\",\"chart\":\"t/${chart_name}\"")
file(WRITE "${P}/plan5.json" "{\"schema\":\"mg.factory.reprove.plan/1\",\"items\":[
 {\"id\":\"seed\",${rx},\"midi\":\"t/other.mid\",\"credit\":\"V1 credit\"}]}")
run(5 factory reprove --plan "${P}/plan5.json" --out "${DIR}/out5" --json)
expect("the seed re-export file exists" EXISTS "${DIR}/out5/reexport/seed.mid")
file(COPY_FILE "${DIR}/out5/reexport/seed.mid" "${P}/t/v2.mid")
snapshot("${P}/t" before_t)
file(WRITE "${P}/plan6.json" "{\"schema\":\"mg.factory.reprove.plan/1\",\"items\":[
 {\"id\":\"v2-same\",${rx},\"midi\":\"t/v2.mid\",\"credit\":\"V1 credit\",\"census\":[\"copy\"],\"purpose\":\"dev\"},
 {\"id\":\"v2-credit\",${rx},\"midi\":\"t/v2.mid\",\"credit\":\"Another credit\",\"census\":[\"mismatch\",\"cited\"]},
 {\"id\":\"lost\",\"kind\":\"record\",\"reason\":\"no source kept\",\"census\":[\"historical\"],\"historical\":{\"maker\":\"inferred\",\"scorer\":null}}]}")
run(5 factory reprove --plan "${P}/plan6.json" --out "${DIR}/out6" --json)
set(rep "${out}")
codes_of("${rep}" 0 c0)
codes_of("${rep}" 1 c1)
codes_of("${rep}" 2 c2)
string(JSON s0 GET "${rep}" results 0 state)
string(JSON cond1 GET "${rep}" results 1 reexport conductor)
string(JSON ctl1 GET "${rep}" results 1 reexport controls differing)
expect("re-export with its credit is reproved: ${s0} ${c0}" s0 STREQUAL "reproved" AND "${c0}x" STREQUAL "x")
expect("another credit is credit only: ${c1} ${cond1} ${ctl1}" c1 STREQUAL "reprove.reexport_differs" AND cond1 STREQUAL "credit only" AND ctl1 EQUAL 0)
expect("record disposition: ${c2}" c2 STREQUAL "reprove.not_reprovable")
string(JSON nrx GET "${rep}" totals reexports)
string(JSON nrec GET "${rep}" totals records)
string(JSON hist_items GET "${rep}" census historical items)
expect("totals and census counts: ${nrx} ${nrec} ${hist_items}" nrx EQUAL 2 AND nrec EQUAL 1 AND hist_items EQUAL 1)
file(SHA256 "${DIR}/out6/reexport/v2-same.mid" same_sha)
file(SHA256 "${P}/t/v2.mid" v2_sha)
expect("both versions kept: ${same_sha} ${v2_sha}" same_sha STREQUAL v2_sha AND EXISTS "${DIR}/out6/reexport/v2-credit.mid")
file(STRINGS "${DIR}/out6/census.tsv" rows)
list(LENGTH rows nrows)
list(GET rows 3 row3)
expect("census.tsv: ${nrows} rows, ${row3}" nrows EQUAL 4 AND row3 MATCHES "^lost\trecord\thistorical\tquarantined\treprove.not_reprovable\t-\t-\t[^\t]+\tinferred\t-\tunstated$")
snapshot("${P}/t" after_t)
expect("archived chart and MIDI unchanged" before_t STREQUAL after_t)

# 7. Amendment 001, lead addition: a harness list over planted harness folders (source, MIDI and prompt, no song record).
# The "delivered" MIDI is the post-step's own judge-400 MIDI of the dev reply, made in a scratch song folder.
run(0 factory record init "${DIR}/hmake/hsong" --header "${DIR}/header.json")
execute_process(COMMAND "${EXE}" factory post "${DIR}/reply.txt" --dialect funk --song "${DIR}/hmake/hsong" --rules judge-400
                RESULT_VARIABLE rc ERROR_VARIABLE err)
expect("post hsong failed ${rc}: ${err}" rc MATCHES "^(0|5)$")
foreach(f hgood hbad)
    file(MAKE_DIRECTORY "${P}/h/${f}")
    file(COPY_FILE "${DIR}/reply.txt" "${P}/h/${f}/source.txt")
    file(WRITE "${P}/h/${f}/prompt.txt" "planted prompt\n")
    file(COPY_FILE "${DIR}/hmake/hsong/attempt-1/song.mid" "${P}/h/${f}/song.mid")
endforeach()
file(SHA256 "${P}/h/hgood/song.mid" hm)
file(SHA256 "${P}/h/hgood/prompt.txt" hp)
file(SHA256 "${P}/t/v2.mid" v2sha)
file(WRITE "${P}/h.tsv" "id\tkind\tfolder\tmidi\tmidi_sha256\tprompt_sha256\tarm\tchart\tcredit\tcensus
hgood\tharness\th/hgood\tsong.mid\t${hm}\t${hp}\tfunk-harness-used-001-200@1\t\t\tcopy
hbad\tharness\th/hbad\tsong.mid\t${hm}\t${h64}\tfunk-harness-used-001-200@1\t\t\t
v2row\treexport\tt\tv2.mid\t${v2sha}\t\t\t${chart_name}\tV1 credit\tcited
")
file(WRITE "${P}/plan7.json" "{\"schema\":\"mg.factory.reprove.plan/1\",\"harness_lists\":[{\"file\":\"h.tsv\",\"dialect\":\"funk\"}]}")
snapshot("${P}/h" before_h)
run(5 factory reprove --plan "${P}/plan7.json" --out "${DIR}/out7" --json)
set(rep "${out}")
codes_of("${rep}" 0 h0)
codes_of("${rep}" 1 h1)
codes_of("${rep}" 2 h2)
string(JSON hs0 GET "${rep}" results 0 state)
string(JSON hr0 GET "${rep}" results 0 archived_judge rules)
string(JSON nh GET "${rep}" totals harness)
expect("harness folder reproved: ${hs0} ${h0} ${hr0}" hs0 STREQUAL "reproved" AND "${h0}x" STREQUAL "x" AND hr0 STREQUAL "judge-400")
expect("listed prompt hash differs: ${h1}" h1 STREQUAL "reprove.harness_hash")
expect("reexport row through the list: ${h2}" "${h2}x" STREQUAL "x")
expect("harness total: ${nh}" nh EQUAL 2)
file(STRINGS "${DIR}/out7/census.tsv" hrows)
list(LENGTH hrows nhrows)
expect("census.tsv rows: ${nhrows}" nhrows EQUAL 4)
snapshot("${P}/h" after_h)
expect("harness folders unchanged" before_h STREQUAL after_h)

message("cli.factory_reprove: OK")
