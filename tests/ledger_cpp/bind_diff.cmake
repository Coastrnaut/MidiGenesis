# Expected-output harness for `mg_ledger bind` (MG-840, R6-264; MG-873; CTest governance.r6_ledger_cpp_bind_diff).
# Every case builds a scratch root (a copy of Spec Kit's .specify/ scripts, templates and memory, a planted ledger,
# planted plan documents and spec directories), binds it with `mg_ledger --root <root> bind ID` (MG_PYTHON set to the
# given interpreter for the vendored Spec Kit create step) and compares exit code, stdout, stderr and the files of the
# root with the case's fixture tests/ledger_cpp/expected/bind/<case>.txt (contract:
# specs/873-mg-873-retire-the-ledger-family-python-scripts-part-b/contracts/fixture-format.md). Normalization: each
# root path in its plain, forward-slash and JSON-escaped forms becomes @ROOT@, CRLF becomes LF, a newly written start
# time (cases marked MASK; MG_LEDGER_NOW fixes it) becomes @NOW@. Files: every file outside .specify/ and __pycache__/,
# with its SHA-256, except the files under specs/ other than started.json, which the vendored Spec Kit step writes from
# its templates and which are compared by name only.
#
# MG-873: until MG-873 the harness also ran scripts/speckit_feature.py on a second root and compared both; the
# fixtures were recorded right after the last green differential run (parity record in specs/873-*/parity.md).
# -DRECORD=ON rewrites the fixtures (the only way to update them). Without -DPYTHON the cases that start the Spec Kit
# create step are skipped. Covers what tests/r6/process/test_ledger_lint.py checked of the started.json rules (first
# bind wins, an existing ledger value is used). cmake -P; CMake only (portable rule, owner 2026-12-04).
# Off Windows the files block differs for files this harness plants: file(WRITE) is text mode on Windows (CRLF on disk)
# and binary elsewhere, so every case has a POSIX variant <case>.posix.txt recorded on Linux (fix round F2,
# tests/ledger_cpp/fixture-changes.md); the shared fixtures stay the Windows ones.
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> [-DPYTHON=<python for Spec Kit>] [-DRECORD=ON] [-DREPORT=<md>]
#   [-DEXPECTED=<fixture dir, default tests/ledger_cpp/expected/bind>]
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER REPO SCRATCH)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "bind_diff.cmake: -D${_v}= is required")
    endif()
endforeach()
set(_have_py OFF)
if(DEFINED PYTHON AND NOT "${PYTHON}" STREQUAL "" AND NOT "${PYTHON}" MATCHES "NOTFOUND$")
    set(_have_py ON)
endif()
# Off Windows only POSIX variants are recorded (-DRECORD=ON -DRECORD_SUFFIX=.posix); the shared fixtures are
# recorded on Windows and never change on another host (chore C47b-7).
if(DEFINED RECORD_SUFFIX AND NOT "${RECORD_SUFFIX}" STREQUAL "")
    if(NOT RECORD_SUFFIX STREQUAL ".posix" OR NOT RECORD OR CMAKE_HOST_WIN32)
        message(FATAL_ERROR "bind_diff.cmake: -DRECORD_SUFFIX=.posix needs -DRECORD=ON and a non-Windows host")
    endif()
else()
    set(RECORD_SUFFIX "")
    if(RECORD AND NOT CMAKE_HOST_WIN32)
        message(FATAL_ERROR "bind_diff.cmake: off Windows record POSIX variants only (-DRECORD_SUFFIX=.posix)")
    endif()
endif()
if(NOT DEFINED EXPECTED OR "${EXPECTED}" STREQUAL "")
    set(EXPECTED "${CMAKE_CURRENT_LIST_DIR}/expected/bind")
endif()
if(NOT DEFINED REPORT OR "${REPORT}" STREQUAL "")
    set(REPORT "${SCRATCH}/parity.md")
endif()
get_filename_component(MG_LEDGER "${MG_LEDGER}" ABSOLUTE)
set(FIXED_NOW "2026-12-05T06:07:08+00:00")
set(_ts_re "[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]T[0-9][0-9]:[0-9][0-9]:[0-9][0-9]\\+00:00")
set(_unset --unset=MG_LEDGER_PATH --unset=MG_PLAN_PATH --unset=MG_ID_MAP_PATH --unset=SPECIFY_INIT_DIR
    --unset=SPECIFY_FEATURE --unset=MG_LEDGER_NOW --unset=MG_PYTHON)
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")

set(_failures 0)
set(_rows "")
function(_mg_fail msg)
    message(STATUS "FAIL ${msg}")
    math(EXPR n "${_failures} + 1")
    set(_failures ${n} PARENT_SCOPE)
endfunction()

# ------------------------------------------------------------------------------------------------------- scratch roots
file(GLOB _spk_py "${REPO}/.specify/scripts/python/*.py")
function(_mg_root root)
    file(MAKE_DIRECTORY "${root}/.autonomy" "${root}/.specify/scripts/python")
    file(COPY ${_spk_py} DESTINATION "${root}/.specify/scripts/python")
    file(COPY "${REPO}/.specify/templates" "${REPO}/.specify/memory" DESTINATION "${root}/.specify")
    foreach(f init-options.json integration.json)
        if(EXISTS "${REPO}/.specify/${f}")
            file(COPY_FILE "${REPO}/.specify/${f}" "${root}/.specify/${f}")
        endif()
    endforeach()
endfunction()

function(_mg_ledger_file root features)
    file(WRITE "${root}/.autonomy/ledger.json" "{\n  \"current\": \"MG-001\",\n  \"features\": [${features}]\n}\n")
endfunction()

# rec(id slug started): one ledger record; started is a JSON literal
function(_mg_rec out id slug started)
    string(SUBSTRING "${id}" 3 3 num)
    set(r "{\"id\": \"${id}\", \"name\": \"Bind case ${id}\", \"slug\": \"${slug}\",")
    string(APPEND r " \"spec_path\": \"specs/${num}-${slug}\", \"state\": \"pending\", \"started_utc\": ${started}}")
    set(${out} "${r}" PARENT_SCOPE)
endfunction()

function(_mg_plans root)
    # an orphan dependency line before any heading, an em dash heading with trailing blanks (stripped), and a
    # four-digit id that the three-digit heading pattern refuses
    set(act [=[
# AutoCreator (bind fixture)

### Phase — Fixture

**Dependency:** MG-900. **Spec slug:** orphan-dep. **Scope:** a dependency line before any heading.

#### MG-900 — Other feature

**Dependency:** none. **Spec slug:** mg-900-other. **Scope:** s. **Acceptance:** a.

#### MG-902 — Plan feature em dash@BLANKS@

**Dependency:** MG-900. **Spec slug:** mg-902-plan-emdash. **Scope:** s. **Acceptance:** a.

#### MG-9031 - Not a three-digit id

**Dependency:** none. **Spec slug:** mg-9031-wrong. **Scope:** s.
]=])
    string(REPLACE "@BLANKS@" "   " act "${act}")
    file(WRITE "${root}/docs/lab/engineering/autocreator.md" "${act}")
    set(r "${root}/docs/lab/engineering/rounds")
    # round7 sorts after round10: the round10 entry of MG-903 wins, the round7 decoy of MG-902 loses to autocreator.md
    file(WRITE "${r}/round7/round7-plan.md" [=[
# Round 7 plan

#### MG-902 — Decoy

**Dependency:** none. **Spec slug:** mg-902-decoy. **Scope:** s.

#### MG-903 - Plan feature hyphen (round7)

**Dependency:** MG-902. **Spec slug:** mg-903-round7. **Scope:** s.
]=])
    file(WRITE "${r}/round10/round10-plan.md" [=[
# Round 10 plan

#### MG-903 - Plan feature hyphen

**Dependency:** MG-902. **Spec slug:** mg-903-plan-hyphen. **Scope:** s. **Acceptance:** a.
]=])
    # not a plan file (archive does not match round*/round*-plan.md)
    file(WRITE "${r}/archive/autocreator-round4.md" [=[
#### MG-998 — Archived

**Dependency:** none. **Spec slug:** mg-998-archived. **Scope:** s.
]=])
endfunction()

# a spec directory with spec.md (no create step), plan.md ("template" keeps "[FEATURE]", "filled" does not) and an
# optional started.json
function(_mg_specdir root rel plan_kind started_text)
    file(WRITE "${root}/${rel}/spec.md" "# Feature Specification: fixture\n")
    if(plan_kind STREQUAL "template")
        file(WRITE "${root}/${rel}/plan.md" "# Implementation Plan: [FEATURE]\n")
    elseif(plan_kind STREQUAL "filled")
        file(WRITE "${root}/${rel}/plan.md" "# Implementation Plan: fixture\n")
    endif()
    if(NOT started_text STREQUAL "")
        file(WRITE "${root}/${rel}/started.json" "${started_text}")
    endif()
endfunction()

# Plants case `name` into root.
function(_mg_setup name root)
    _mg_root("${root}")
    _mg_plans("${root}")
    _mg_rec(other MG-901 mg-901-ledger-hit null)
    if(name STREQUAL "ledger_hit" OR name STREQUAL "plan_fallback_emdash" OR name STREQUAL "plan_fallback_hyphen"
       OR name STREQUAL "unknown_id" OR name STREQUAL "unknown_archived_only")
        _mg_ledger_file("${root}" "${other}")
    elseif(name STREQUAL "nonascii_name")
        # a non-ASCII feature name in the create_new_feature.py command line (the wide popen path on Windows)
        set(r "{\"id\": \"MG-910\", \"name\": \"Café — naïve bind\", \"slug\": \"mg-910-nonascii\",")
        string(APPEND r " \"spec_path\": \"specs/910-mg-910-nonascii\", \"started_utc\": null}")
        _mg_ledger_file("${root}" "${other}, ${r}")
    elseif(name STREQUAL "started_kept")
        _mg_rec(r MG-904 mg-904-started-kept "\"2026-03-03T03:03:03+00:00\"")
        _mg_ledger_file("${root}" "${other}, ${r}")
        _mg_specdir("${root}" specs/904-mg-904-started-kept filled
            "{\n  \"id\": \"MG-904\",\n  \"started_utc\": \"2026-01-01T00:00:00+00:00\"\n}\n")
    elseif(name STREQUAL "started_from_record")
        _mg_rec(r MG-905 mg-905-from-record "\"2026-02-02T02:02:02+00:00\"")
        _mg_ledger_file("${root}" "${other}, ${r}")
        _mg_specdir("${root}" specs/905-mg-905-from-record template "")
    elseif(name STREQUAL "first_bind_wins")
        _mg_rec(r MG-906 mg-906-first-bind null)
        _mg_ledger_file("${root}" "${other}, ${r}")
        _mg_specdir("${root}" specs/906-mg-906-first-bind filled "")
    elseif(name STREQUAL "started_not_object")
        _mg_rec(r MG-907 mg-907-not-object "\"2026-04-04T04:04:04+00:00\"")
        _mg_ledger_file("${root}" "${other}, ${r}")
        _mg_specdir("${root}" specs/907-mg-907-not-object filled "[]\n")
    elseif(name STREQUAL "started_empty_value")
        _mg_rec(r MG-908 mg-908-empty-value "\"2026-05-05T05:05:05+00:00\"")
        _mg_ledger_file("${root}" "${other}, ${r}")
        _mg_specdir("${root}" specs/908-mg-908-empty-value filled "{\"id\": \"MG-908\", \"started_utc\": \"\"}\n")
    elseif(name STREQUAL "started_bad_json")
        _mg_rec(r MG-909 mg-909-bad-json null)
        _mg_ledger_file("${root}" "${other}, ${r}")
        _mg_specdir("${root}" specs/909-mg-909-bad-json filled "not json\n")
    else()
        message(FATAL_ERROR "bind_diff.cmake: unknown case ${name}")
    endif()
endfunction()

# the files block of a fixture: "<path>=<sha256|name>" lines, sorted (see the header)
function(_mg_files root mask out)
    file(GLOB_RECURSE files LIST_DIRECTORIES false RELATIVE "${root}" "${root}/*")
    list(FILTER files EXCLUDE REGEX "(^|/)__pycache__/")
    list(FILTER files EXCLUDE REGEX "^\\.specify/")
    list(SORT files)
    set(lines "")
    foreach(f IN LISTS files)
        if(f MATCHES "^specs/" AND NOT f MATCHES "(^|/)started\\.json$")
            string(APPEND lines "${f}=name\n")
        elseif(mask AND f MATCHES "(^|/)started\\.json$")
            file(READ "${root}/${f}" x)
            string(REGEX REPLACE "${_ts_re}" "@NOW@" x "${x}")
            string(SHA256 h "${x}")
            string(APPEND lines "${f}=${h}\n")
        else()
            file(SHA256 "${root}/${f}" h)
            string(APPEND lines "${f}=${h}\n")
        endif()
    endforeach()
    set(${out} "${lines}" PARENT_SCOPE)
endfunction()

# every file's SHA-256 (refusal cases: nothing may change)
function(_mg_tree root out_hashes)
    file(GLOB_RECURSE files LIST_DIRECTORIES false RELATIVE "${root}" "${root}/*")
    list(FILTER files EXCLUDE REGEX "(^|/)__pycache__/")
    list(SORT files)
    set(hashes "")
    foreach(f IN LISTS files)
        file(SHA256 "${root}/${f}" h)
        list(APPEND hashes "${f}=${h}")
    endforeach()
    set(${out_hashes} "${hashes}" PARENT_SCOPE)
endfunction()

function(_mg_norm root text out)
    file(TO_NATIVE_PATH "${root}" native)
    string(REPLACE "\\" "\\\\" json "${native}")
    string(REPLACE "/" "\\/" jsonfwd "${root}")
    set(t "${text}")
    string(REPLACE "${json}" "@ROOT@" t "${t}")
    string(REPLACE "${native}" "@ROOT@" t "${t}")
    string(REPLACE "${root}" "@ROOT@" t "${t}")
    string(REPLACE "\r\n" "\n" t "${t}")
    set(${out} "${t}" PARENT_SCOPE)
endfunction()

function(_mg_run_cpp root id rc_var out_var err_var)
    set(envs MG_LEDGER_NOW=${FIXED_NOW})
    if(_have_py)
        list(APPEND envs "MG_PYTHON=${PYTHON}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${_unset} ${envs} "${MG_LEDGER}" --root "${root}" bind ${id}
        WORKING_DIRECTORY "${root}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    _mg_norm("${root}" "${out}" out)
    _mg_norm("${root}" "${err}" err)
    # the fixed time is always announced when it is used; the fixtures hold the other stderr lines
    string(REGEX REPLACE "mg_ledger: warning: MG_LEDGER_NOW is set[^\n]*\n" "" err "${err}")
    set(${rc_var} "${rc}" PARENT_SCOPE)
    set(${out_var} "${out}" PARENT_SCOPE)
    set(${err_var} "${err}" PARENT_SCOPE)
endfunction()

# _mg_case(name id expected_rc mask needs_create LINES <line>... [ERR <stderr line>] [UNCHANGED] [SECOND <ledger json>])
# LINES: whole stdout lines mg_ledger must print (always checked; a ";" written as @SEMI@); UNCHANGED: no file may
# change; SECOND: the ledger features are replaced by this text and mg_ledger binds again (the start time of the
# first bind must stay). Then exit, stdout, stderr and files are compared with the fixture (or written with RECORD).
function(_mg_case name id expected_rc mask needs_create)
    cmake_parse_arguments(C "UNCHANGED" "ERR;SECOND" "LINES" ${ARGN})
    if(needs_create AND NOT _have_py)
        list(APPEND _rows
            "| ${name} | ${expected_rc} | skipped | skipped (Spec Kit create step needs Python) | - |")
        set(_rows "${_rows}" PARENT_SCOPE)
        return()
    endif()
    set(cpp "${SCRATCH}/${name}/root")
    _mg_setup(${name} "${cpp}")
    _mg_tree("${cpp}" before_hashes)
    _mg_run_cpp("${cpp}" ${id} crc cout cerr)
    set(verdict "SAME")
    set(nfiles 0)
    # expected values on mg_ledger
    if(NOT crc STREQUAL "${expected_rc}")
        _mg_fail("${name}: mg_ledger exit ${crc}, expected ${expected_rc}\n${cout}${cerr}")
        set(verdict "DIFF")
    endif()
    foreach(l IN LISTS C_LINES)
        string(REPLACE "@SEMI@" ";" l "${l}")  # a literal semicolon would split the CMake list
        string(FIND "\n${cout}" "\n${l}\n" pos)
        if(pos EQUAL -1)
            _mg_fail("${name}: mg_ledger stdout lacks the line '${l}':\n${cout}")
            set(verdict "DIFF")
        endif()
    endforeach()
    if(DEFINED C_ERR)
        if(NOT cerr STREQUAL "${C_ERR}\n")
            _mg_fail("${name}: mg_ledger stderr '${cerr}', expected '${C_ERR}'")
            set(verdict "DIFF")
        endif()
    elseif(NOT cerr STREQUAL "")
        _mg_fail("${name}: mg_ledger stderr not empty: ${cerr}")
        set(verdict "DIFF")
    endif()
    if(C_UNCHANGED)
        _mg_tree("${cpp}" after_hashes)
        if(NOT after_hashes STREQUAL before_hashes)
            _mg_fail("${name}: mg_ledger changed files although it refused")
            set(verdict "DIFF")
        endif()
        if(NOT cout STREQUAL "")
            _mg_fail("${name}: mg_ledger printed on stdout although it refused: ${cout}")
            set(verdict "DIFF")
        endif()
    endif()
    if(mask)
        string(FIND "\n${cout}" "\nstarted_utc ${FIXED_NOW}\n" pos)
        if(pos EQUAL -1)
            _mg_fail("${name}: mg_ledger did not use MG_LEDGER_NOW for the new start time:\n${cout}")
            set(verdict "DIFF")
        endif()
    endif()
    if(DEFINED C_SECOND)
        _mg_ledger_file("${cpp}" "${C_SECOND}")
        _mg_run_cpp("${cpp}" ${id} crc2 cout2 cerr2)
        if(NOT crc2 STREQUAL "0" OR NOT cout2 STREQUAL cout)
            _mg_fail("${name}: second mg_ledger bind differs from the first (first bind wins):\n${cout}---\n${cout2}")
            set(verdict "DIFF")
        endif()
    endif()

    # fixture: exit, stdout, stderr, files
    set(cmp_out "${cout}")
    if(mask)
        string(REGEX REPLACE "${_ts_re}" "@NOW@" cmp_out "${cmp_out}")
    endif()
    _mg_files("${cpp}" ${mask} files)
    string(REGEX MATCHALL "\n" _nl "${files}")
    list(LENGTH _nl nfiles)
    set(got "exit ${crc}\n--- stdout\n${cmp_out}--- stderr\n${cerr}--- files\n${files}")
    set(fx "${EXPECTED}/${name}.txt")
    if(NOT CMAKE_HOST_WIN32)  # POSIX variant <case>.posix.txt when it exists (chore C47b-7, see ledger_cases.cmake)
        string(REGEX REPLACE "\\.txt$" ".posix.txt" _posix_fixture "${fx}")
        if((RECORD AND RECORD_SUFFIX STREQUAL ".posix") OR (NOT RECORD AND EXISTS "${_posix_fixture}"))
            set(fx "${_posix_fixture}")
        endif()
    endif()
    if(RECORD)
        file(WRITE "${fx}" "${got}")
        set(verdict "${verdict} (recorded)")
    elseif(NOT EXISTS "${fx}")
        _mg_fail("${name}: fixture ${fx} missing (record with -DRECORD=ON)")
        set(verdict "DIFF")
    else()
        file(READ "${fx}" want)
        string(REPLACE "\r\n" "\n" want "${want}")
        if(NOT got STREQUAL want)
            _mg_fail("${name}: output differs from the fixture ${fx}\n--- mg_ledger\n${got}--- fixture\n${want}")
            set(verdict "DIFF")
        endif()
    endif()
    message(STATUS "case ${name}: expected ${expected_rc}, mg_ledger ${crc}: ${verdict}")
    list(APPEND _rows "| ${name} | ${expected_rc} | ${crc} | ${verdict} | ${nfiles} |")
    set(_rows "${_rows}" PARENT_SCOPE)
    set(_failures ${_failures} PARENT_SCOPE)
endfunction()

# ------------------------------------------------------------------------------------------------------------- cases
_mg_case(ledger_hit MG-901 0 ON ON LINES
    "setup_plan.py exit 0" "setup_tasks.py exit 0" "started_utc ${FIXED_NOW}" "bound specs/901-mg-901-ledger-hit")
_mg_case(plan_fallback_emdash MG-902 0 ON ON LINES
    "MG-902 is not in the ledger yet@SEMI@ binding from its plan entry (specs/902-mg-902-plan-emdash)"
    "bound specs/902-mg-902-plan-emdash")
_mg_case(plan_fallback_hyphen MG-903 0 ON ON LINES
    "MG-903 is not in the ledger yet@SEMI@ binding from its plan entry (specs/903-mg-903-plan-hyphen)"
    "bound specs/903-mg-903-plan-hyphen")
_mg_case(nonascii_name MG-910 0 ON ON LINES "bound specs/910-mg-910-nonascii")
_mg_case(unknown_id MG-999 2 OFF OFF UNCHANGED ERR "unknown feature MG-999: not in the ledger or any plan")
_mg_case(unknown_archived_only MG-998 2 OFF OFF UNCHANGED ERR "unknown feature MG-998: not in the ledger or any plan")
_mg_case(started_kept MG-904 0 OFF OFF LINES
    "started_utc 2026-01-01T00:00:00+00:00" "bound specs/904-mg-904-started-kept")
_mg_case(started_from_record MG-905 0 OFF OFF LINES
    "started_utc 2026-02-02T02:02:02+00:00" "bound specs/905-mg-905-from-record")
_mg_rec(_r901 MG-901 mg-901-ledger-hit null)
_mg_rec(_r906 MG-906 mg-906-first-bind "\"2030-01-01T00:00:00+00:00\"")
_mg_case(first_bind_wins MG-906 0 ON OFF SECOND "${_r901}, ${_r906}" LINES
    "started_utc ${FIXED_NOW}" "bound specs/906-mg-906-first-bind")
_mg_case(started_not_object MG-907 0 OFF OFF LINES "started_utc 2026-04-04T04:04:04+00:00")
_mg_case(started_empty_value MG-908 0 OFF OFF LINES "started_utc 2026-05-05T05:05:05+00:00")
_mg_case(started_bad_json MG-909 0 ON OFF LINES "started_utc ${FIXED_NOW}")

# ------------------------------------------------------------------------------------------------------ cutover_docs
# Cutover check (plan US5 1, 3): CLAUDE.md's ledger, ledger-views (evidence, owner-review), wording, Spec Kit binding
# and checklist lines name
# no file under scripts/ (they name mg_ledger), and CLAUDE.md, CONTRIBUTING.md and docs/guides/build.md name no file
# this feature deleted.
function(cutover_docs)
    set(fails 0)
    file(STRINGS "${REPO}/CLAUDE.md" claude)
    set(seen 0)
    foreach(line IN LISTS claude)
        # The patterns follow CLAUDE.md as rewritten by owner decision 97 (26e10115a): the views line and the binding line
        # were reworded there ("The generated ledger views (", "bind the MG id with"); still five lines.
        if(line MATCHES "^Execution ledger:|The generated ledger views [(]|wording note [(]|bind the MG id with|refuses unchecked items")
            math(EXPR seen "${seen} + 1")
            if(line MATCHES "scripts/")
                message(STATUS "FAIL cutover_docs: CLAUDE.md ledger line names a scripts/ file: ${line}")
                math(EXPR fails "${fails} + 1")
            endif()
            if(NOT line MATCHES "mg_ledger")
                message(STATUS "FAIL cutover_docs: CLAUDE.md ledger line does not name mg_ledger: ${line}")
                math(EXPR fails "${fails} + 1")
            endif()
        endif()
    endforeach()
    if(NOT seen EQUAL 5)
        message(STATUS "FAIL cutover_docs: expected 5 CLAUDE.md ledger lines, found ${seen}")
        math(EXPR fails "${fails} + 1")
    endif()
    foreach(doc CLAUDE.md CONTRIBUTING.md docs/guides/build.md)
        file(READ "${REPO}/${doc}" text)
        foreach(gone scripts/generated_files.py)
            string(FIND "${text}" "${gone}" at)
            if(NOT at EQUAL -1)
                message(STATUS "FAIL cutover_docs: ${doc} names the deleted ${gone}")
                math(EXPR fails "${fails} + 1")
            endif()
        endforeach()
        if(NOT doc STREQUAL "CLAUDE.md")
            foreach(old "scripts/ledger.py" "scripts/feature_evidence.py" "scripts/speckit_feature.py")
                string(FIND "${text}" "${old}" at)
                if(NOT at EQUAL -1)
                    message(STATUS "FAIL cutover_docs: ${doc} still names ${old} for a ledger step")
                    math(EXPR fails "${fails} + 1")
                endif()
            endforeach()
        endif()
    endforeach()
    if(fails GREATER 0)
        math(EXPR n "${_failures} + ${fails}")
        set(_failures ${n} PARENT_SCOPE)
        list(APPEND _rows "| cutover_docs | 0 | ${fails} failure(s) | DIFF | CLAUDE.md, CONTRIBUTING.md, docs/guides/build.md |")
    else()
        list(APPEND _rows "| cutover_docs | 0 | 0 | ok | CLAUDE.md, CONTRIBUTING.md, docs/guides/build.md |")
    endif()
    set(_rows "${_rows}" PARENT_SCOPE)
endfunction()
cutover_docs()

# ------------------------------------------------------------------------------------------------------------ report
list(JOIN _rows "\n" _table)
set(_head "| Case | Expected exit | mg_ledger exit | Verdict | Files in fixture |")
string(APPEND _head "\n|---|---|---|---|---|")
file(WRITE "${REPORT}" "# mg_ledger bind fixtures (bind_diff.cmake)\n\n${_head}\n${_table}\n")
if(_failures GREATER 0)
    message(FATAL_ERROR "bind_diff.cmake: ${_failures} failure(s); table in ${REPORT}")
endif()
message(STATUS "bind_diff.cmake: all cases ok")
