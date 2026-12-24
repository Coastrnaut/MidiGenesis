cmake_minimum_required(VERSION 3.25)
# MG-1350 backlog.cap_0064.ac01_check_capped_run_equal_uncapped_pref: mg_evidence cap-prefix on planted fullsong
# checkpoints written in the paid-run client's line format (settings, dispatch, answer, failed; mock-labelled, no prompt
# text, request ids or keys). `cmake -P` with -DEXE=<mg_evidence> -DWORK=<dir>. Starts no provider and opens no
# connection. Prints "cap prefix: OK" only when every case holds.
#   pass    an equal prefix passes (cap point 4, prefix 3); a cap at the first request passes with prefix 0; 1,000
#           dispatches pass inside the test timeout
#   fail    the AC-1 planted fault "a cap changing prompts before the cap point": a digest changed at position 2 fails
#           `differs` at position 2; a key changed fails `differs`; a capped run longer than the uncapped run, or an
#           uncapped run with its own cap inside the prefix, fails `longer`
#   refuse  no cap point, a non-cap stop, an unanswered last dispatch, seed differs, damaged line, missing final line
#           break, paused run, two settings lines, a key dispatched twice, no settings line, a tool-loop checkpoint and a
#           path under the sealed folder (named as text only, never created); nothing is written by the command
if(NOT EXE OR NOT WORK)
    message(FATAL_ERROR "usage: cmake -DEXE=<mg_evidence> -DWORK=<dir> -P cap_prefix.cmake")
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(failures "")

set(BASE "\"event\":\"settings\",\"schema\":\"mg.fullsong_checkpoint/1\",\"provider\":\"claude\",\"model\":\"claude-opus-5-5\",\"variant\":\"v1\",\"windows\":\"intro,verse,chorus\",\"mock\":\"yes\",\"brief_id\":\"b01\",\"seed\":\"7\"")
set(CAPPED_SETTINGS "{${BASE},\"song_cap_usd\":\"0.500000\",\"budget_profile_sha256\":\"0000000000000000000000000000000000000000000000000000000000000001\"}")
set(UNCAPPED_SETTINGS "{${BASE},\"song_cap_usd\":null,\"budget_profile_sha256\":null}")
string(REPLACE "\"seed\":\"7\"" "\"seed\":\"8\"" OTHER_SEED_SETTINGS "${UNCAPPED_SETTINGS}")
set(NO_FULLSONG_SETTINGS "{\"event\":\"settings\",\"provider\":\"claude\",\"mock\":\"yes\"}")

# the condition is one string here: evaluate it as code so its words become if() arguments
macro(check cond label)
    set(_check_ok FALSE)
    cmake_language(EVAL CODE "if(${cond})
set(_check_ok TRUE)
endif()")
    if(NOT _check_ok)
        list(APPEND failures "${label}")
        message("FAIL: ${label}")
    endif()
endmacro()

# One checkpoint. Items: "a:KEY:SEED" dispatch + answer; "c:KEY:SEED" dispatch + cap refusal (budget.over_allowance,
# not sent); "f:KEY:SEED" dispatch + provider error (sent); "r:KEY:SEED" dispatch + pause refusal (not sent, not a cap);
# "n:KEY:SEED" dispatch only; "d:KEY" dispatch without request_hash; "P" paused line; "S" a second settings line;
# "L" a loop_dispatch line; "X" a line that is not JSON. The request digest is the sha256 of SEED.
function(write_ckpt path settings)
    set(text "")
    if(NOT settings STREQUAL "")
        string(APPEND text "${settings}\n")
    endif()
    foreach(item IN LISTS ARGN)
        string(REPLACE ":" ";" parts "${item}")
        list(GET parts 0 kind)
        if(kind STREQUAL "P")
            string(APPEND text "{\"event\":\"paused\",\"key\":\"verse\",\"utc\":\"2026-12-22T00:00:00Z\"}\n")
            continue()
        elseif(kind STREQUAL "S")
            string(APPEND text "${settings}\n")
            continue()
        elseif(kind STREQUAL "L")
            string(APPEND text "{\"event\":\"loop_dispatch\",\"key\":\"intro#1\",\"utc\":\"2026-12-22T00:00:00Z\"}\n")
            continue()
        elseif(kind STREQUAL "X")
            string(APPEND text "this line is not json\n")
            continue()
        endif()
        list(GET parts 1 key)
        if(kind STREQUAL "d")
            string(APPEND text "{\"event\":\"dispatch\",\"key\":\"${key}\",\"utc\":\"2026-12-22T00:00:00Z\"}\n")
            continue()
        endif()
        list(GET parts 2 seed)
        string(SHA256 h "${seed}")
        string(APPEND text "{\"event\":\"dispatch\",\"key\":\"${key}\",\"request_hash\":\"${h}\",\"utc\":\"2026-12-22T00:00:00Z\"}\n")
        if(kind STREQUAL "a")
            string(APPEND text "{\"event\":\"answer\",\"key\":\"${key}\",\"request_hash\":\"${h}\",\"response\":{\"ok\":true}}\n")
        elseif(kind STREQUAL "c")
            string(APPEND text "{\"before_sending\":true,\"code\":\"budget.over_allowance\",\"event\":\"failed\",\"http_status\":0,\"key\":\"${key}\",\"provider\":\"claude\",\"utc\":\"2026-12-22T00:00:01Z\"}\n")
        elseif(kind STREQUAL "f")
            string(APPEND text "{\"before_sending\":false,\"code\":\"provider.http\",\"event\":\"failed\",\"http_status\":500,\"key\":\"${key}\",\"provider\":\"claude\",\"utc\":\"2026-12-22T00:00:01Z\"}\n")
        elseif(kind STREQUAL "r")
            string(APPEND text "{\"before_sending\":true,\"code\":\"real.paused\",\"event\":\"failed\",\"http_status\":0,\"key\":\"${key}\",\"provider\":\"claude\",\"utc\":\"2026-12-22T00:00:01Z\"}\n")
        endif()
    endforeach()
    file(WRITE "${path}" "${text}")
endfunction()

# Runs the check (with --json, then as text) and records RC, OUT, TEXT; fails a case when the command added a file.
function(ev name capped uncapped)
    file(GLOB_RECURSE before LIST_DIRECTORIES true "${WORK}/*")
    execute_process(COMMAND "${EXE}" cap-prefix --capped "${capped}" --uncapped "${uncapped}" --json
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    execute_process(COMMAND "${EXE}" cap-prefix --capped "${capped}" --uncapped "${uncapped}"
                    RESULT_VARIABLE trc OUTPUT_VARIABLE text ERROR_VARIABLE terr)
    file(GLOB_RECURSE after LIST_DIRECTORIES true "${WORK}/*")
    if(NOT "${before}" STREQUAL "${after}")
        set(failures "${failures};${name}: the command wrote a file" PARENT_SCOPE)
        message("FAIL: ${name}: the command wrote a file")
    endif()
    if(NOT "${rc}" STREQUAL "${trc}")
        set(failures "${failures};${name}: text and json exit codes differ" PARENT_SCOPE)
        message("FAIL: ${name}: text exit ${trc}, json exit ${rc}")
    endif()
    set(${name}_RC "${rc}" PARENT_SCOPE)
    set(${name}_OUT "${out}" PARENT_SCOPE)
    set(${name}_TEXT "${text}" PARENT_SCOPE)
    set(${name}_ERR "${terr}" PARENT_SCOPE)
endfunction()
function(result_field name var)
    string(JSON v ERROR_VARIABLE e GET "${${name}_OUT}" result ${ARGN})
    if(e)
        set(v "(missing)")
    endif()
    set(${var} "${v}" PARENT_SCOPE)
endfunction()
function(err_code name var)
    string(JSON code ERROR_VARIABLE e GET "${${name}_OUT}" error code)
    if(e)
        set(code "(no error envelope)")
    endif()
    set(${var} "${${name}_RC}|${code}" PARENT_SCOPE)
endfunction()

set(EQ "a:intro#1:h1;a:verse#1:h2;a:verse#2:h3")
set(UNCAPPED_7 "${EQ};a:chorus#1:h4;a:chorus#2:h5;a:verse#3:h6;a:outro#1:h7")
write_ckpt("${WORK}/uncapped.jsonl" "${UNCAPPED_SETTINGS}" ${UNCAPPED_7})

# --- pass: an equal prefix (acceptance 1.1) ---
write_ckpt("${WORK}/capped.jsonl" "${CAPPED_SETTINGS}" ${EQ} "c:chorus#1:h4")
ev(eq "${WORK}/capped.jsonl" "${WORK}/uncapped.jsonl")
result_field(eq v verdict)
result_field(eq cp cap_point)
result_field(eq px prefix)
result_field(eq un uncapped_dispatches)
result_field(eq cc cap_code)
result_field(eq mk mock)
check("eq_RC EQUAL 0 AND \"${v}|${cp}|${px}|${un}|${cc}|${mk}\" STREQUAL \"pass|4|3|7|budget.over_allowance|ON\""
      "equal pair passes with cap point 4, prefix 3 (got ${eq_RC} ${v}|${cp}|${px}|${un}|${cc}|${mk})")
check("\"${eq_TEXT}\" MATCHES \"^cap-prefix: pass cap_point=4 cap_code=budget.over_allowance prefix=3 uncapped=7 mock=yes\""
      "equal pair text report (got '${eq_TEXT}')")
string(FIND "${eq_OUT}${eq_TEXT}" "${WORK}" leak)
check("leak EQUAL -1" "the report names no path")

# --- fail: the AC-1 planted fault, a digest changed at position 2 before the cap point (acceptance 1.2) ---
write_ckpt("${WORK}/capped-digest.jsonl" "${CAPPED_SETTINGS}" "a:intro#1:h1;a:verse#1:h2-changed-by-cap;a:verse#2:h3;c:chorus#1:h4")
ev(dg "${WORK}/capped-digest.jsonl" "${WORK}/uncapped.jsonl")
result_field(dg v verdict)
result_field(dg c code)
result_field(dg p position)
result_field(dg ck capped key)
result_field(dg ch capped request_hash)
result_field(dg uh uncapped request_hash)
string(SHA256 want_ch "h2-changed-by-cap")
string(SHA256 want_uh "h2")
check("dg_RC EQUAL 5 AND \"${v}|${c}|${p}|${ck}\" STREQUAL \"fail|evidence.cap_prefix.differs|2|verse#1\""
      "a changed digest fails differs at position 2 (got ${dg_RC} ${v}|${c}|${p}|${ck})")
check("\"${ch}|${uh}\" STREQUAL \"${want_ch}|${want_uh}\"" "the differing digests are named per side")
check("\"${dg_TEXT}\" MATCHES \"^cap-prefix: fail evidence.cap_prefix.differs position=2\"" "differs text report (got '${dg_TEXT}')")

# --- fail: a key changed at position 2 (windows reordered; acceptance 1.3) ---
write_ckpt("${WORK}/capped-key.jsonl" "${CAPPED_SETTINGS}" "a:intro#1:h1;a:chorus#9:h2;a:verse#2:h3;c:chorus#1:h4")
ev(ky "${WORK}/capped-key.jsonl" "${WORK}/uncapped.jsonl")
result_field(ky c code)
result_field(ky p position)
result_field(ky ck capped key)
result_field(ky uk uncapped key)
check("ky_RC EQUAL 5 AND \"${c}|${p}|${ck}|${uk}\" STREQUAL \"evidence.cap_prefix.differs|2|chorus#9|verse#1\""
      "a changed key fails differs at position 2 naming both keys (got ${ky_RC} ${c}|${p}|${ck}|${uk})")

# --- fail: the capped prefix is longer than the uncapped run (acceptance 1.4, 2.3) ---
write_ckpt("${WORK}/uncapped-short.jsonl" "${UNCAPPED_SETTINGS}" ${EQ} "a:chorus#1:h4")
write_ckpt("${WORK}/capped-long.jsonl" "${CAPPED_SETTINGS}" ${EQ} "a:chorus#1:h4;a:chorus#2:h5;c:verse#3:h6")
ev(lg "${WORK}/capped-long.jsonl" "${WORK}/uncapped-short.jsonl")
err_code(lg r)
result_field(lg c code)
check("lg_RC EQUAL 5 AND \"${c}\" STREQUAL \"evidence.cap_prefix.longer\"" "a longer capped run fails longer (got ${lg_RC} ${c})")

# --- fail: the uncapped run hit its own cap inside the prefix ---
write_ckpt("${WORK}/uncapped-own-cap.jsonl" "${UNCAPPED_SETTINGS}" "a:intro#1:h1;c:verse#1:h2")
ev(oc "${WORK}/capped.jsonl" "${WORK}/uncapped-own-cap.jsonl")
result_field(oc c code)
check("oc_RC EQUAL 5 AND \"${c}\" STREQUAL \"evidence.cap_prefix.longer\"" "an uncapped run capped at 2 fails longer (got ${oc_RC} ${c})")

# --- pass: a cap at the first request, prefix 0 ---
write_ckpt("${WORK}/capped-first.jsonl" "${CAPPED_SETTINGS}" "c:intro#1:h1")
ev(fi "${WORK}/capped-first.jsonl" "${WORK}/uncapped.jsonl")
result_field(fi cp cap_point)
result_field(fi px prefix)
check("fi_RC EQUAL 0 AND \"${cp}|${px}\" STREQUAL \"1|0\"" "a cap at the first request passes with prefix 0 (got ${fi_RC} ${cp}|${px})")

# --- pass: 1,000 dispatches each (plan performance goal) ---
set(big "")
foreach(i RANGE 1 1000)
    list(APPEND big "a:w#${i}:s${i}")
endforeach()
write_ckpt("${WORK}/capped-1000.jsonl" "${CAPPED_SETTINGS}" ${big} "c:w#1001:s1001")
write_ckpt("${WORK}/uncapped-1000.jsonl" "${UNCAPPED_SETTINGS}" ${big} "a:w#1001:s1001")
ev(bg "${WORK}/capped-1000.jsonl" "${WORK}/uncapped-1000.jsonl")
result_field(bg px prefix)
check("bg_RC EQUAL 0 AND \"${px}\" STREQUAL \"1000\"" "1,000 equal dispatches pass (got ${bg_RC} ${px})")

# --- refusals (user story 2) ---
write_ckpt("${WORK}/capped-nocap.jsonl" "${CAPPED_SETTINGS}" ${EQ})
ev(nc "${WORK}/capped-nocap.jsonl" "${WORK}/uncapped.jsonl")
err_code(nc r)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.no_cap_point\"" "no cap point is refused (got ${r})")

write_ckpt("${WORK}/capped-pausestop.jsonl" "${CAPPED_SETTINGS}" ${EQ} "r:chorus#1:h4;f:chorus#2:h5")
ev(np "${WORK}/capped-pausestop.jsonl" "${WORK}/uncapped.jsonl")
err_code(np r)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.no_cap_point\"" "a non-cap stop is not a cap point (got ${r})")

write_ckpt("${WORK}/capped-inflight.jsonl" "${CAPPED_SETTINGS}" ${EQ} "n:chorus#1:h4")
ev(nf "${WORK}/capped-inflight.jsonl" "${WORK}/uncapped.jsonl")
err_code(nf r)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.no_cap_point\"" "an unanswered last dispatch is refused (got ${r})")

write_ckpt("${WORK}/uncapped-seed8.jsonl" "${OTHER_SEED_SETTINGS}" ${UNCAPPED_7})
ev(cm "${WORK}/capped.jsonl" "${WORK}/uncapped-seed8.jsonl")
err_code(cm r)
string(JSON msg ERROR_VARIABLE e GET "${cm_OUT}" error message)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.cell_mismatch\"" "a different seed is refused (got ${r})")
check("\"${msg}\" MATCHES \"seed\"" "the mismatch names the field (got '${msg}')")

write_ckpt("${WORK}/capped-damaged.jsonl" "${CAPPED_SETTINGS}" "a:intro#1:h1;X;c:verse#1:h2")
ev(dm "${WORK}/capped-damaged.jsonl" "${WORK}/uncapped.jsonl")
err_code(dm r)
string(JSON msg ERROR_VARIABLE e GET "${dm_OUT}" error message)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.damaged\"" "a damaged line is refused (got ${r})")
check("\"${msg}\" MATCHES \"capped-damaged.jsonl line 4\"" "the damaged line is named by file and line (got '${msg}')")

write_ckpt("${WORK}/capped-nohash.jsonl" "${CAPPED_SETTINGS}" "a:intro#1:h1;d:verse#1;c:verse#2:h3")
ev(nh "${WORK}/capped-nohash.jsonl" "${WORK}/uncapped.jsonl")
err_code(nh r)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.damaged\"" "a dispatch without a digest is refused (got ${r})")

file(READ "${WORK}/capped.jsonl" whole)
string(LENGTH "${whole}" n)
math(EXPR n "${n} - 1")
string(SUBSTRING "${whole}" 0 ${n} cut)
file(WRITE "${WORK}/capped-cut.jsonl" "${cut}")
ev(ct "${WORK}/capped-cut.jsonl" "${WORK}/uncapped.jsonl")
err_code(ct r)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.damaged\"" "a missing final line break is refused (got ${r})")

write_ckpt("${WORK}/capped-paused.jsonl" "${CAPPED_SETTINGS}" "a:intro#1:h1;P;c:verse#1:h2")
ev(pa "${WORK}/capped-paused.jsonl" "${WORK}/uncapped.jsonl")
err_code(pa r)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.resumed\"" "a paused run is refused (got ${r})")

write_ckpt("${WORK}/capped-twosettings.jsonl" "${CAPPED_SETTINGS}" "a:intro#1:h1;S;c:verse#1:h2")
ev(ts "${WORK}/capped-twosettings.jsonl" "${WORK}/uncapped.jsonl")
err_code(ts r)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.resumed\"" "two settings lines are refused (got ${r})")

write_ckpt("${WORK}/capped-twice.jsonl" "${CAPPED_SETTINGS}" "a:intro#1:h1;n:verse#1:h2;a:verse#1:h2;c:verse#2:h3")
ev(tw "${WORK}/capped-twice.jsonl" "${WORK}/uncapped.jsonl")
err_code(tw r)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.resumed\"" "a key dispatched twice is refused (got ${r})")

write_ckpt("${WORK}/capped-nosettings.jsonl" "" ${EQ} "c:chorus#1:h4")
ev(ns "${WORK}/capped-nosettings.jsonl" "${WORK}/uncapped.jsonl")
err_code(ns r)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.unsupported\"" "a checkpoint without settings is refused (got ${r})")

write_ckpt("${WORK}/uncapped-other.jsonl" "${NO_FULLSONG_SETTINGS}" ${UNCAPPED_7})
ev(ot "${WORK}/capped.jsonl" "${WORK}/uncapped-other.jsonl")
err_code(ot r)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.unsupported\"" "another command's checkpoint is refused (got ${r})")

write_ckpt("${WORK}/capped-loop.jsonl" "${CAPPED_SETTINGS}" "L;a:intro#1:h1;c:verse#1:h2")
ev(lp "${WORK}/capped-loop.jsonl" "${WORK}/uncapped.jsonl")
err_code(lp r)
check("\"${r}\" STREQUAL \"7|evidence.cap_prefix.unsupported\"" "a tool-loop checkpoint is refused (got ${r})")

# the sealed folder is named as text only; it is never created
set(sealed "${WORK}/r6-holdout/capped.jsonl")
ev(sh "${sealed}" "${WORK}/uncapped.jsonl")
err_code(sh r)
check("\"${r}\" MATCHES \"^7[|]evidence[.]refused[.]\"" "a sealed path is refused before any read (got ${r})")
check("NOT EXISTS \"${WORK}/r6-holdout\"" "the sealed folder was never created")

# usage and unreadable file
execute_process(COMMAND "${EXE}" cap-prefix --capped "${WORK}/capped.jsonl" --json RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
check("rc EQUAL 2" "a missing --uncapped is a usage error (got ${rc})")
ev(mi "${WORK}/no-such-file.jsonl" "${WORK}/uncapped.jsonl")
err_code(mi r)
check("\"${r}\" STREQUAL \"3|evidence.io.read\"" "an unreadable file exits 3 (got ${r})")

if(failures)
    message(FATAL_ERROR "cap prefix: FAILED (${failures})")
endif()
message("cap prefix: OK")
