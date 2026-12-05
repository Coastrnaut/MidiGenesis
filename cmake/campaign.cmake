# MG-129 campaign runner as a CMake script (MG-864, R6-288): runs one `midigenesis campaign` invocation (start or
# resume), keeps its output and writes a measurement summary JSON.
#
#   Start:  cmake -DCONFIG=campaign.json -DDIR=out/camp [-DMAX_JOBS=N] -DOUT_DIR=meas -DLABEL=phase1 -P cmake/campaign.cmake
#   Resume: cmake -DRESUME=ON -DDIR=out/camp -DOUT_DIR=meas -DLABEL=phase2 -P cmake/campaign.cmake
#   Other options: -DEXE=<midigenesis program> (default: the first built one of build/windows-msvc/Release,
#   build/windows-msvc/Debug, build/windows-msvc-core/Release, build/windows-msvc-core/Debug), -DTIMEOUT=<s> (86400).
#
# Writes <OUT_DIR>/<LABEL>-stdout.log, <LABEL>-stderr.log and <LABEL>-summary.json. Everything reported is measured;
# nothing is estimated. The wall time is measured by this runner; process CPU times come from the engine's own
# campaign report (campaign_report.json, copied into the summary). Not measured any more (they need operating-system
# APIs or an extra tool): per-interval process CPU and working-set samples and nvidia-smi GPU readings. No network
# access, no downloads.
# Exit: the campaign's exit code; 1 when it was stopped at the timeout; 2 refused (nothing started).
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/perf_runner_common.cmake")
set(NAME campaign)
set(REPO "${PR_REPO_ROOT}")

pr_bool(RESUME "${RESUME}")
if(NOT DEFINED DIR OR DIR STREQUAL "")
    pr_refuse(${NAME} "DIR is required")
endif()
if(NOT RESUME AND (NOT DEFINED CONFIG OR CONFIG STREQUAL ""))
    pr_refuse(${NAME} "CONFIG is required unless RESUME=ON is given")
endif()
if(NOT DEFINED MAX_JOBS OR NOT MAX_JOBS MATCHES "^-?[0-9]+$")
    set(MAX_JOBS -1)
endif()
if(NOT DEFINED OUT_DIR OR OUT_DIR STREQUAL "")
    set(OUT_DIR ".")
endif()
if(NOT DEFINED LABEL OR LABEL STREQUAL "")
    set(LABEL campaign)
endif()
if(NOT DEFINED TIMEOUT OR NOT TIMEOUT MATCHES "^[0-9]+$")
    set(TIMEOUT 86400)
endif()
if(NOT DEFINED EXE OR EXE STREQUAL "")
    set(EXE "")
    foreach(c build/windows-msvc/Release build/windows-msvc/Debug build/windows-msvc-core/Release
            build/windows-msvc-core/Debug)
        if(EXISTS "${REPO}/${c}/midigenesis${PR_EXE_SUFFIX}")
            set(EXE "${REPO}/${c}/midigenesis${PR_EXE_SUFFIX}")
            break()
        endif()
    endforeach()
else()
    pr_abs(EXE "${REPO}")
endif()
if(EXE STREQUAL "" OR NOT EXISTS "${EXE}")
    pr_refuse(${NAME} "midigenesis program not found; build first or pass -DEXE=<path>")
endif()
pr_abs(DIR "${REPO}")
pr_abs(OUT_DIR "${REPO}")
if(NOT RESUME)
    pr_abs(CONFIG "${REPO}")
endif()
file(MAKE_DIRECTORY "${OUT_DIR}")

set(cli_args campaign)
if(RESUME)
    list(APPEND cli_args --resume "${DIR}")
else()
    list(APPEND cli_args "${CONFIG}" --dir "${DIR}")
endif()
if(MAX_JOBS GREATER_EQUAL 0)
    list(APPEND cli_args --max-jobs "${MAX_JOBS}")
endif()
set(stdout_log "${OUT_DIR}/${LABEL}-stdout.log")
set(stderr_log "${OUT_DIR}/${LABEL}-stderr.log")

pr_utc(started "%Y-%m-%dT%H:%M:%SZ")
pr_now_us(t0)
execute_process(COMMAND "${EXE}" ${cli_args} OUTPUT_FILE "${stdout_log}" ERROR_FILE "${stderr_log}"
    RESULT_VARIABLE rc TIMEOUT ${TIMEOUT})
pr_now_us(t1)
pr_seconds(wall ${t0} ${t1} 3)
pr_timed_out(stopped "${rc}")
pr_logical_processors(lp)

set(report_json null)
if(EXISTS "${DIR}/campaign_report.json")
    file(READ "${DIR}/campaign_report.json" cr)
    string(JSON _t ERROR_VARIABLE crerr TYPE "${cr}")
    if(NOT crerr)
        set(report_json "{}")
        foreach(k status stopReason jobsCompleted jobsTotal jobsRunThisSession resumed session totals)
            string(JSON v ERROR_VARIABLE kerr GET "${cr}" ${k})
            string(JSON vt ERROR_VARIABLE kerr2 TYPE "${cr}" ${k})
            if(kerr OR kerr2)
                set(v null)
            elseif(vt STREQUAL "STRING")
                pr_json_string(v "${v}")
            elseif(vt STREQUAL "BOOLEAN")
                if(v)
                    set(v true)
                else()
                    set(v false)
                endif()
            elseif(vt STREQUAL "NULL")
                set(v null)
            endif()
            string(JSON report_json SET "${report_json}" ${k} "${v}")
        endforeach()
    endif()
endif()

list(JOIN cli_args " " cli_text)
pr_json_string(j_cmd "midigenesis ${cli_text}")
pr_json_string(j_label "${LABEL}")
if(stopped)
    set(exit_json null)
    set(stop_note "The campaign was stopped at the runner timeout of ${TIMEOUT} s (${rc}); its exit code is unknown.")
else()
    set(exit_json "${rc}")
    set(stop_note "")
endif()
set(notes "\"All values are measured during this run; nothing is extrapolated.\", \"The wall time is measured by this runner from CMake timestamps; process CPU times are the engine's own measurement (campaignReport.totals).\", \"Not measured (they need operating-system APIs or an extra tool): per-interval process CPU and working-set samples and nvidia-smi GPU readings. The MidiGenesis engine does not use the GPU.\"")
if(NOT stop_note STREQUAL "")
    pr_json_string(j_stop "${stop_note}")
    string(APPEND notes ", ${j_stop}")
endif()
set(summary "{
  \"schema\": \"midigenesis.campaign-measurement\",
  \"label\": ${j_label},
  \"startedUtc\": \"${started}\",
  \"command\": ${j_cmd},
  \"exitCode\": ${exit_json},
  \"wallSecondsMeasuredByScript\": ${wall},
  \"logicalProcessors\": ${lp},
  \"campaignReport\": ${report_json},
  \"notes\": [${notes}]
}
")
string(JSON _check ERROR_VARIABLE jerr TYPE "${summary}" notes)
if(jerr)
    pr_say("${NAME}: internal error, summary is not valid JSON: ${jerr}")
    pr_exit(1)
endif()
set(summary_path "${OUT_DIR}/${LABEL}-summary.json")
file(WRITE "${summary_path}" "${summary}")
if(EXISTS "${stdout_log}")
    file(READ "${stdout_log}" so)
    string(REGEX REPLACE "\n$" "" so "${so}")
    if(NOT so STREQUAL "")
        pr_say("${so}")
    endif()
endif()
pr_say("measurement summary: ${summary_path}")
if(stopped)
    pr_say("wall_s=${wall} exit=timeout")
    pr_exit(1)
endif()
pr_say("wall_s=${wall} exit=${rc}")
pr_exit(${rc})
