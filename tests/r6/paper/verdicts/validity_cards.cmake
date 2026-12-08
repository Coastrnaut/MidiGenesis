# MG-973 US3: governance.r6_validity_cards_cite_results re-pointed from `evidence.py validity test --studio EXE` to
# `mg_evidence cards check --studio EXE`. Planted failing inputs on a copy of the governed folders: a hand-edited metric
# card (stale, naming the page), a stale validity summary, an edited result named by the fold index (its sha256 differs
# from the index's) and a card-results file citing a metric that is not in the metric registry. Then the repository
# must chain and be current. cmake -DEVIDENCE=<mg_evidence> -DSTUDIO=<midigenesis_ws> -DROOT=<repo> -DWORK=<folder>
# -P validity_cards.cmake
include("${CMAKE_CURRENT_LIST_DIR}/verdict_common.cmake")
if(NOT STUDIO)
    message(FATAL_ERROR "FAIL usage: pass -DSTUDIO=")
endif()
set(_index "${R6}/results/validity/index.json")
macro(check_copy)
    verdict_run(cards check --studio "${STUDIO}" --root "${vc_DIR}")
endmacro()
verdict_copy(vc)
check_copy()
if(NOT VERDICT_OK)
    verdict_fail("copy" "the unplanted copy does not check ok: ${VERDICT_OUT}")
endif()
# a hand-edited card
file(GLOB _cards "${vc_DIR}/${R6}/metric-cards/*.md")
list(FILTER _cards EXCLUDE REGEX "/index\\.md$")
list(GET _cards 0 _card)
get_filename_component(_page "${_card}" NAME)
file(READ "${_card}" _kept)
verdict_replace("edited-card" "${_card}" "| untested | - |" "| holds | - |")
check_copy()
verdict_expect_failing("edited-card" "${_page} differs from its regeneration")
file(WRITE "${_card}" "${_kept}")
# a stale summary
file(READ "${vc_DIR}/${R6}/validity-summary.md" _kept)
verdict_replace("stale-summary" "${vc_DIR}/${R6}/validity-summary.md" "Counts: failing " "Counts: failing 9")
check_copy()
verdict_expect_failing("stale-summary" "validity-summary.md")
file(WRITE "${vc_DIR}/${R6}/validity-summary.md" "${_kept}")
# an edited result named by the fold index: the index's source sha256 differs from the result on disk (the card-results
# file itself is valid and lists no metric)
file(READ "${vc_DIR}/${_index}" _good)
set(_res "${R6}/results/E-41/result.json")
set(_side "${R6}/results/validity/E-41.json")
string(REPEAT "1" 64 _hash)  # a planted, well-formed entry hash
function(plant_fold metrics resultSha)
    file(WRITE "${vc_DIR}/${_res}" "{\"entry\": \"E41\", \"outcome\": \"support\", \"reason\": \"edited by hand\"}
")
    file(WRITE "${vc_DIR}/${_side}" "{\"entry\": \"E-41\", \"entry_hash\": \"${_hash}\", \"metrics\": [${metrics}], \"schema\": \"midigenesis.r6.metric_card_results.v1\"}
")
    file(SHA256 "${vc_DIR}/${_side}" _crsha)
    if(resultSha STREQUAL "disk")
        file(SHA256 "${vc_DIR}/${_res}" resultSha)
    endif()
    set(_entry "{\"entry\": \"E41\", \"file\": \"${_side}\", \"sha256\": \"${_crsha}\", \"source_result\": \"${_res}\", \"source_result_sha256\": \"${resultSha}\", \"source_side\": null, \"source_side_sha256\": null}")
    string(JSON _doc SET "${_good}" files "[${_entry}]")
    file(WRITE "${vc_DIR}/${_index}" "${_doc}")
endfunction()
string(REPEAT "0" 64 _zero)
plant_fold("" "${_zero}")
check_copy()
verdict_expect_failing("edited-result" "differs from the folded")
# a card-results file citing a metric that is not in the metric registry (the result chain intact)
plant_fold("{\"metric\": \"no.such_metric\"}" "disk")
check_copy()
verdict_expect_failing("unregistered-metric" "no.such_metric")
file(REMOVE_RECURSE "${WORK}/vc")
# the repository
verdict_run(cards check --studio "${STUDIO}" --root "${ROOT}")
if(NOT VERDICT_OK)
    verdict_fail("repository" "${VERDICT_OUT}")
endif()
verdict_finish("r6_validity_cards_cite_results: OK")
