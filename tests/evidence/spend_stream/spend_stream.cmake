cmake_minimum_required(VERSION 3.25)
# MG-1334 backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg (CAP-0048 AC-1): one spend stream per concurrent
# paid lane, each with its own ledger, cap file, run lock and key fence (contract: specs/1334-mg-1334-privacy-provider-
# spend-ledger-operator-create/contracts/spend-stream.md). Planted streams folders, planted profiles and the stand-in CLI
# only: no provider, no key, no spend (the ledgers are created empty and only read back).
#
# Lanes are t1334-p1 and t1334-o (machine-wide lock names that no operator stream uses). Cases:
#   create_two    streams p1 (key-4) and o (key-5): the four parts differ; each ledger's cap equals its cap file
#   fence         a stream p2 on key-4 is refused key_fenced (naming p1); the streams folder is unchanged
#   again         p1 again is refused exists; p1's three files are byte-identical
#   secret        a key-like label is refused key_secret_like, never echoed, nothing written
#   show          both streams listed, both locks free
#   lock_check    distinct names, one holder per lock, streams independent
#   shared_ledger the AC-1 planted failure: lane o's profile names p1's ledger and is refused stream_shared_ledger
#                 before any step, nothing written; p1's own profile passes the preflight
#   refusals      the run preflight refuses a cap above the stream's cap file (over_stream_cap) and a key that is not the
#                 stream's (stream_key_mismatch); a paid profile without a stream passes with the note stream_unregistered
#   run_all_busy  a run-all of p1 while p1's lock is held is refused stream_busy before anything is written; o's run-all is not
#   run_all_holds a run-all of p1 holds p1's lock from before its first entry to its last: while each of its three entries
#                 runs, a second run-all of p1 is refused stream_busy with nothing written, and the entry itself starts
#                 (E01 and E03 pass the stream step); afterwards the lock is free
#   busy          a run of p1 while p1's lock is held (stream hold) is refused stream_busy, nothing written; a second
#                 holder of p1 is refused; a run of o while p1 is held takes o's lock normally
#   not_held      run --stream-held yes with p1 free is refused stream_lock_not_held; under stream hold p1 it passes
#
# cmake -DEXE=<mg_evidence> -DSTANDIN=<stand-in CLI> -DSRC=<tests/evidence/spend_stream> -DPLANT=<runner plant>
#       -DWORK=<dir> [-DGIT=<git>] -P spend_stream.cmake
# Prints `spend_stream: OK (<n> cases)`; ends with FATAL_ERROR naming every failing case.
foreach(v EXE STANDIN PLANT WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "spend_stream: -D${v} is required")
    endif()
endforeach()
if(NOT GIT)
    find_program(GIT git REQUIRED)
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
get_filename_component(EXT "${STANDIN}" EXT)
get_filename_component(TOOL_DIR "${EXE}" DIRECTORY)
set(CLI_NAME "midigenesis_studio_core${EXT}")
set(REC "docs/lab/engineering/rounds/round6/evidence-build.json")
set(CLOCK "2026-12-22T00:00:00Z")
set(failures "")
set(n_cases 0)

# ---- result helpers ----
# case_done(<name> <ok variable> <why>): count the case; a false <ok variable> adds "<name>: <why>" to the failures
function(case_done name okvar why)
    math(EXPR n "${n_cases} + 1")
    set(n_cases "${n}" PARENT_SCOPE)
    if(${okvar})
        message(STATUS "ok: ${name}")
    else()
        string(REPLACE ";" "," why "${why}")
        set(f "${failures}")
        list(APPEND f "${name}: ${why}")
        set(failures "${f}" PARENT_SCOPE)
        message(STATUS "FAIL: ${name}: ${why}")
    endif()
endfunction()
# ev(<prefix> <args...>): run mg_evidence; sets <prefix>_RC and <prefix>_OUT (stdout and stderr together)
function(ev prefix)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 600)
    set(${prefix}_RC "${rc}" PARENT_SCOPE)
    set(${prefix}_OUT "${so}${se}" PARENT_SCOPE)
endfunction()
function(listing dir out)
    file(GLOB_RECURSE l LIST_DIRECTORIES true RELATIVE "${dir}" "${dir}/*")
    list(SORT l)
    set(${out} "${l}" PARENT_SCOPE)
endfunction()
function(shas dir out)
    set(s "")
    foreach(f stream.json cap.json ledger.jsonl)
        file(SHA256 "${dir}/${f}" h)
        string(APPEND s "${f}=${h};")
    endforeach()
    set(${out} "${s}" PARENT_SCOPE)
endfunction()

# ---- planting helpers (as tests/evidence/run_preflight/run_preflight.cmake) ----
function(git_commit root msg)
    set(env ${CMAKE_COMMAND} -E env GIT_AUTHOR_NAME=planted GIT_AUTHOR_EMAIL=planted@example.invalid
        GIT_COMMITTER_NAME=planted GIT_COMMITTER_EMAIL=planted@example.invalid GIT_AUTHOR_DATE=2026-12-01T00:00:00Z
        GIT_COMMITTER_DATE=2026-12-01T00:00:00Z)
    if(NOT EXISTS "${root}/.git")
        execute_process(COMMAND ${env} "${GIT}" init -q "${root}" OUTPUT_QUIET ERROR_QUIET)
        execute_process(COMMAND "${GIT}" -C "${root}" config core.autocrlf false OUTPUT_QUIET ERROR_QUIET)
    endif()
    execute_process(COMMAND "${GIT}" -C "${root}" add -A RESULT_VARIABLE r1 OUTPUT_QUIET ERROR_QUIET)
    execute_process(COMMAND ${env} "${GIT}" -C "${root}" commit -q -m "${msg}" RESULT_VARIABLE r2 OUTPUT_QUIET ERROR_QUIET)
    if(NOT r1 EQUAL 0 OR NOT r2 EQUAL 0)
        message(FATAL_ERROR "spend_stream: git commit failed in ${root} (${r1} ${r2})")
    endif()
endfunction()
# plant(<case>): a planted root R committed once and a frozen bin B (stand-in CLI, version.json, copies of mg_evidence
# and mg_evidence_poll), the evidence-build record bound to HEAD; sets R, B, HEAD and TOOL (B's mg_evidence)
macro(plant case)
    set(R "${WORK}/${case}/root")
    set(B "${WORK}/${case}/bin")
    file(COPY "${PLANT}/repo/" DESTINATION "${R}")
    get_filename_component(_mg_repo "${PLANT}/../../../.." ABSOLUTE)
    set(_mg_list "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json")
    get_filename_component(_mg_list_dir "${R}/${_mg_list}" DIRECTORY)
    file(MAKE_DIRECTORY "${_mg_list_dir}")
    file(COPY_FILE "${_mg_repo}/${_mg_list}" "${R}/${_mg_list}")
    foreach(e e01 e02 e03)
        file(CONFIGURE OUTPUT "${R}/scripts/experiments/${e}/analysis.py"
             CONTENT "\"\"\"Planted analysis (spend stream test): no product call.\"\"\"\n\n\ndef analyze(ctx):\n    return {\"outcome\": \"not_run\", \"reason\": \"planted\"}\n"
             @ONLY NEWLINE_STYLE UNIX)
    endforeach()
    foreach(cfg release core-release)
        file(MAKE_DIRECTORY "${B}/${cfg}")
        file(COPY_FILE "${STANDIN}" "${B}/${cfg}/${CLI_NAME}")
        file(COPY_FILE "${PLANT}/version.json" "${B}/${cfg}/version.json")
    endforeach()
    file(COPY_FILE "${EXE}" "${B}/release/mg_evidence${EXT}")
    file(COPY_FILE "${TOOL_DIR}/mg_evidence_poll${EXT}" "${B}/release/mg_evidence_poll${EXT}")
    git_commit("${R}" planted)
    execute_process(COMMAND "${GIT}" -C "${R}" rev-parse HEAD OUTPUT_VARIABLE HEAD OUTPUT_STRIP_TRAILING_WHITESPACE)
    file(READ "${R}/${REC}" _t)
    string(JSON _t SET "${_t}" bin_root "\"${B}\"")
    string(JSON _t SET "${_t}" source_commit "\"${HEAD}\"")
    file(WRITE "${R}/${REC}" "${_t}\n")
    execute_process(COMMAND "${GIT}" -C "${R}" update-index --skip-worktree "${REC}" OUTPUT_QUIET ERROR_QUIET)
    file(GLOB _versions "${B}/*/version.json")
    foreach(_v IN LISTS _versions)
        file(READ "${_v}" _vt)
        string(JSON _vt SET "${_vt}" sourceCommit "\"${HEAD}\"")
        file(WRITE "${_v}" "${_vt}\n")
    endforeach()
    set(TOOL "${B}/release/mg_evidence${EXT}")
endmacro()

# ---- US1: create two streams; four parts differ ----
set(S "${WORK}/streams")
ev(A stream create --streams "${S}" --lane t1334-p1 --key-label key-4 --cap-usd 195.00 --approval "planted approval p1" --clock "${CLOCK}")
ev(B stream create --streams "${S}" --lane t1334-o --key-label key-5 --cap-usd 40 --approval "planted approval o" --clock "${CLOCK}")
set(ok TRUE)
set(why "")
if(NOT A_RC EQUAL 0 OR NOT B_RC EQUAL 0)
    set(ok FALSE)
    set(why "create exits ${A_RC} ${B_RC}: ${A_OUT}${B_OUT}")
else()
    foreach(lane t1334-p1 t1334-o)
        foreach(f stream.json cap.json ledger.jsonl)
            if(NOT EXISTS "${S}/${lane}/${f}")
                set(ok FALSE)
                string(APPEND why "${lane}/${f} missing; ")
            endif()
        endforeach()
    endforeach()
endif()
if(ok)
    foreach(id p1 o)
        set(lane "t1334-${id}")
        file(READ "${S}/${lane}/stream.json" st_${id})
        string(JSON key_${id} GET "${st_${id}}" key)
        string(JSON lock_${id} GET "${st_${id}}" run_lock)
        string(JSON ledger_${id} GET "${st_${id}}" ledger)
        file(READ "${S}/${lane}/cap.json" cap_${id})
        string(JSON capusd_${id} GET "${cap_${id}}" cap_usd)
        file(STRINGS "${S}/${lane}/ledger.jsonl" head_${id} LIMIT_COUNT 1)
        string(JSON gcap_${id} GET "${head_${id}}" global_cap_micros)
        file(SHA256 "${S}/${lane}/cap.json" capsha_${id})
    endforeach()
    # ledger file: one per stream folder (same name, different folders); cap file content differs; lock and key differ
    if(key_p1 STREQUAL key_o OR lock_p1 STREQUAL lock_o OR capsha_p1 STREQUAL capsha_o
       OR "${S}/t1334-p1/${ledger_p1}" STREQUAL "${S}/t1334-o/${ledger_o}")
        set(ok FALSE)
        string(APPEND why "two streams share a part (keys ${key_p1}/${key_o}, locks ${lock_p1}/${lock_o}); ")
    endif()
    if(NOT lock_p1 STREQUAL "MidiGenesisSpendStream-t1334-p1" OR NOT key_p1 STREQUAL "key-4")
        set(ok FALSE)
        string(APPEND why "p1 record is ${st_p1}; ")
    endif()
    if(NOT gcap_p1 EQUAL 195000000 OR NOT gcap_o EQUAL 40000000)
        set(ok FALSE)
        string(APPEND why "ledger caps ${gcap_p1} ${gcap_o}, cap files ${capusd_p1} ${capusd_o}; ")
    endif()
endif()
case_done(create_two ok "${why}")

listing("${S}" before)
ev(F stream create --streams "${S}" --lane p2 --key-label KEY-4 --cap-usd 10 --approval "planted approval p2" --clock "${CLOCK}")
listing("${S}" after)
set(ok TRUE)
if(NOT F_RC EQUAL 7 OR NOT F_OUT MATCHES "key_fenced" OR NOT F_OUT MATCHES "p1" OR NOT before STREQUAL after)
    set(ok FALSE)
endif()
case_done(fence ok "want exit 7 key_fenced naming p1 and no change, got exit ${F_RC}: ${F_OUT}")

shas("${S}/t1334-p1" s0)
ev(G stream create --streams "${S}" --lane t1334-p1 --key-label key-9 --cap-usd 999 --approval "planted approval again" --clock "${CLOCK}")
shas("${S}/t1334-p1" s1)
set(ok TRUE)
if(NOT G_RC EQUAL 7 OR NOT G_OUT MATCHES "exists" OR NOT s0 STREQUAL s1)
    set(ok FALSE)
endif()
case_done(again ok "want exit 7 exists and p1 unchanged, got exit ${G_RC}: ${G_OUT}")

set(FAKE "sk-ant-api03-FAKE-planted-not-real-0000000000")
listing("${S}" before)
ev(H stream create --streams "${S}" --lane p3 --key-label "${FAKE}" --cap-usd 10 --approval "planted approval p3" --clock "${CLOCK}")
listing("${S}" after)
set(ok TRUE)
if(NOT H_RC EQUAL 7 OR NOT H_OUT MATCHES "key_secret_like" OR H_OUT MATCHES "FAKE-planted" OR NOT before STREQUAL after)
    set(ok FALSE)
endif()
case_done(secret ok "want exit 7 key_secret_like, no echo, nothing written; got exit ${H_RC}: ${H_OUT}")

ev(SH stream show --streams "${S}" --json)
string(REGEX MATCHALL "\"lock\": \"free\"" frees "${SH_OUT}")
list(LENGTH frees nfree)
set(ok TRUE)
if(NOT SH_RC EQUAL 0 OR NOT nfree EQUAL 2 OR NOT SH_OUT MATCHES "\"lane\": \"t1334-p1\"" OR NOT SH_OUT MATCHES "\"lane\": \"t1334-o\""
   OR NOT SH_OUT MATCHES "\"remaining_micros\": 195000000")
    set(ok FALSE)
endif()
case_done(show ok "want both streams listed and free, got exit ${SH_RC}: ${SH_OUT}")

# ---- US3: the lock check ----
ev(LC stream lock-check --streams "${S}" --lane t1334-p1 --lane t1334-o --json)
set(ok TRUE)
foreach(k distinct_names exclusive independent)
    if(NOT LC_OUT MATCHES "\"${k}\": true")
        set(ok FALSE)
    endif()
endforeach()
if(NOT LC_RC EQUAL 0)
    set(ok FALSE)
endif()
case_done(lock_check ok "want distinct, exclusive and independent, got exit ${LC_RC}: ${LC_OUT}")

# ---- US2: the AC-1 planted failure, two lanes on one ledger ----
plant(shared)
set(SS "${WORK}/shared/streams")
ev(C1 stream create --streams "${SS}" --lane t1334-p1 --key-label key-4 --cap-usd 195 --approval "planted approval p1" --clock "${CLOCK}")
ev(C2 stream create --streams "${SS}" --lane t1334-o --key-label key-5 --cap-usd 40 --approval "planted approval o" --clock "${CLOCK}")
if(NOT C1_RC EQUAL 0 OR NOT C2_RC EQUAL 0)
    message(FATAL_ERROR "spend_stream: planting the shared streams failed: ${C1_OUT}${C2_OUT}")
endif()
file(SHA256 "${R}/scripts/experiments/frozen.json" FROZEN_SHA)
set(PR "${WORK}/shared/profiles")
function(stream_profile file lane key cap)
    file(WRITE "${file}" "{\"schema\": \"mg.evidence.run_profile/1\", \"kind\": \"rerun400\", \"run_id\": \"run-${lane}\", \"revision\": \"${HEAD}\", \"entries\": [\"E03\"], \"cap_usd\": ${cap}, \"approval\": \"planted approval\", \"lane\": \"${lane}\", \"stream\": \"${lane}\", \"key\": \"${key}\", \"lane_keys\": {\"t1334-p1\": \"key-4\", \"t1334-o\": \"key-5\"}, \"arm\": \"api\", \"tuning_input\": {\"path\": \"scripts/experiments/frozen.json\", \"sha256\": \"${FROZEN_SHA}\"}}\n")
endfunction()
stream_profile("${PR}/p1.json" t1334-p1 key-4 195)
stream_profile("${PR}/o.json" t1334-o key-5 40)
set(L1 "${SS}/t1334-p1/ledger.jsonl")
set(LO "${SS}/t1334-o/ledger.jsonl")
file(SHA256 "${L1}" l1_before)
execute_process(COMMAND "${TOOL}" run-preflight --root "${R}" --entry E03 --bin-root "${B}" --profile "${PR}/o.json"
                        --spend-journal "${L1}" --json RESULT_VARIABLE rc_o OUTPUT_VARIABLE out_o ERROR_VARIABLE err_o)
execute_process(COMMAND "${TOOL}" run-preflight --root "${R}" --entry E03 --bin-root "${B}" --profile "${PR}/p1.json"
                        --spend-journal "${L1}" --json RESULT_VARIABLE rc_p OUTPUT_VARIABLE out_p ERROR_VARIABLE err_p)
execute_process(COMMAND "${GIT}" -C "${R}" status --porcelain OUTPUT_VARIABLE st)
execute_process(COMMAND "${TOOL}" run --entry E03 --root "${R}" --bin-root "${B}" --profile "${PR}/o.json" --spend-journal "${L1}"
                        --out "${WORK}/shared/run_shared" --clock "${CLOCK}" RESULT_VARIABLE rc_r OUTPUT_VARIABLE out_r
                        ERROR_VARIABLE err_r TIMEOUT 600)
set(res_r "")
if(EXISTS "${WORK}/shared/run_shared/result.json")
    file(READ "${WORK}/shared/run_shared/result.json" res_r)
endif()
file(SHA256 "${L1}" l1_after)
set(ok TRUE)
if(NOT rc_o EQUAL 7 OR NOT out_o MATCHES "\"code\": \"stream_shared_ledger\"" OR NOT out_o MATCHES "lane t1334-o" OR NOT out_o MATCHES "p1")
    set(ok FALSE)
endif()
if(NOT rc_p EQUAL 0 OR NOT out_p MATCHES "\"step\": \"stream\"")
    set(ok FALSE)
endif()
# through `run`: refused by the preflight, before the analysis step (nothing sent); the ledger is untouched and the
# two preflights left the planted tree clean
if(NOT rc_r EQUAL 7 OR NOT "${out_r}${err_r}${res_r}" MATCHES "stream_shared_ledger"
   OR NOT l1_before STREQUAL l1_after OR NOT st STREQUAL "")
    set(ok FALSE)
endif()
case_done(shared_ledger ok "o: exit ${rc_o} ${out_o}; p1: exit ${rc_p} ${out_p}; run: exit ${rc_r} ${out_r}${err_r}; tree '${st}'")

# ---- US2: the other refusals of the stream step, and the old route ----
# preflight(<prefix> <profile> <ledger>): run-preflight of E03 by TOOL, the frozen copy in the bin root (any other
# mg_evidence is refused wrong_build before the stream step); sets <prefix>_RC and <prefix>_OUT (stdout and stderr)
macro(preflight prefix file ledger)
    execute_process(COMMAND "${TOOL}" run-preflight --root "${R}" --entry E03 --bin-root "${B}" --profile "${PR}/${file}"
                            --spend-journal "${ledger}" --json RESULT_VARIABLE ${prefix}_RC OUTPUT_VARIABLE ${prefix}_OUT
                            ERROR_VARIABLE ${prefix}_ERR TIMEOUT 600)
    string(APPEND ${prefix}_OUT "${${prefix}_ERR}")
endmacro()
stream_profile("${PR}/p1_cap.json" t1334-p1 key-4 196)
file(READ "${PR}/p1.json" text)
string(REPLACE "key-4" "key-6" other_key "${text}")
file(WRITE "${PR}/p1_key.json" "${other_key}")
string(REPLACE "\"stream\": \"t1334-p1\", " "" no_stream "${text}")
file(WRITE "${PR}/p1_no_stream.json" "${no_stream}")
preflight(CAP p1_cap.json "${L1}")
preflight(KEY p1_key.json "${L1}")
preflight(OLD p1_no_stream.json "${L1}")
file(SHA256 "${L1}" l1_after)
set(ok TRUE)
if(NOT CAP_RC EQUAL 7 OR NOT CAP_OUT MATCHES "\"code\": \"over_stream_cap\"" OR NOT KEY_RC EQUAL 7
   OR NOT KEY_OUT MATCHES "\"code\": \"stream_key_mismatch\"" OR NOT OLD_RC EQUAL 0 OR NOT OLD_OUT MATCHES "stream_unregistered: "
   OR OLD_OUT MATCHES "\"step\": \"stream\"" OR out_p MATCHES "stream_unregistered" OR NOT l1_before STREQUAL l1_after)
    set(ok FALSE)
endif()
case_done(refusals ok "cap: exit ${CAP_RC} ${CAP_OUT}; key: exit ${KEY_RC} ${KEY_OUT}; no stream: exit ${OLD_RC} ${OLD_OUT}")

# ---- US3: one run per stream, streams independent ----
set(HOLD "${TOOL}" stream hold --streams "${SS}" --lane t1334-p1 --)
# the planted entries with hashes that are not the root's, so no run-all can start an analysis
set(rows "")
foreach(id E01 E02 E03)
    list(APPEND rows "{\"id\": \"${id}\", \"depends_on\": [], \"cost\": \"offline\", \"entry_sha256\": \"planted\"}")
endforeach()
list(JOIN rows ", " rows)
file(WRITE "${WORK}/shared/registry.json" "{\"schema\": \"midigenesis.r6.evidence_registry.v1\", \"entries\": [${rows}]}\n")
foreach(id p1 o)
    set(ledger "${L1}")
    if(id STREQUAL "o")
        set(ledger "${LO}")
    endif()
    execute_process(COMMAND ${HOLD} "${TOOL}" run-all --root "${R}" --registry "${WORK}/shared/registry.json" --bin-root "${B}" --profile "${PR}/${id}.json" --spend-journal "${ledger}"
                            --out "${WORK}/shared/all_${id}" RESULT_VARIABLE rc_all_${id} OUTPUT_VARIABLE out_all_${id}
                    ERROR_VARIABLE err_all_${id} TIMEOUT 600)
endforeach()
set(ok TRUE)
if(NOT rc_all_p1 EQUAL 7 OR NOT "${out_all_p1}${err_all_p1}" MATCHES "stream_busy" OR EXISTS "${WORK}/shared/all_p1"
   OR "${out_all_o}${err_all_o}" MATCHES "stream_busy|stream_lock_")
    set(ok FALSE)
endif()
case_done(run_all_busy ok "p1: exit ${rc_all_p1} ${out_all_p1}${err_all_p1}; o: exit ${rc_all_o} ${out_all_o}${err_all_o}")

# a whole run-all: each entry is started through during.cmake, which first tries the second run-all and then runs the entry
set(ALL "${WORK}/shared/all_holds")
file(READ "${PR}/p1.json" text)
string(REPLACE "[\"E03\"]" "[\"E01\", \"E02\", \"E03\"]" text "${text}")
file(WRITE "${PR}/p1_all.json" "${text}")
file(COPY_FILE "${TOOL_DIR}/mg_repo_check${EXT}" "${B}/release/mg_repo_check${EXT}")  # run-all's own check for connections
execute_process(COMMAND "${TOOL}" registry write --root "${R}" --registry "${WORK}/shared/registry_all.json"
                RESULT_VARIABLE rc_w OUTPUT_VARIABLE out_w ERROR_VARIABLE err_w)
set(run_all "${TOOL}" run-all --root "${R}" --registry "${WORK}/shared/registry_all.json" --bin-root "${B}" --profile "${PR}/p1_all.json"
            --spend-journal "${L1}" --clock "${CLOCK}")
list(JOIN run_all "\" \"" run_all_q)
set(run_all_q "\"${run_all_q}\"")
file(WRITE "${WORK}/shared/during.cmake" "# the entry's own command: every argument after this script
set(args \"\")
set(at -1)
math(EXPR last \"\${CMAKE_ARGC} - 1\")
foreach(i RANGE \${last})
    if(at GREATER -1)
        list(APPEND args \"\${CMAKE_ARGV\${i}}\")
    elseif(CMAKE_ARGV\${i} STREQUAL \"-P\")
        set(at -2)
    elseif(at EQUAL -2)
        set(at \${i})
    endif()
endforeach()
list(FIND args --entry n)
math(EXPR n \"\${n} + 1\")
list(GET args \${n} entry)
execute_process(COMMAND ${run_all_q} --out \"${ALL}_second_\${entry}\"
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 600)
file(WRITE \"${WORK}/shared/second_\${entry}.txt\" \"exit \${rc} \${o}\${e}\")
execute_process(COMMAND \"${TOOL}\" \${args} RESULT_VARIABLE rc TIMEOUT 600)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR \"entry exit \${rc}\")
endif()
")
execute_process(COMMAND ${run_all} --out "${ALL}" --test-runner "[\"${CMAKE_COMMAND}\", \"-P\", \"${WORK}/shared/during.cmake\"]"
                RESULT_VARIABLE rc_a OUTPUT_VARIABLE out_a ERROR_VARIABLE err_a TIMEOUT 900)
set(ok TRUE)
set(why "registry: exit ${rc_w} ${out_w}${err_w}; run-all: exit ${rc_a} ${out_a}${err_a}")
foreach(id 01 02 03)  # E02 stops at its unvalidated method, before the stream step
    set(second "not tried")
    if(EXISTS "${WORK}/shared/second_E${id}.txt")
        file(READ "${WORK}/shared/second_E${id}.txt" second)
    endif()
    set(att "")
    if(EXISTS "${ALL}/E-${id}/attempts.jsonl")
        file(READ "${ALL}/E-${id}/attempts.jsonl" att)
    endif()
    if(NOT second MATCHES "^exit 7 .*stream_busy" OR EXISTS "${ALL}_second_E${id}" OR att STREQUAL ""
       OR (NOT id STREQUAL "02" AND NOT att MATCHES "\"step\": ?\"stream\""))
        set(ok FALSE)
        string(APPEND why "; E${id}: second run-all ${second}; attempts ${att}")
    endif()
endforeach()
ev(FREE stream show --streams "${SS}" --json)
string(REGEX MATCHALL "\"lock\": \"free\"" frees "${FREE_OUT}")
list(LENGTH frees nfree)
if(NOT nfree EQUAL 2)
    set(ok FALSE)
    string(APPEND why "; afterwards: ${FREE_OUT}")
endif()
case_done(run_all_holds ok "${why}")
execute_process(COMMAND ${HOLD} "${TOOL}" run --entry E03 --root "${R}" --bin-root "${B}" --profile "${PR}/p1.json"
                        --spend-journal "${L1}" --out "${WORK}/shared/run_busy" --clock "${CLOCK}"
                RESULT_VARIABLE rc_b OUTPUT_VARIABLE out_b ERROR_VARIABLE err_b TIMEOUT 600)
execute_process(COMMAND ${HOLD} "${TOOL}" stream hold --streams "${SS}" --lane t1334-p1 -- "${TOOL}" --version
                RESULT_VARIABLE rc_h OUTPUT_VARIABLE out_h ERROR_VARIABLE err_h TIMEOUT 600)
execute_process(COMMAND ${HOLD} "${TOOL}" run --entry E03 --root "${R}" --bin-root "${B}" --profile "${PR}/o.json"
                        --spend-journal "${LO}" --out "${WORK}/shared/run_o" --clock "${CLOCK}"
                RESULT_VARIABLE rc_i OUTPUT_VARIABLE out_i ERROR_VARIABLE err_i TIMEOUT 600)
set(ok TRUE)
if(NOT rc_b EQUAL 7 OR NOT "${out_b}${err_b}" MATCHES "stream_busy" OR EXISTS "${WORK}/shared/run_busy")
    set(ok FALSE)
endif()
if(NOT rc_h EQUAL 7 OR NOT "${out_h}${err_h}" MATCHES "stream_busy")
    set(ok FALSE)
endif()
set(att "")
if(EXISTS "${WORK}/shared/run_o/attempts.jsonl")
    file(READ "${WORK}/shared/run_o/attempts.jsonl" att)
endif()
if("${out_i}${err_i}" MATCHES "stream_busy|stream_lock_|stream_shared_ledger" OR NOT att MATCHES "\"step\": ?\"stream\"")
    set(ok FALSE)
endif()
case_done(busy ok "p1 run: exit ${rc_b} ${out_b}${err_b}; second holder: exit ${rc_h} ${out_h}${err_h}; o run: exit ${rc_i} ${out_i}${err_i}")

execute_process(COMMAND "${TOOL}" run --entry E03 --root "${R}" --bin-root "${B}" --profile "${PR}/p1.json" --spend-journal "${L1}"
                        --stream-held yes --out "${WORK}/shared/run_nh" --clock "${CLOCK}"
                RESULT_VARIABLE rc_n OUTPUT_VARIABLE out_n ERROR_VARIABLE err_n TIMEOUT 600)
execute_process(COMMAND ${HOLD} "${TOOL}" run --entry E03 --root "${R}" --bin-root "${B}" --profile "${PR}/p1.json"
                        --spend-journal "${L1}" --stream-held yes --out "${WORK}/shared/run_held" --clock "${CLOCK}"
                RESULT_VARIABLE rc_y OUTPUT_VARIABLE out_y ERROR_VARIABLE err_y TIMEOUT 600)
set(att "")
if(EXISTS "${WORK}/shared/run_held/attempts.jsonl")
    file(READ "${WORK}/shared/run_held/attempts.jsonl" att)
endif()
set(ok TRUE)
if(NOT rc_n EQUAL 7 OR NOT "${out_n}${err_n}" MATCHES "stream_lock_not_held" OR EXISTS "${WORK}/shared/run_nh")
    set(ok FALSE)
endif()
if("${out_y}${err_y}" MATCHES "stream_busy|stream_lock_" OR NOT att MATCHES "\"step\": ?\"stream\"")
    set(ok FALSE)
endif()
case_done(not_held ok "free: exit ${rc_n} ${out_n}${err_n}; held: exit ${rc_y} ${out_y}${err_y}")

list(LENGTH failures nf)
if(nf GREATER 0)
    string(REPLACE ";" "\n  " text "${failures}")
    message(FATAL_ERROR "spend_stream: FAIL (${nf} of ${n_cases} cases)\n  ${text}")
endif()
message("spend_stream: OK (${n_cases} cases)")
