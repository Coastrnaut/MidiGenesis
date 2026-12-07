# MG-840 (R6-264): shared helpers of the MG-652 process drivers (premerge_freshness.cmake, merge_order.cmake,
# spec_frozen.cmake): private scratch git repositories with planted ledgers, specs and branches, equal to the former
# Python helper tests/r6/process/planted.py, plus the case runner that runs `mg_ledger premerge` and compares exit code
# and normalized stdout of every case on a planted scratch repository with its fixture
# tests/r6/process/expected/<driver>/<case>.txt (MG-873: recorded right after the last differential run against the
# retired scripts/premerge_check.py; parity record in specs/873-*/parity.md; -DRECORD=ON rewrites them). Cases that run
# on the real repository (CWD = REPO) keep their expected exit codes and texts only. include() from a cmake -P driver
# that has set MG_LEDGER, REPO and SCRATCH. CMake only, offline (portable rule, owner 2026-12-04).
#
#   planted_repo(<dir>)                           git init -b main, core.autocrlf false, commit.gpgsign false
#   planted_git(<dir> <out> <args...>)            git in <dir>, stdout stripped; stops the driver on failure
#   planted_write(<dir> <rel> <text>)             LF bytes as given
#   planted_remove(<dir> <rel>)
#   planted_commit(<dir> <out> [<msg>])           add -A, commit --allow-empty, returns HEAD
#   planted_spec(<dir> <fid> <out> [<checklist>]) spec.md, plan.md, tasks.md, checklists/requirements.md
#   planted_feature(<out> <fid> <sp> [STATE s] [REV r] [NOTES json] [EXTRA ", \"k\": v"])  planted.feature() as JSON
#   planted_ledger(<dir> <features json, comma separated>)
#   planted_gated_repo(<dir> <fid> <out sp> <out rev>)
#   planted_case(<name> RC <want|want> [TEXTS t...] [NOTEXTS t...] [CWD dir] [FAST] ARGS <premerge args...>)
#   planted_report(<driver name>)                 writes <SCRATCH>/parity.md and fails the driver on any failed case
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER REPO SCRATCH)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "planted.cmake: -D${_v}= is required")
    endif()
endforeach()
get_filename_component(_planted_driver "${CMAKE_SCRIPT_MODE_FILE}" NAME_WE)
set(PLANTED_EXPECTED "${CMAKE_CURRENT_LIST_DIR}/expected/${_planted_driver}")
find_program(PLANTED_GIT NAMES git REQUIRED)

# planted.ENV: a fixed identity and no system git configuration for every git call and every tool run of the driver
# (the Python harness passed the same variables with env=ENV).
set(ENV{GIT_AUTHOR_NAME} planted)
set(ENV{GIT_AUTHOR_EMAIL} planted@example.invalid)
set(ENV{GIT_COMMITTER_NAME} planted)
set(ENV{GIT_COMMITTER_EMAIL} planted@example.invalid)
set(ENV{GIT_CONFIG_NOSYSTEM} 1)
set_property(GLOBAL PROPERTY PLANTED_ROWS "")
set_property(GLOBAL PROPERTY PLANTED_FAILURES "")

function(planted_git dir out)
    execute_process(COMMAND "${PLANTED_GIT}" ${ARGN} WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc
                    OUTPUT_VARIABLE o ERROR_VARIABLE e OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "planted: git ${ARGN} in ${dir} failed (${rc}): ${e}")
    endif()
    set(${out} "${o}" PARENT_SCOPE)
endfunction()

function(planted_repo dir)
    file(REMOVE_RECURSE "${dir}")
    file(MAKE_DIRECTORY "${dir}")
    planted_git("${dir}" o init -q -b main)
    planted_git("${dir}" o config core.autocrlf false)
    planted_git("${dir}" o config commit.gpgsign false)
endfunction()

function(planted_write dir rel text)
    file(WRITE "${dir}/${rel}" "${text}")
endfunction()

function(planted_remove dir rel)
    file(REMOVE "${dir}/${rel}")
endfunction()

function(planted_commit dir out)
    set(msg c)
    if(ARGC GREATER 2)
        set(msg "${ARGV2}")
    endif()
    planted_git("${dir}" o add -A)
    planted_git("${dir}" o commit -q --allow-empty -m "${msg}")
    planted_git("${dir}" head rev-parse HEAD)
    set(${out} "${head}" PARENT_SCOPE)
endfunction()

function(planted_spec dir fid out)
    set(checklist "- [x] CHK001 ok\n")
    if(ARGC GREATER 3)
        set(checklist "${ARGV3}")
    endif()
    string(SUBSTRING "${fid}" 3 -1 n)
    string(TOLOWER "${fid}" low)
    set(sp "specs/${n}-${low}-planted")
    planted_write("${dir}" "${sp}/spec.md" "# ${fid}\n\n- **FR-001**: planted.\n")
    planted_write("${dir}" "${sp}/plan.md" "# plan ${fid}\n")
    planted_write("${dir}" "${sp}/tasks.md" "- [x] T001 done\n")
    planted_write("${dir}" "${sp}/checklists/requirements.md" "${checklist}")
    set(${out} "${sp}" PARENT_SCOPE)
endfunction()

function(planted_feature out fid sp)
    cmake_parse_arguments(F "" "STATE;REV;NOTES;EXTRA" "" ${ARGN})
    if(NOT F_STATE)
        set(F_STATE pass)
    endif()
    set(rev null)
    if(F_REV)
        set(rev "\"${F_REV}\"")
    endif()
    if(F_STATE STREQUAL "pass")
        set(att 1)
        set(chk "[{\"name\": \"test-release\", \"run_id\": \"20261201T000000Z\", \"exit_code\": 0}]")
    else()
        set(att 0)
        set(chk "[]")
    endif()
    set(notes "[]")
    if(DEFINED F_NOTES)
        set(notes "${F_NOTES}")
    endif()
    set(${out} "{\"id\": \"${fid}\", \"state\": \"${F_STATE}\", \"spec_path\": \"${sp}\", \"source_revision\": ${rev}, \"attempts\": ${att}, \"checks\": ${chk}, \"notes\": ${notes}, \"started_utc\": null${F_EXTRA}}" PARENT_SCOPE)
endfunction()

function(planted_ledger dir features)
    planted_write("${dir}" ".autonomy/ledger.json" "{\"features\": [${features}]}\n")
endfunction()

function(planted_gated_repo dir fid out_sp out_rev)
    planted_repo("${dir}")
    planted_spec("${dir}" "${fid}" sp)
    planted_write("${dir}" "src/a.txt" "a\n")
    planted_commit("${dir}" rev feature)
    planted_feature(f "${fid}" "${sp}" REV "${rev}")
    planted_ledger("${dir}" "${f}")
    planted_commit("${dir}" o "ledger: record")
    set(${out_sp} "${sp}" PARENT_SCOPE)
    set(${out_rev} "${rev}" PARENT_SCOPE)
endfunction()

# finding lines of the output (code id path (detail))
function(_planted_defects out text)
    string(REGEX MATCHALL "(^|\n)(STALE|UNTICKED|FROZEN-DRIFT|AMENDMENT-UNREFERENCED|NO-REVISION) " m "${text}")
    list(LENGTH m n)
    set(${out} ${n} PARENT_SCOPE)
endfunction()

function(_planted_mask out text)
    string(REGEX REPLACE ", [0-9]+\\.[0-9] s\\)" ", x.x s)" text "${text}")
    string(REGEX REPLACE ", [0-9]+\\.[0-9] s\"" ", x.x s\"" text "${text}")
    set(${out} "${text}" PARENT_SCOPE)
endfunction()

# fixture form of a case: scratch and repository paths (plain, native and JSON-escaped) as @SCRATCH@ / @REPO@, every
# lower-case hex token of 7 or more characters (full and abbreviated commit ids; planted commits get new ids on every
# run) as @REV@, elapsed seconds as x.x
function(_planted_norm out text)
    _planted_mask(text "${text}")
    foreach(pair "${SCRATCH}=@SCRATCH@" "${REPO}=@REPO@")
        string(REGEX REPLACE "=@[A-Z]+@$" "" path "${pair}")
        string(REGEX MATCH "@[A-Z]+@$" ph "${pair}")
        file(TO_NATIVE_PATH "${path}" native)
        string(REPLACE "\\" "\\\\" json "${native}")
        string(REPLACE "/" "\\/" jsonfwd "${path}")
        foreach(form "${json}" "${native}" "${jsonfwd}" "${path}")
            string(REPLACE "${form}" "${ph}" text "${text}")
        endforeach()
    endforeach()
    set(hex7 "[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]*")
    foreach(pass 1 2)  # a token's trailing separator is consumed, so a directly following token needs a second pass
        string(REGEX REPLACE "(^|[^0-9A-Za-z_@])${hex7}([^0-9A-Za-z_]|$)" "\\1@REV@\\2" text "${text}")
    endforeach()
    set(${out} "${text}" PARENT_SCOPE)
endfunction()

# compares (or with RECORD writes) the fixture of case `name`; appends to `why` in the caller
function(_planted_fixture name rc out why_var)
    _planted_norm(n "${out}")
    set(got "exit ${rc}\n${n}")
    set(fx "${PLANTED_EXPECTED}/${name}.txt")
    set(why "${${why_var}}")
    if(RECORD)
        file(WRITE "${fx}" "${got}")
    elseif(NOT EXISTS "${fx}")
        string(APPEND why " fixture ${fx} missing (record with -DRECORD=ON)")
    else()
        file(READ "${fx}" want)
        string(REPLACE "\r\n" "\n" want "${want}")
        if(NOT got STREQUAL want)
            string(APPEND why " differs from the fixture ${fx}:\n--- mg_ledger\n${got}--- fixture\n${want}")
        endif()
    endif()
    set(${why_var} "${why}" PARENT_SCOPE)
endfunction()

function(planted_fail name why)
    message(STATUS "CASE ${name}: FAILED${why}")
    set_property(GLOBAL APPEND PROPERTY PLANTED_FAILURES "${name}")
endfunction()

function(planted_row name want rc nc fixture)
    string(REPLACE "|" " or " want "${want}")
    set_property(GLOBAL APPEND_STRING PROPERTY PLANTED_ROWS "| ${name} | ${want} | ${rc} | ${nc} | ${fixture} |\n")
endfunction()

# Runs `mg_ledger premerge <ARGS>` in CWD (default REPO); RC is the expected exit code ("0|1" allows either); every
# TEXTS entry must occur in stdout, no NOTEXTS entry may; FAST: under the 10 s hook limit (MG-842; wall clock and the
# printed seconds), scaled by the measured machine load (planted_load_budget below). A FAST case over its budget is timed
# again, up to 3 runs, and fails only when every run is over (best of 3).
# Outside the real repository (CWD other than REPO) exit code and normalized stdout must equal the case's fixture.
# Sets PLANTED_OUT in the caller to the mg_ledger stdout.
#
# Load-scaled budget (chore C8, 2026-12-06). The check starts about 55 git processes and reads the 4 MB ledger; with five
# agent builds and a gate on the machine it took 11-47 s although it takes about 4 s on a quiet one, so the best-of-3
# rule of 2026-12-05 (and RUN_SERIAL, which only holds this ctest run) was not enough. The budget is therefore the 10 s
# limit times the machine's current slowdown, measured right after the slow run: the time of 10 starts of
# `git rev-parse HEAD` (the check's own kind of work) over PLANTED_PROBE_QUIET_MS, their time on a quiet machine
# (205-235 ms measured on the development machine; 200 ms is used, so the factor errs low). The factor is never below 1:
# on a quiet machine the budget is exactly 10 s, and a check that got slower relative to git itself still fails.
set(PLANTED_PROBE_QUIET_MS 200)
set(PLANTED_LIMIT_MS 10000)

function(planted_load_budget out_ms)
    string(TIMESTAMP p0 "%s%f" UTC)
    foreach(i RANGE 1 10)
        execute_process(COMMAND "${PLANTED_GIT}" rev-parse HEAD WORKING_DIRECTORY "${REPO}" OUTPUT_QUIET ERROR_QUIET
                        TIMEOUT 120)
    endforeach()
    string(TIMESTAMP p1 "%s%f" UTC)
    math(EXPR probe "(${p1} - ${p0}) / 1000")
    set(budget ${PLANTED_LIMIT_MS})
    if(probe GREATER PLANTED_PROBE_QUIET_MS)
        math(EXPR budget "${PLANTED_LIMIT_MS} * ${probe} / ${PLANTED_PROBE_QUIET_MS}")
    endif()
    message("[timing] load probe: 10 git starts in ${probe} ms (quiet ${PLANTED_PROBE_QUIET_MS} ms), budget ${budget} ms")
    set(${out_ms} ${budget} PARENT_SCOPE)
endfunction()

function(planted_case name)
    cmake_parse_arguments(C "FAST" "RC;CWD" "TEXTS;NOTEXTS;ARGS" ${ARGN})
    if(NOT C_CWD)
        set(C_CWD "${REPO}")
    endif()
    foreach(attempt 1 2 3)
        string(TIMESTAMP t0 "%s%f" UTC)
        execute_process(COMMAND "${MG_LEDGER}" premerge ${C_ARGS} WORKING_DIRECTORY "${C_CWD}"
                        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
        string(TIMESTAMP t1 "%s%f" UTC)
        math(EXPR dt_ms "(${t1} - ${t0}) / 1000")
        math(EXPR dt "${dt_ms} / 1000")
        string(REPLACE "\r\n" "\n" out "${out}")
        set(printed_ms 0)
        if(out MATCHES ", ([0-9]+)\\.([0-9]) s[)\"]")
            math(EXPR printed_ms "${CMAKE_MATCH_1} * 1000 + ${CMAKE_MATCH_2} * 100")
        endif()
        set(budget_ms ${PLANTED_LIMIT_MS})
        if(C_FAST AND (dt_ms GREATER_EQUAL PLANTED_LIMIT_MS OR printed_ms GREATER_EQUAL PLANTED_LIMIT_MS))
            planted_load_budget(budget_ms)
        endif()
        set(slow FALSE)
        if(dt_ms GREATER_EQUAL budget_ms OR printed_ms GREATER_EQUAL budget_ms)
            set(slow TRUE)
        endif()
        if(NOT C_FAST OR NOT slow)
            break()
        endif()
        message("[timing] ${name}: ${dt_ms} ms (printed ${printed_ms} ms) on run ${attempt}, budget ${budget_ms} ms; "
                "timing again")
    endforeach()
    set(why "")
    if(NOT rc MATCHES "^(${C_RC})$")
        string(APPEND why " exit ${rc} (want ${C_RC})")
    endif()
    foreach(t IN LISTS C_TEXTS)
        string(FIND "${out}" "${t}" pos)
        if(pos EQUAL -1)
            string(APPEND why " text '${t}' missing")
        endif()
    endforeach()
    foreach(t IN LISTS C_NOTEXTS)
        string(FIND "${out}" "${t}" pos)
        if(NOT pos EQUAL -1)
            string(APPEND why " text '${t}' present")
        endif()
    endforeach()
    if(C_FAST)
        if(dt_ms GREATER_EQUAL budget_ms)
            string(APPEND why " took ${dt_ms} ms in 3 runs (want < ${budget_ms} ms, the 10 s limit scaled by load)")
        endif()
        if(printed_ms GREATER_EQUAL budget_ms)
            string(APPEND why " printed ${printed_ms} ms in 3 runs (want < ${budget_ms} ms, the 10 s limit scaled by load)")
        endif()
    endif()
    _planted_defects(nc "${out}")
    set(fixture "no (real repository)")
    if(NOT C_CWD STREQUAL REPO)
        _planted_fixture("${name}" "${rc}" "${out}" why)
        set(fixture "yes")
    endif()
    if(why STREQUAL "")
        message(STATUS "CASE ${name}: ok (exit ${rc}, ${dt} s)")
    else()
        planted_fail("${name}" "${why}\n${out}${err}")
    endif()
    planted_row("${name}" "${C_RC}" "${rc}" "${nc}" "${fixture}")
    set(PLANTED_OUT "${out}" PARENT_SCOPE)
endfunction()

function(planted_report driver)
    get_property(rows GLOBAL PROPERTY PLANTED_ROWS)
    get_property(fails GLOBAL PROPERTY PLANTED_FAILURES)
    file(WRITE "${SCRATCH}/parity.md"
        "| Case | Expected exit | mg_ledger exit | mg_ledger defect lines | Fixture |\n"
        "|---|---|---|---|---|\n${rows}")
    message(STATUS "parity table: ${SCRATCH}/parity.md\n${rows}")
    if(fails)
        message(FATAL_ERROR "${driver}: failed cases: ${fails}")
    endif()
    message(STATUS "${driver}: all cases passed")
endfunction()
