# MG-756 (R6-014) governance.r6_seam_contract_frozen (cmake -P). Checks that
#  1. contract: the sha256 of docs/lab/engineering/rounds/round6/contracts/seam-metrics.md equals the freeze record's
#     sha256 when there is no deviation, else the `new` hash of the last deviation; the deviation chain is verified
#     (entry 0's `old` is the frozen hash, entry k's `old` is entry k-1's `new`), every entry is complete (date,
#     recorded_utc, reason, old, new, e17_reference), its e17_reference names an existing repository file under
#     docs/lab/, and an entry recorded after a boundary-aware engine feature started needs approved_by "owner ..."
#     (red-team M8);
#  2. code (red-team B4): every file of the measure (the seam code, the melody line and pitched-track helpers, the
#     MG-753 cadence checker and the MG-736 notes_only key estimator) hashes (CR removed) to the value of the last
#     deviation that carries a `code` map, and that map names every required file; the last code-bearing deviation
#     also carries fixture_reports_sha256 (checked by core.r6_seam_metrics);
#  3. order (red-team M7): every engine feature (MG-760, MG-766) with specs/<NNN>-*/started.json has a started_utc
#     that is present, ISO-8601 UTC (Z or +00:00) and later than recorded_utc; where the git history is complete, the
#     commit that added that started.json is also later than recorded_utc;
#  4. held-out guard (red-team M1): no engine or compiler source (src/generators, include/midigenesis/generators,
#     src/mgl, include/midigenesis/mgl) refers to the seam metrics, the MG-753 cadence checker, the metric registry's
#     entry points or a "seam." id filter; in src/cli only the listed analysis commands do, with exactly the listed
#     counts. Engine use of the notes_only key estimator is recorded in the log, not refused (red-team M2: the
#     closing metrics are by_construction for MG-760).
# Self-test cases plant each failure (the count is printed). Usage: cmake -DROOT=<repo root> -P <this file>
cmake_minimum_required(VERSION 3.25)

if(NOT ROOT)
    message(FATAL_ERROR "seam_contract_frozen: pass -DROOT=<repo root>")
endif()
set(_contracts "${ROOT}/docs/lab/engineering/rounds/round6/contracts")
set(_failures 0)
set(_utc_re "^[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]T[0-9][0-9]:[0-9][0-9]:[0-9][0-9](\\.[0-9]+)?(Z|\\+00:00)$")

# The files of the measure (B4). A change to any of them needs a deviation entry with a new `code` map.
set(_code_files
    src/analysis/metric_seam.cpp
    include/midigenesis/analysis/seam_metrics.h
    src/analysis/metric_families.h
    src/analysis/metric_interval.cpp
    src/analysis/metric_pitch.cpp
    src/theory/checkers_harmony.cpp
    include/midigenesis/theory/checkers_harmony.h
    src/analysis/key_estimate.cpp
    include/midigenesis/analysis/key_estimate.h)

# Held-out guard patterns (M1). Engine and compiler sources may match none.
set(_engine_patterns
    "seam_metrics\\.h" "seamReport" "seamMetricIds" "computeSeamMetrics" "seamCadenceCounts" "\"seam\\.[a-z_]*\""
    "\"seam\"" "checkCadences" "checkers_harmony\\.h" "classifyCadence" "computeAllMetrics" "computeFamilyMetrics"
    "computeExtendedMetrics" "registryReport" "metric_registry\\.h" "registry_report\\.h")
# CLI sources: the seam and cadence-checker patterns, allowed only as listed (path|pattern|count|reason).
set(_cli_patterns
    "seam_metrics\\.h" "seamReport" "seamMetricIds" "computeSeamMetrics" "seamCadenceCounts" "\"seam\\.[a-z_]*\""
    "\"seam\"" "checkCadences" "checkers_harmony\\.h" "analyzeSeamsBlock")
set(_cli_allow
    "src/cli/main.cpp|seam_metrics\\.h|1|analyze --all prints the seam report (FR-007)"
    "src/cli/main.cpp|seamReport|2|analyze --all prints the seam report (FR-007)"
    "src/cli/studio/studio_theory.cpp|checkers_harmony\\.h|1|studio theory check runs the cadence checker (MG-757, analysis only)"
    "src/cli/studio/studio_theory.cpp|checkCadences|2|studio theory check runs the cadence checker and export-notes reads the chord-map phrase ends (MG-757, analysis only)"
    "src/cli/studio/studio_analyze_seams.cpp|seam_metrics\\.h|1|studio analyze --all prints the seam report (MG-891, analysis only)"
    "src/cli/studio/studio_analyze_seams.cpp|seamReport|2|studio analyze --all prints the seam report (MG-891, analysis only)"
    "src/cli/studio/studio_analyze_seams.cpp|analyzeSeamsBlock|1|the seams block wrapper, defined here (MG-891, analysis only)"
    "src/cli/studio/studio_album_export.cpp|analyzeSeamsBlock|2|cmdAnalyze declares the wrapper and calls it once under --all (MG-891, analysis only)")
# Engine and compiler sources allowed to match an engine pattern (path|pattern|count|reason).
set(_engine_allow
    "src/mgl/harmony.cpp|classifyCadence|1|MGL lint mgl.harm.cadence_mismatch compares a declared CADENCE goal with the declared romans (theory.h classifier on chord names, not the MG-753 realised-notes checker), it changes no note")

function(count_matches out pattern text)
    string(REGEX MATCHALL "${pattern}" _all "${text}")
    list(LENGTH _all _n)
    set(${out} ${_n} PARENT_SCOPE)
endfunction()

function(code_sha out path)
    file(READ "${path}" _t)
    string(REPLACE "\r" "" _t "${_t}")
    string(SHA256 _s "${_t}")
    set(${out} ${_s} PARENT_SCOPE)
endfunction()

# Sets <out> to "" when `started` (started_utc of an engine feature that has started.json) is in order.
function(start_verdict out feature started recorded)
    set(${out} "" PARENT_SCOPE)
    if(started STREQUAL "" OR started MATCHES "NOTFOUND")
        set(${out} "${feature} has started.json without a started_utc" PARENT_SCOPE)
        return()
    endif()
    if(NOT started MATCHES "${_utc_re}")
        set(${out} "${feature} started_utc '${started}' is not ISO-8601 UTC (Z or +00:00)" PARENT_SCOPE)
        return()
    endif()
    string(SUBSTRING "${started}" 0 19 _s)
    string(SUBSTRING "${recorded}" 0 19 _r)
    if(NOT _s STRGREATER _r)
        set(${out} "${feature} started at ${started}, not after the seam freeze ${recorded}" PARENT_SCOPE)
    endif()
endfunction()

# Sets <out> to "" when the freeze record text accepts contract hash `sha`, else to the reason. `first_start` is the
# earliest engine start ("" when none started); `root` is the repository root for e17_reference.
function(hash_verdict out sha frozen_text first_start root)
    string(JSON _schema ERROR_VARIABLE _e GET "${frozen_text}" schema)
    if(_e OR NOT _schema STREQUAL "midigenesis.r6.seam_contract_frozen.v1")
        set(${out} "freeze record schema missing or wrong" PARENT_SCOPE)
        return()
    endif()
    string(JSON _frozen GET "${frozen_text}" sha256)
    string(JSON _recorded ERROR_VARIABLE _e GET "${frozen_text}" recorded_utc)
    if(_e OR NOT _recorded MATCHES "${_utc_re}")
        set(${out} "freeze record recorded_utc missing or not ISO-8601 UTC" PARENT_SCOPE)
        return()
    endif()
    string(JSON _n LENGTH "${frozen_text}" deviations)
    set(_prev "${_frozen}")
    if(_n GREATER 0)
        math(EXPR _last "${_n} - 1")
        foreach(_i RANGE ${_last})
            foreach(_k date recorded_utc reason old new e17_reference)
                string(JSON _v ERROR_VARIABLE _e GET "${frozen_text}" deviations ${_i} ${_k})
                if(_e OR _v STREQUAL "")
                    set(${out} "deviation entry ${_i} lacks ${_k}" PARENT_SCOPE)
                    return()
                endif()
            endforeach()
            string(JSON _old GET "${frozen_text}" deviations ${_i} old)
            if(NOT _old STREQUAL _prev)
                set(${out} "deviation entry ${_i}: old ${_old} is not the previous hash ${_prev} (broken chain)" PARENT_SCOPE)
                return()
            endif()
            string(JSON _at GET "${frozen_text}" deviations ${_i} recorded_utc)
            if(NOT _at MATCHES "${_utc_re}")
                set(${out} "deviation entry ${_i}: recorded_utc '${_at}' is not ISO-8601 UTC" PARENT_SCOPE)
                return()
            endif()
            string(JSON _ref GET "${frozen_text}" deviations ${_i} e17_reference)
            string(REGEX MATCH "^[^ ]+" _refpath "${_ref}")
            if(NOT _refpath MATCHES "^docs/lab/" OR NOT EXISTS "${root}/${_refpath}")
                set(${out} "deviation entry ${_i}: e17_reference '${_refpath}' is not an existing file under docs/lab/" PARENT_SCOPE)
                return()
            endif()
            if(NOT first_start STREQUAL "")
                string(SUBSTRING "${_at}" 0 19 _a)
                string(SUBSTRING "${first_start}" 0 19 _f)
                if(_a STRGREATER _f)
                    string(JSON _ap ERROR_VARIABLE _e GET "${frozen_text}" deviations ${_i} approved_by)
                    if(_e OR NOT _ap MATCHES "^owner")
                        set(${out} "deviation entry ${_i} was recorded after an engine feature started and lacks owner approval" PARENT_SCOPE)
                        return()
                    endif()
                endif()
            endif()
            string(JSON _prev GET "${frozen_text}" deviations ${_i} new)
        endforeach()
    endif()
    if(sha STREQUAL _prev)
        set(${out} "" PARENT_SCOPE)
    else()
        set(${out} "contract sha256 ${sha} is not the accepted hash ${_prev} (frozen or last deviation's new)" PARENT_SCOPE)
    endif()
endfunction()

# Sets <out> to the accepted `code` map (JSON object text) of the freeze record: the last deviation that has one.
function(accepted_code out frozen_text)
    set(${out} "" PARENT_SCOPE)
    string(JSON _n LENGTH "${frozen_text}" deviations)
    if(_n EQUAL 0)
        return()
    endif()
    math(EXPR _last "${_n} - 1")
    foreach(_i RANGE ${_last})
        string(JSON _c ERROR_VARIABLE _e GET "${frozen_text}" deviations ${_i} code)
        if(NOT _e)
            string(JSON _fx ERROR_VARIABLE _e2 GET "${frozen_text}" deviations ${_i} fixture_reports_sha256)
            if(_e2 OR _fx STREQUAL "")
                set(_c "MISSING_FIXTURE_HASH")
            endif()
            set(${out} "${_c}" PARENT_SCOPE)
        endif()
    endforeach()
endfunction()

# Sets <out> to "" when file `rel` with hash `actual` matches the accepted code map, else the reason.
function(code_verdict out rel actual code_map)
    string(JSON _want ERROR_VARIABLE _e GET "${code_map}" "${rel}")
    if(_e)
        set(${out} "the freeze record's code map does not name ${rel}" PARENT_SCOPE)
    elseif(NOT _want STREQUAL actual)
        set(${out} "${rel} changed after the freeze (sha256 ${actual}, frozen ${_want}), a change to the measure needs a deviation entry with a new code map and fixture_reports_sha256" PARENT_SCOPE)
    else()
        set(${out} "" PARENT_SCOPE)
    endif()
endfunction()

# Sets <out> to the forbidden references in `text` of a source at `rel` (patterns, allow list "path|pattern|count|why").
function(guard_verdict out rel text patterns allow)
    set(_bad "")
    foreach(_pat IN LISTS patterns)
        count_matches(_n "${_pat}" "${text}")
        set(_allowed 0)
        foreach(_a IN LISTS allow)
            string(REPLACE "|" ";" _p "${_a}")
            list(GET _p 0 _ap)
            list(GET _p 1 _apat)
            list(GET _p 2 _acount)
            if(_ap STREQUAL rel AND _apat STREQUAL _pat)
                set(_allowed ${_acount})
            endif()
        endforeach()
        if(NOT _n EQUAL _allowed)
            list(APPEND _bad "${_pat} x${_n} (allowed ${_allowed})")
        endif()
    endforeach()
    set(${out} "${_bad}" PARENT_SCOPE)
endfunction()

# ---- the real files ----
file(READ "${_contracts}/seam-metrics.frozen.json" _frozen_text)
string(JSON _recorded GET "${_frozen_text}" recorded_utc)

# 3. order (engine starts first: the deviation approval rule needs the earliest start)
find_program(_git git)
set(_git_full OFF)
if(_git)
    execute_process(COMMAND "${_git}" -C "${ROOT}" rev-parse --is-shallow-repository OUTPUT_VARIABLE _sh RESULT_VARIABLE _shrc
                    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(_shrc EQUAL 0 AND _sh STREQUAL "false")
        set(_git_full ON)
    endif()
endif()
set(_first_start "")
string(JSON _nf LENGTH "${_frozen_text}" engine_features)
if(_nf LESS 2)
    message("FAIL engine_features must name MG-760 and MG-766")
    math(EXPR _failures "${_failures} + 1")
endif()
math(EXPR _lastf "${_nf} - 1")
foreach(_i RANGE ${_lastf})
    string(JSON _feat GET "${_frozen_text}" engine_features ${_i})
    string(SUBSTRING "${_feat}" 3 -1 _num)
    file(GLOB _dirs "${ROOT}/specs/${_num}-*")
    set(_has_start OFF)
    set(_started "")
    foreach(_d IN LISTS _dirs)
        if(EXISTS "${_d}/started.json")
            set(_has_start ON)
            set(_start_file "${_d}/started.json")
            file(READ "${_d}/started.json" _st)
            string(JSON _started ERROR_VARIABLE _e GET "${_st}" started_utc)
            if(_e)
                set(_started "")
            endif()
        endif()
    endforeach()
    if(NOT _has_start)
        message("${_feat}: not started")
        continue()
    endif()
    start_verdict(_why "${_feat}" "${_started}" "${_recorded}")
    if(_why)
        message("FAIL ${_why}")
        math(EXPR _failures "${_failures} + 1")
        continue()
    endif()
    if(_first_start STREQUAL "" OR _first_start STRGREATER _started)
        set(_first_start "${_started}")
    endif()
    message("${_feat}: started ${_started}, after the freeze")
    if(_git_full)
        file(RELATIVE_PATH _rel "${ROOT}" "${_start_file}")
        execute_process(COMMAND "${CMAKE_COMMAND}" -E env TZ=UTC "${_git}" -C "${ROOT}" log --diff-filter=A
                                --date=format-local:%Y-%m-%dT%H:%M:%SZ --format=%cd -- "${_rel}"
                        OUTPUT_VARIABLE _added OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        string(REGEX MATCH "[^\n]+$" _added "${_added}")
        if(NOT _added STREQUAL "")
            start_verdict(_why "${_feat} (git: commit adding started.json)" "${_added}" "${_recorded}")
            if(_why)
                message("FAIL ${_why}")
                math(EXPR _failures "${_failures} + 1")
            else()
                message("${_feat}: git cross-check ${_added}, after the freeze")
            endif()
        endif()
    else()
        message("${_feat}: git cross-check not possible (no git or a shallow clone)")
    endif()
endforeach()

# 1. contract hash and deviation chain
file(SHA256 "${_contracts}/seam-metrics.md" _sha)
hash_verdict(_why "${_sha}" "${_frozen_text}" "${_first_start}" "${ROOT}")
if(_why)
    message("FAIL ${_why}")
    math(EXPR _failures "${_failures} + 1")
else()
    string(JSON _n LENGTH "${_frozen_text}" deviations)
    message("seam contract sha256 ${_sha} accepted (deviation entries: ${_n}, chain verified)")
endif()

# 2. code of the measure
accepted_code(_code_map "${_frozen_text}")
if(_code_map STREQUAL "" OR _code_map STREQUAL "MISSING_FIXTURE_HASH")
    message("FAIL the freeze record has no code map with fixture_reports_sha256 (red-team B4)")
    math(EXPR _failures "${_failures} + 1")
else()
    foreach(_f IN LISTS _code_files)
        if(NOT EXISTS "${ROOT}/${_f}")
            message("FAIL code file ${_f} is missing")
            math(EXPR _failures "${_failures} + 1")
            continue()
        endif()
        code_sha(_cs "${ROOT}/${_f}")
        code_verdict(_why "${_f}" "${_cs}" "${_code_map}")
        if(_why)
            message("FAIL ${_why}")
            math(EXPR _failures "${_failures} + 1")
        endif()
    endforeach()
    list(LENGTH _code_files _ncode)
    message("seam measure code: ${_ncode} files match the freeze record")
endif()

# 4. held-out guard
set(_engine_files "")
foreach(_g "src/generators/*.cpp" "src/generators/*.h" "include/midigenesis/generators/*.h" "src/mgl/*.cpp" "src/mgl/*.h"
           "include/midigenesis/mgl/*.h")
    file(GLOB_RECURSE _m RELATIVE "${ROOT}" "${ROOT}/${_g}")
    list(APPEND _engine_files ${_m})
endforeach()
set(_key_users "")
foreach(_rel IN LISTS _engine_files)
    file(READ "${ROOT}/${_rel}" _text)
    guard_verdict(_bad "${_rel}" "${_text}" "${_engine_patterns}" "${_engine_allow}")
    if(_bad)
        message("FAIL ${_rel} refers to the seam metrics, the cadence checker or the metric registry: ${_bad}")
        math(EXPR _failures "${_failures} + 1")
    endif()
    if(_text MATCHES "estimateKey|key_estimate\\.h")
        list(APPEND _key_users "${_rel}")
    endif()
endforeach()
file(GLOB_RECURSE _cli_files RELATIVE "${ROOT}" "${ROOT}/src/cli/*.cpp" "${ROOT}/src/cli/*.h")
foreach(_rel IN LISTS _cli_files)
    file(READ "${ROOT}/${_rel}" _text)
    guard_verdict(_bad "${_rel}" "${_text}" "${_cli_patterns}" "${_cli_allow}")
    if(_bad)
        message("FAIL ${_rel} refers to the seam metrics or the cadence checker outside the listed uses: ${_bad}")
        math(EXPR _failures "${_failures} + 1")
    endif()
endforeach()
list(LENGTH _engine_files _ne)
list(LENGTH _cli_files _nc)
if(_key_users)
    message("record (M2): engine or compiler sources calling the notes_only key estimator: ${_key_users}")
else()
    message("record (M2): no engine or compiler source calls the key estimator")
endif()
message("held-out guard: ${_ne} engine/compiler sources, ${_nc} CLI sources scanned")

# ---- self-test cases ----
set(_cases 0)
macro(selftest cond msg)
    if(${cond})
        message("FAIL self-test: ${msg}")
        math(EXPR _failures "${_failures} + 1")
    endif()
    math(EXPR _cases "${_cases} + 1")
endmacro()
set(_ref "docs/lab/engineering/rounds/round6/contracts/seam-metrics.md")
set(_base [=[{"schema": "midigenesis.r6.seam_contract_frozen.v1", "sha256": "aaa", "recorded_utc": "2026-12-06T04:36:17Z", "deviations": []}]=])
hash_verdict(_w "bbb" "${_base}" "" "${ROOT}")
selftest("NOT _w" "a changed contract without a deviation entry was accepted")
hash_verdict(_w "aaa" "${_base}" "" "${ROOT}")
selftest("_w" "the unchanged contract was refused")
set(_dev [=[{"schema": "midigenesis.r6.seam_contract_frozen.v1", "sha256": "aaa", "recorded_utc": "2026-12-06T04:36:17Z", "deviations": [{"date": "2026-12-07", "recorded_utc": "2026-12-07T01:00:00Z", "reason": "test", "old": "aaa", "new": "bbb", "e17_reference": "REF"}]}]=])
string(REPLACE "REF" "${_ref}" _dev "${_dev}")
hash_verdict(_w "bbb" "${_dev}" "" "${ROOT}")
selftest("_w" "a change with a complete deviation entry was refused: ${_w}")
string(REPLACE "\"reason\": \"test\", " "" _devbad "${_dev}")
hash_verdict(_w "bbb" "${_devbad}" "" "${ROOT}")
selftest("NOT _w" "an incomplete deviation entry was accepted")
# M8: a broken chain (entry 1's old is not entry 0's new)
set(_chain [=[{"schema": "midigenesis.r6.seam_contract_frozen.v1", "sha256": "aaa", "recorded_utc": "2026-12-06T04:36:17Z", "deviations": [{"date": "2026-12-07", "recorded_utc": "2026-12-07T01:00:00Z", "reason": "a", "old": "aaa", "new": "bbb", "e17_reference": "REF"}, {"date": "2026-12-08", "recorded_utc": "2026-12-08T01:00:00Z", "reason": "b", "old": "zzz", "new": "ccc", "e17_reference": "REF"}]}]=])
string(REPLACE "REF" "${_ref}" _chain "${_chain}")
hash_verdict(_w "ccc" "${_chain}" "" "${ROOT}")
selftest("NOT _w" "a broken deviation chain was accepted")
string(REPLACE "\"old\": \"zzz\"" "\"old\": \"bbb\"" _chainok "${_chain}")
hash_verdict(_w "ccc" "${_chainok}" "" "${ROOT}")
selftest("_w" "an intact two-entry chain was refused: ${_w}")
# M8: the first entry's old must be the frozen hash
string(REPLACE "\"old\": \"aaa\"" "\"old\": \"xxx\"" _chainfirst "${_dev}")
hash_verdict(_w "bbb" "${_chainfirst}" "" "${ROOT}")
selftest("NOT _w" "a first deviation whose old is not the frozen hash was accepted")
# M8: e17_reference must name an existing file under docs/lab/
string(REPLACE "${_ref}" "docs/lab/no-such-e17-folder/deviations.md" _noref "${_dev}")
hash_verdict(_w "bbb" "${_noref}" "" "${ROOT}")
selftest("NOT _w" "a deviation whose e17_reference names no file was accepted")
# M8: an entry recorded after an engine started needs owner approval
hash_verdict(_w "bbb" "${_dev}" "2026-12-06T12:00:00Z" "${ROOT}")
selftest("NOT _w" "a deviation recorded after an engine started without owner approval was accepted")
string(REPLACE "\"reason\": \"test\"" "\"reason\": \"test\", \"approved_by\": \"owner 2026-12-07\"" _devown "${_dev}")
hash_verdict(_w "bbb" "${_devown}" "2026-12-06T12:00:00Z" "${ROOT}")
selftest("_w" "an owner-approved deviation after an engine start was refused: ${_w}")
# M8 (research condition C4): the real freeze record against MG-760's actual start (2026-12-06T06:25:12Z). Deviation 1
# was recorded at 08:17Z, after that start; the owner approved it on 2026-12-06, so the real record passes, and the same
# record with its approval replaced by a non-owner text must still fail (the rule itself is unchanged).
hash_verdict(_w "${_sha}" "${_frozen_text}" "2026-12-06T06:25:12Z" "${ROOT}")
selftest("_w" "the real owner-approved deviation 1 was refused against MG-760's start: ${_w}")
string(REGEX REPLACE "\"approved_by\": \"owner[^\"]*\"" "\"approved_by\": \"lead, approval pending\"" _unapproved "${_frozen_text}")
selftest("_unapproved STREQUAL _frozen_text" "the self-test could not strip the owner approval from the real record")
hash_verdict(_w "${_sha}" "${_unapproved}" "2026-12-06T06:25:12Z" "${ROOT}")
selftest("NOT _w" "the real deviation 1 without owner approval passed against MG-760's start")
# MG-885 seam deviation 2 (owner approval 2026-12-06, "approve both deviations"): the real record holds the two chained
# entries (the passing real-record case above covers both), and removing only deviation 2's owner approval must fail
# against MG-760's start (the M8 rule itself is unchanged).
string(JSON _ndev ERROR_VARIABLE _e LENGTH "${_frozen_text}" deviations)
selftest("NOT _ndev EQUAL 3" "the real freeze record does not hold exactly deviations 1, 2 and 3 (${_ndev})")
string(JSON _only2 ERROR_VARIABLE _e SET "${_frozen_text}" deviations 1 approved_by "\"lead, approval pending\"")
hash_verdict(_w "${_sha}" "${_only2}" "2026-12-06T06:25:12Z" "${ROOT}")
selftest("NOT _w" "the real deviation 2 without owner approval passed against MG-760's start")
# MG-890 seam deviation 3 (owner approval 2026-12-06T19:14Z, "Approve deviation 3"): removing only deviation 3's owner
# approval must fail against MG-760's start.
string(JSON _only3 ERROR_VARIABLE _e SET "${_frozen_text}" deviations 2 approved_by "\"lead, approval pending\"")
hash_verdict(_w "${_sha}" "${_only3}" "2026-12-06T06:25:12Z" "${ROOT}")
selftest("NOT _w" "the real deviation 3 without owner approval passed against MG-760's start")
# M7: engine start order and malformed times
start_verdict(_w "MG-760" "2026-12-01T00:00:00+00:00" "2026-12-06T04:36:17Z")
selftest("NOT _w" "an engine feature started before the freeze was accepted")
start_verdict(_w "MG-760" "" "2026-12-06T04:36:17Z")
selftest("NOT _w" "a started.json without started_utc was accepted")
start_verdict(_w "MG-760" "started-NOTFOUND" "2026-12-06T04:36:17Z")
selftest("NOT _w" "a NOTFOUND started_utc was accepted")
start_verdict(_w "MG-760" "2026-12-07T09:00:00-05:00" "2026-12-06T04:36:17Z")
selftest("NOT _w" "a non-UTC started_utc was accepted")
start_verdict(_w "MG-760" "next tuesday" "2026-12-06T04:36:17Z")
selftest("NOT _w" "an unparsable started_utc was accepted")
start_verdict(_w "MG-760" "2026-12-07T09:00:00Z" "2026-12-06T04:36:17Z")
selftest("_w" "an engine feature started after the freeze was refused")
# B4: a planted one-line change in each file of the measure fails the code check
if(NOT _code_map STREQUAL "" AND NOT _code_map STREQUAL "MISSING_FIXTURE_HASH")
    foreach(_f IN LISTS _code_files)
        if(EXISTS "${ROOT}/${_f}")
            file(READ "${ROOT}/${_f}" _t)
            string(REPLACE "\r" "" _t "${_t}")
            string(SHA256 _planted "${_t}// planted one-line change\n")
            code_verdict(_w "${_f}" "${_planted}" "${_code_map}")
            selftest("NOT _w" "a planted change in ${_f} passed the code check")
        endif()
    endforeach()
endif()
code_verdict(_w "src/analysis/new_seam_helper.cpp" "abc" [=[{"src/analysis/metric_seam.cpp": "abc"}]=])
selftest("NOT _w" "a file missing from the code map passed")
accepted_code(_w [=[{"deviations": [{"code": {"a": "b"}}]}]=])
selftest("NOT _w STREQUAL \"MISSING_FIXTURE_HASH\"" "a code map without fixture_reports_sha256 was accepted")
# M1: one planted hit per engine pattern, in an engine source
set(_hits
    "#include \"midigenesis/analysis/seam_metrics.h\"" "auto r = seamReport(c)" "for (auto& id : seamMetricIds())"
    "detail::computeSeamMetrics(c)" "if (seamCadenceCounts(s))" "pick(\"seam.closing_tonic\")" "computeFamilyMetrics(c, \"seam\")"
    "theory::checkCadences(c)" "#include \"midigenesis/theory/checkers_harmony.h\"" "theory::classifyCadence(a, b)"
    "auto all = analysis::computeAllMetrics(c)" "computeFamilyMetrics(c, fam)" "detail::computeExtendedMetrics(c)"
    "auto rep = registryReport(c)" "#include \"midigenesis/analysis/metric_registry.h\"" "#include \"midigenesis/analysis/registry_report.h\"")
list(LENGTH _hits _nh)
list(LENGTH _engine_patterns _np)
if(NOT _nh EQUAL _np)
    message("FAIL self-test: ${_np} engine patterns but ${_nh} planted hits")
    math(EXPR _failures "${_failures} + 1")
endif()
math(EXPR _lasth "${_nh} - 1")
foreach(_k RANGE ${_lasth})
    list(GET _hits ${_k} _h)
    list(GET _engine_patterns ${_k} _pat)
    guard_verdict(_w "src/generators/planted.cpp" "${_h}\n" "${_pat}" "")
    selftest("NOT _w" "planted engine hit ${_k} (${_h}) was not found")
endforeach()
# M1: a "seam." prefix filter
guard_verdict(_w "src/generators/planted.cpp" "if (id.rfind(\"seam.\", 0) == 0) keep(id);\n" "${_engine_patterns}" "")
selftest("NOT _w" "a seam. prefix filter in an engine was not found")
# M1: the compiler and the CLI
guard_verdict(_w "src/mgl/compiler.cpp" "auto r = analysis::seamReport(c);\n" "${_engine_patterns}" "${_engine_allow}")
selftest("NOT _w" "a seam call in the MGL compiler was not found")
guard_verdict(_w "src/cli/mgl_cli.cpp" "auto r = theory::checkCadences(c);\n" "${_cli_patterns}" "${_cli_allow}")
selftest("NOT _w" "a cadence checker call in a CLI generation command was not found")
# M1: an allowed CLI file with one use more than listed
file(READ "${ROOT}/src/cli/main.cpp" _main)
guard_verdict(_w "src/cli/main.cpp" "${_main}\nauto extra = analysis::seamReport(c);\n" "${_cli_patterns}" "${_cli_allow}")
selftest("NOT _w" "an extra seam call in an allowed CLI file was not found")
guard_verdict(_w "src/cli/main.cpp" "${_main}" "${_cli_patterns}" "${_cli_allow}")
selftest("_w" "the allowed CLI uses were refused: ${_w}")
# MG-891 (research condition 3): the studio analysis source with one planted extra seam use is refused; as is fails nothing.
file(READ "${ROOT}/src/cli/studio/studio_analyze_seams.cpp" _seams_src)
guard_verdict(_w "src/cli/studio/studio_analyze_seams.cpp" "${_seams_src}\nauto extra = analysis::seamReport(score);\n" "${_cli_patterns}" "${_cli_allow}")
selftest("NOT _w" "an extra seam call in studio_analyze_seams.cpp was not found")
guard_verdict(_w "src/cli/studio/studio_analyze_seams.cpp" "${_seams_src}" "${_cli_patterns}" "${_cli_allow}")
selftest("_w" "the allowed studio analyze seam uses were refused: ${_w}")
guard_verdict(_w "src/cli/studio/studio_commands.cpp" "#include \"midigenesis/analysis/seam_metrics.h\"\n" "${_cli_patterns}" "${_cli_allow}")
selftest("NOT _w" "a seam header in the snapshot source was not found")
guard_verdict(_w "src/cli/studio/studio_commands.cpp" "j[\"seams\"] = analyzeSeamsBlock(score);\n" "${_cli_patterns}" "${_cli_allow}")
selftest("NOT _w" "a seams wrapper call from the snapshot source was not found")
file(READ "${ROOT}/src/cli/studio/studio_album_export.cpp" _export_src)
guard_verdict(_w "src/cli/studio/studio_album_export.cpp" "${_export_src}\nauto extra = analyzeSeamsBlock(score);\n" "${_cli_patterns}" "${_cli_allow}")
selftest("NOT _w" "a second seams wrapper call in the analyze source was not found")

if(_failures GREATER 0)
    message(FATAL_ERROR "r6_seam_contract_frozen: ${_failures} failure(s)")
endif()
message("r6_seam_contract_frozen: OK (${_cases} self-test cases)")
