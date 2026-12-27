cmake_minimum_required(VERSION 3.25)
# MG-1326 backlog.cap_0040.ac03_refuse_wall_time_copied_into_provider: mg_evidence job-timing record | check | show on
# planted marks files and planted job-timing.jsonl lines (no provider, no mock provider, no real run folder).
# `cmake -P` with -DEXE=<mg_evidence> -DWORK=<dir>. Prints "job timing: OK" only when every check holds.
#   check   one planted line per reason (provider time copied from the job total, twice; a call outside the job;
#           backwards marks; parts over the job; a source mismatch; a malformed line) is refused with its own reason,
#           exit 5; the honest line passes; an honest-only file exits 0; a missing file exits 7.
#   record  a copied record is refused (exit 5, evidence.job_timing.provider_copied) and nothing is written; an honest
#           record is appended once; the same job attempt again is refused as duplicate and the file is unchanged.
#           marks that contradict each other are refused with their reason; a second attempt, more jobs and a job cancelled
#           during a call are added and the first line stays byte for byte.
#   show    a refused line shows `refused: <reason>` and no numbers; a folder without the file is `timing: not_recorded`.
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(failures "")

macro(check_eq got want label)
    if(NOT "${got}" STREQUAL "${want}")
        list(APPEND failures "${label}")
        message("FAIL: ${label}: got '${got}', want '${want}'")
    endif()
endmacro()
function(check_match text regex label)
    if(NOT "${text}" MATCHES "${regex}")
        set(failures "${failures};${label}" PARENT_SCOPE)
        message("FAIL: ${label}")
    endif()
endfunction()
# Runs mg_evidence with the given words; sets <name>_RC, <name>_OUT (text) and <name>_CODE (error code from --json).
function(ev name)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_QUIET)
    execute_process(COMMAND "${EXE}" ${ARGN} --json RESULT_VARIABLE jrc OUTPUT_VARIABLE jout ERROR_QUIET)
    string(JSON code ERROR_VARIABLE e GET "${jout}" error code)
    if(e)
        set(code "-")
    endif()
    set(${name}_RC "${rc}" PARENT_SCOPE)
    set(${name}_OUT "${out}" PARENT_SCOPE)
    set(${name}_CODE "${code}" PARENT_SCOPE)
endfunction()
function(line_count file var)
    if(NOT EXISTS "${file}")
        set(${var} "absent" PARENT_SCOPE)
        return()
    endif()
    file(STRINGS "${file}" lines)
    list(LENGTH lines n)
    set(${var} "${n}" PARENT_SCOPE)
endfunction()

# ---- planted timing records (numbers follow from their marks; only the named fault differs) ----
set(S "\"schema\":\"mg.evidence.job_timing/1\",\"provider_mock\":false")
# honest: queue 300, provider 1200 (measured), write 50, job 1550
set(L_HONEST "{${S},\"job\":\"song-01\",\"attempt\":1,\"queue_entered_ms\":1000,\"started_ms\":1300,\"write_started_ms\":2500,\"ended_ms\":2550,\"ended\":\"written\",\"job_ms\":1550,\"queue_ms\":300,\"provider_source\":\"measured\",\"provider_first_send_ms\":1300,\"provider_last_answer_ms\":2500,\"provider_span_ms\":1200,\"provider_busy_ms\":1200,\"provider_calls\":1,\"write_ms\":50,\"other_ms\":0}")
# copied total, audit form: provider busy = job_ms although the job waited 300 ms and wrote 50 ms
set(L_COPIED_AUDIT "{${S},\"job\":\"song-02\",\"attempt\":1,\"queue_entered_ms\":1000,\"started_ms\":1300,\"write_started_ms\":2500,\"ended_ms\":2550,\"ended\":\"written\",\"job_ms\":1550,\"queue_ms\":300,\"provider_source\":\"audit_duration\",\"provider_first_send_ms\":null,\"provider_last_answer_ms\":null,\"provider_span_ms\":null,\"provider_busy_ms\":1550,\"provider_calls\":1,\"write_ms\":50,\"other_ms\":1200}")
# copied total, measured form: the provider interval is the whole job interval
set(L_COPIED_SPAN "{${S},\"job\":\"song-03\",\"attempt\":1,\"queue_entered_ms\":1000,\"started_ms\":1300,\"write_started_ms\":2500,\"ended_ms\":2550,\"ended\":\"written\",\"job_ms\":1550,\"queue_ms\":300,\"provider_source\":\"measured\",\"provider_first_send_ms\":1000,\"provider_last_answer_ms\":2550,\"provider_span_ms\":1550,\"provider_busy_ms\":1550,\"provider_calls\":1,\"write_ms\":50,\"other_ms\":-350}")
# the first send while the job is still queued
set(L_OUTSIDE "{${S},\"job\":\"song-04\",\"attempt\":1,\"queue_entered_ms\":1000,\"started_ms\":1300,\"write_started_ms\":2500,\"ended_ms\":2550,\"ended\":\"written\",\"job_ms\":1550,\"queue_ms\":300,\"provider_source\":\"measured\",\"provider_first_send_ms\":1100,\"provider_last_answer_ms\":2300,\"provider_span_ms\":1200,\"provider_busy_ms\":1200,\"provider_calls\":1,\"write_ms\":50,\"other_ms\":0}")
# started before it was queued
set(L_BACKWARDS "{${S},\"job\":\"song-05\",\"attempt\":1,\"queue_entered_ms\":1000,\"started_ms\":900,\"write_started_ms\":2500,\"ended_ms\":2550,\"ended\":\"written\",\"job_ms\":1550,\"queue_ms\":-100,\"provider_source\":\"measured\",\"provider_first_send_ms\":1300,\"provider_last_answer_ms\":2500,\"provider_span_ms\":1200,\"provider_busy_ms\":1200,\"provider_calls\":1,\"write_ms\":50,\"other_ms\":400}")
# queue 100 + span 750 + write 200 = 1050 over a 1000 ms job (the answer came after the write started)
set(L_PARTS "{${S},\"job\":\"song-06\",\"attempt\":1,\"queue_entered_ms\":0,\"started_ms\":100,\"write_started_ms\":800,\"ended_ms\":1000,\"ended\":\"written\",\"job_ms\":1000,\"queue_ms\":100,\"provider_source\":\"measured\",\"provider_first_send_ms\":150,\"provider_last_answer_ms\":900,\"provider_span_ms\":750,\"provider_busy_ms\":750,\"provider_calls\":1,\"write_ms\":200,\"other_ms\":-50}")
# `unavailable` with a provider number
set(L_MISMATCH "{${S},\"job\":\"song-08\",\"attempt\":1,\"queue_entered_ms\":1000,\"started_ms\":1100,\"write_started_ms\":2400,\"ended_ms\":2440,\"ended\":\"written\",\"job_ms\":1440,\"queue_ms\":100,\"provider_source\":\"unavailable\",\"provider_first_send_ms\":null,\"provider_last_answer_ms\":null,\"provider_span_ms\":null,\"provider_busy_ms\":400,\"provider_calls\":null,\"write_ms\":40,\"other_ms\":1300}")
# fields missing
set(L_MALFORMED "{\"schema\":\"mg.evidence.job_timing/1\",\"job\":\"song-07\",\"attempt\":1,\"job_ms\":1550}")

set(PLANTED "${WORK}/planted/job-timing.jsonl")
file(WRITE "${PLANTED}" "${L_HONEST}\n${L_COPIED_AUDIT}\n${L_COPIED_SPAN}\n${L_OUTSIDE}\n${L_BACKWARDS}\n${L_PARTS}\n${L_MISMATCH}\n${L_MALFORMED}\n")
set(HONEST_ONLY "${WORK}/honest/job-timing.jsonl")
file(WRITE "${HONEST_ONLY}" "${L_HONEST}\n")

# ---- check ----
ev(ck job-timing check --file "${PLANTED}")
check_eq("${ck_RC}" "5" "check: a file with refused lines exits 5")
string(REPLACE "\n" ";" ck_lines "${ck_OUT}")
check_eq("${ck_lines}"
         "1: ok;2: provider_copied;3: provider_copied;4: provider_outside_job;5: not_monotonic;6: parts_exceed_job;7: source_mismatch;8: malformed;job timing check: 1 ok, 7 refused;"
         "check: each planted line is refused with its own reason, the honest line passes")
ev(ho job-timing check --file "${HONEST_ONLY}")
check_eq("${ho_RC}|${ho_OUT}" "0|1: ok\njob timing check: 1 ok, 0 refused\n" "check: an honest-only file exits 0")
ev(mi job-timing check --file "${WORK}/no-such/job-timing.jsonl")
check_eq("${mi_RC}|${mi_CODE}" "7|evidence.job_timing.input" "check: a missing file exits 7")

# ---- record ----
set(HDR "{\"job\":\"song-01\",\"attempt\":1,\"provider_mock\":false,\"provider_called\":true}")
file(WRITE "${WORK}/marks/honest.jsonl"
     "${HDR}\n{\"mark\":\"queue_entered\",\"t_ms\":1000}\n{\"mark\":\"started\",\"t_ms\":1300}\n{\"mark\":\"provider_send\",\"t_ms\":1300}\n{\"mark\":\"provider_answer\",\"t_ms\":2500}\n{\"mark\":\"write_started\",\"t_ms\":2500}\n{\"mark\":\"written\",\"t_ms\":2550}\n")
# the planted fault in marks form: one audit duration as long as the whole job (queue 300, write 50)
file(WRITE "${WORK}/marks/copied.jsonl"
     "${HDR}\n{\"mark\":\"queue_entered\",\"t_ms\":1000}\n{\"mark\":\"started\",\"t_ms\":1300}\n{\"mark\":\"provider_call\",\"duration_ms\":1550}\n{\"mark\":\"write_started\",\"t_ms\":2500}\n{\"mark\":\"written\",\"t_ms\":2550}\n")
file(MAKE_DIRECTORY "${WORK}/run-a" "${WORK}/run-b" "${WORK}/run-empty")

ev(cp job-timing record --marks "${WORK}/marks/copied.jsonl" --run "${WORK}/run-b")
check_eq("${cp_RC}|${cp_CODE}" "5|evidence.job_timing.provider_copied" "record: a copied record is refused")
line_count("${WORK}/run-b/job-timing.jsonl" cp_n)
check_eq("${cp_n}" "absent" "record: nothing is written for a refused record")

execute_process(COMMAND "${EXE}" job-timing record --marks "${WORK}/marks/honest.jsonl" --run "${WORK}/run-a"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_QUIET)
check_eq("${rc}|${out}" "0|job timing: song-01 attempt 1 recorded (measured)\n" "record: the honest record is appended")
line_count("${WORK}/run-a/job-timing.jsonl" a_n)
check_eq("${a_n}" "1" "record: one line after the first record")
file(READ "${WORK}/run-a/job-timing.jsonl" before)
ev(du job-timing record --marks "${WORK}/marks/honest.jsonl" --run "${WORK}/run-a")
check_eq("${du_RC}|${du_CODE}" "5|evidence.job_timing.duplicate" "record: the same job attempt again is refused")
file(READ "${WORK}/run-a/job-timing.jsonl" after)
check_eq("${after}" "${before}" "record: a duplicate leaves the file unchanged")
ev(rc_ok job-timing check --file "${WORK}/run-a/job-timing.jsonl")
check_eq("${rc_ok_RC}" "0" "record: the recorded line passes check")
ev(nm job-timing record --marks "${WORK}/marks/none.jsonl" --run "${WORK}/run-a")
check_eq("${nm_RC}|${nm_CODE}" "7|evidence.job_timing.input" "record: a missing marks file exits 7")

# ---- record: marks that refuse, each with its own reason, and nothing written ----
file(WRITE "${WORK}/marks/attempt2.jsonl"
     "{\"job\":\"song-01\",\"attempt\":2,\"provider_mock\":false,\"provider_called\":true}\n{\"mark\":\"queue_entered\",\"t_ms\":5000}\n{\"mark\":\"started\",\"t_ms\":5000}\n{\"mark\":\"provider_send\",\"t_ms\":5000}\n{\"mark\":\"provider_answer\",\"t_ms\":5400}\n{\"mark\":\"write_started\",\"t_ms\":5400}\n{\"mark\":\"written\",\"t_ms\":5410}\n")
file(WRITE "${WORK}/marks/second.jsonl"
     "{\"job\":\"song-02\",\"attempt\":1,\"provider_mock\":false,\"provider_called\":true}\n{\"mark\":\"queue_entered\",\"t_ms\":0}\n{\"mark\":\"started\",\"t_ms\":100}\n{\"mark\":\"write_started\",\"t_ms\":860}\n{\"mark\":\"written\",\"t_ms\":900}\n")
file(WRITE "${WORK}/marks/mock.jsonl"
     "{\"job\":\"song-03\",\"attempt\":1,\"provider_mock\":true,\"provider_called\":true}\n{\"mark\":\"queue_entered\",\"t_ms\":0}\n{\"mark\":\"started\",\"t_ms\":100}\n{\"mark\":\"provider_send\",\"t_ms\":100}\n{\"mark\":\"provider_answer\",\"t_ms\":300}\n{\"mark\":\"write_started\",\"t_ms\":300}\n{\"mark\":\"written\",\"t_ms\":340}\n")
file(WRITE "${WORK}/marks/open.jsonl"
     "{\"job\":\"song-04\",\"attempt\":1,\"provider_mock\":false,\"provider_called\":true}\n{\"mark\":\"queue_entered\",\"t_ms\":0}\n{\"mark\":\"started\",\"t_ms\":100}\n{\"mark\":\"provider_send\",\"t_ms\":200}\n{\"mark\":\"cancelled\",\"t_ms\":700}\n")
file(WRITE "${WORK}/marks/cancelled.jsonl"
     "{\"job\":\"song-05\",\"attempt\":1,\"provider_mock\":false,\"provider_called\":true}\n{\"mark\":\"queue_entered\",\"t_ms\":0}\n{\"mark\":\"started\",\"t_ms\":100}\n{\"mark\":\"provider_send\",\"t_ms\":100}\n{\"mark\":\"provider_answer\",\"t_ms\":400}\n{\"mark\":\"cancelled\",\"t_ms\":450}\n")
file(WRITE "${WORK}/marks/open-written.jsonl"
     "{\"job\":\"song-06\",\"attempt\":1,\"provider_mock\":false,\"provider_called\":true}\n{\"mark\":\"queue_entered\",\"t_ms\":0}\n{\"mark\":\"started\",\"t_ms\":100}\n{\"mark\":\"provider_send\",\"t_ms\":200}\n{\"mark\":\"write_started\",\"t_ms\":600}\n{\"mark\":\"written\",\"t_ms\":700}\n")
file(WRITE "${WORK}/marks/two-open.jsonl"
     "{\"job\":\"song-06\",\"attempt\":1,\"provider_mock\":false,\"provider_called\":true}\n{\"mark\":\"queue_entered\",\"t_ms\":0}\n{\"mark\":\"started\",\"t_ms\":100}\n{\"mark\":\"provider_send\",\"t_ms\":200}\n{\"mark\":\"provider_send\",\"t_ms\":300}\n{\"mark\":\"cancelled\",\"t_ms\":700}\n")
file(WRITE "${WORK}/marks/pair.jsonl"
     "{\"job\":\"song-06\",\"attempt\":1,\"provider_mock\":false,\"provider_called\":true}\n{\"mark\":\"queue_entered\",\"t_ms\":1000}\n{\"mark\":\"started\",\"t_ms\":1200}\n{\"mark\":\"provider_send\",\"t_ms\":1300}\n{\"mark\":\"provider_answer\",\"t_ms\":1250}\n{\"mark\":\"provider_send\",\"t_ms\":1400}\n{\"mark\":\"provider_answer\",\"t_ms\":2000}\n{\"mark\":\"write_started\",\"t_ms\":2000}\n{\"mark\":\"written\",\"t_ms\":2100}\n")
file(WRITE "${WORK}/marks/late-answer.jsonl"
     "{\"job\":\"song-06\",\"attempt\":1,\"provider_mock\":false,\"provider_called\":true}\n{\"mark\":\"queue_entered\",\"t_ms\":0}\n{\"mark\":\"started\",\"t_ms\":100}\n{\"mark\":\"provider_send\",\"t_ms\":600}\n{\"mark\":\"provider_answer\",\"t_ms\":1100}\n{\"mark\":\"write_started\",\"t_ms\":900}\n{\"mark\":\"written\",\"t_ms\":1000}\n")
file(WRITE "${WORK}/marks/late-open.jsonl"
     "{\"job\":\"song-06\",\"attempt\":1,\"provider_mock\":false,\"provider_called\":true}\n{\"mark\":\"queue_entered\",\"t_ms\":0}\n{\"mark\":\"started\",\"t_ms\":100}\n{\"mark\":\"provider_send\",\"t_ms\":200}\n{\"mark\":\"provider_answer\",\"t_ms\":300}\n{\"mark\":\"provider_send\",\"t_ms\":800}\n{\"mark\":\"cancelled\",\"t_ms\":700}\n")
foreach(c IN ITEMS "pair|not_monotonic" "late-answer|provider_outside_job" "late-open|provider_outside_job" "open-written|malformed" "two-open|malformed")
    string(REPLACE "|" ";" c "${c}")
    list(GET c 0 name)
    list(GET c 1 reason)
    ev(rf job-timing record --marks "${WORK}/marks/${name}.jsonl" --run "${WORK}/run-b")
    check_eq("${rf_RC}|${rf_CODE}" "5|evidence.job_timing.${reason}" "record: ${name} is refused as ${reason}")
endforeach()
line_count("${WORK}/run-b/job-timing.jsonl" rf_n)
check_eq("${rf_n}" "absent" "record: nothing is written for refused marks")
execute_process(COMMAND "${EXE}" job-timing record --marks "${WORK}/marks/pair.jsonl" --run "${WORK}/run-b" --json OUTPUT_VARIABLE pair_out ERROR_QUIET)
check_match("${pair_out}" "provider call 1 has its answer \\(1250 ms\\) before its send \\(1300 ms\\)" "record: the refusal names the pair (got '${pair_out}')")

# ---- record: later attempts and jobs are added, earlier lines stay as written (FR-010) ----
foreach(name IN ITEMS attempt2 second mock open cancelled)
    execute_process(COMMAND "${EXE}" job-timing record --marks "${WORK}/marks/${name}.jsonl" --run "${WORK}/run-a" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
    check_eq("${rc}" "0" "record: ${name} is appended")
endforeach()
file(READ "${WORK}/run-a/job-timing.jsonl" all)
string(LENGTH "${before}" n)
string(SUBSTRING "${all}" 0 ${n} kept)
check_eq("${kept}" "${before}" "record: the first record is still there, byte for byte")
line_count("${WORK}/run-a/job-timing.jsonl" a_n)
check_eq("${a_n}" "6" "record: one line per job and attempt")
ev(all_ok job-timing check --file "${WORK}/run-a/job-timing.jsonl")
check_eq("${all_ok_RC}" "0" "record: every recorded line passes check")

# ---- show: unknown values are "-" with their source, and the totals count what is measured (FR-011) ----
execute_process(COMMAND "${EXE}" job-timing show --file "${WORK}/run-a" RESULT_VARIABLE rc OUTPUT_VARIABLE table ERROR_QUIET)
check_eq("${rc}" "0" "show: the recorded run")
foreach(row IN ITEMS
        "song-01 +1 +1550 +300 +1200 +1200 +50 +0 +measured +no"
        "song-01 +2 +410 +0 +400 +400 +10 +0 +measured +no"
        "song-02 +1 +900 +100 +- +- +40 +760 +unavailable +no"
        "song-03 +1 +340 +100 +200 +200 +40 +0 +measured +yes"
        "song-04 +1 +700 +100 +- +- +- +600 +open_call +no"
        "song-05 +1 +450 +100 +300 +300 +- +50 +measured +no"
        "total \\(measured\\) +4010 +600 +1900 +1900 +100 +1410 +unknown rows: 2 provider, 2 write. mock rows not counted: 1")
    check_match("${table}" "${row}" "show: the row '${row}' (got '${table}')")
endforeach()

# ---- show ----
ev(sh job-timing show --file "${PLANTED}")
check_eq("${sh_RC}" "0" "show: exit 0")
string(REPLACE "\n" ";" sh_lines "${sh_OUT}")
set(seen_copied "")
foreach(l IN LISTS sh_lines)
    if(l MATCHES "^song-02 ")
        set(seen_copied "${l}")
    endif()
endforeach()
check_match("${seen_copied}" "^song-02 +1 +- +refused: provider_copied$"
            "show: the copied record shows refused: provider_copied and no numbers (got '${seen_copied}')")
check_match("${sh_OUT}" "song-01    1        1550    300    1200      1200  50     0      measured        no"
            "show: the honest row shows each part in its own column")
check_match("${sh_OUT}" "song-07 +1 +- +refused: malformed" "show: a malformed line shows its reason")
check_match("${sh_OUT}" "total \\(measured\\) +1550 +300 +1200 +1200 +50 +0 +unknown rows: 0 provider"
            "show: the totals count only the passing record")
ev(ne job-timing show --file "${WORK}/run-empty")
check_eq("${ne_RC}|${ne_OUT}" "0|timing: not_recorded\n" "show: a run folder without the file is not_recorded")

if(failures)
    list(LENGTH failures n)
    message(FATAL_ERROR "job timing: ${n} check(s) failed")
endif()
message("job timing: OK")
