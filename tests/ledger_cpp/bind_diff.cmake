# Differential harness for `mg_ledger bind` (MG-840, R6-264; CTest governance.r6_ledger_cpp_bind_diff). Every case
# builds two identical scratch roots (a copy of Spec Kit's .specify/ scripts, templates and memory, a planted ledger,
# planted plan documents and spec directories, and a copy of scripts/speckit_feature.py in the root's scripts/ folder,
# from which the Python script derives its ROOT). One root is bound with `python -I scripts/speckit_feature.py ID`, the
# other with `mg_ledger --root <root> bind ID` (MG_PYTHON set to the same interpreter); the harness compares the exit
# codes, stdout and stderr (each root's path written as @ROOT@ in its plain, forward-slash and JSON-escaped forms) and
# every file under the two roots (relative list plus SHA-256; Python's __pycache__ folders are left out).
#
# Intended difference: the Python script cannot take a fixed time, so where started.json is newly written with "now"
# (cases marked MASK) mg_ledger runs with MG_LEDGER_NOW and must show exactly that value, and the comparison masks the
# timestamp as @NOW@ in stdout and in started.json on both sides.
#
# Without -DPYTHON only mg_ledger runs, on the cases that start no Spec Kit create step, and the expected exit codes
# and lines are checked. Covers what tests/r6/process/test_ledger_lint.py checked of speckit_feature.write_started
# (first bind wins, an existing ledger value is used). cmake -P; CMake only (portable rule, owner 2026-12-04).
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> [-DPYTHON=<python>] [-DREPORT=<markdown file>]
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
    file(MAKE_DIRECTORY "${root}/.autonomy" "${root}/scripts" "${root}/.specify/scripts/python")
    file(COPY ${_spk_py} DESTINATION "${root}/.specify/scripts/python")
    file(COPY "${REPO}/.specify/templates" "${REPO}/.specify/memory" DESTINATION "${root}/.specify")
    foreach(f init-options.json integration.json)
        if(EXISTS "${REPO}/.specify/${f}")
            file(COPY_FILE "${REPO}/.specify/${f}" "${root}/.specify/${f}")
        endif()
    endforeach()
    file(COPY_FILE "${REPO}/scripts/speckit_feature.py" "${root}/scripts/speckit_feature.py")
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

# the files under root: relative paths and SHA-256 (started.json masked when mask is ON)
function(_mg_tree root mask out_list out_hashes)
    file(GLOB_RECURSE files LIST_DIRECTORIES false RELATIVE "${root}" "${root}/*")
    list(FILTER files EXCLUDE REGEX "(^|/)__pycache__/")
    list(SORT files)
    set(hashes "")
    foreach(f IN LISTS files)
        if(mask AND f MATCHES "(^|/)started\\.json$")
            file(READ "${root}/${f}" t)
            string(REGEX REPLACE "${_ts_re}" "@NOW@" t "${t}")
            string(SHA256 h "${t}")
        else()
            file(SHA256 "${root}/${f}" h)
        endif()
        list(APPEND hashes "${f}=${h}")
    endforeach()
    set(${out_list} "${files}" PARENT_SCOPE)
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
    set(${rc_var} "${rc}" PARENT_SCOPE)
    set(${out_var} "${out}" PARENT_SCOPE)
    set(${err_var} "${err}" PARENT_SCOPE)
endfunction()

function(_mg_run_py root id rc_var out_var err_var)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${_unset} "${PYTHON}" -I scripts/speckit_feature.py ${id}
        WORKING_DIRECTORY "${root}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    _mg_norm("${root}" "${out}" out)
    _mg_norm("${root}" "${err}" err)
    set(${rc_var} "${rc}" PARENT_SCOPE)
    set(${out_var} "${out}" PARENT_SCOPE)
    set(${err_var} "${err}" PARENT_SCOPE)
endfunction()

# _mg_case(name id expected_rc mask needs_create LINES <line>... [ERR <stderr line>] [UNCHANGED] [SECOND <ledger json>])
# LINES: whole stdout lines mg_ledger must print (always checked; a ";" written as @SEMI@); UNCHANGED: no file may
# change; SECOND: the ledger features are replaced by this text and both sides bind again (the start time of the
# first bind must stay).
function(_mg_case name id expected_rc mask needs_create)
    cmake_parse_arguments(C "UNCHANGED" "ERR;SECOND" "LINES" ${ARGN})
    if(needs_create AND NOT _have_py)
        list(APPEND _rows
            "| ${name} | ${expected_rc} | skipped | skipped | skipped (Spec Kit create step needs Python) | - |")
        set(_rows "${_rows}" PARENT_SCOPE)
        return()
    endif()
    set(cpp "${SCRATCH}/${name}/cpp")
    set(py "${SCRATCH}/${name}/py")
    _mg_setup(${name} "${cpp}")
    _mg_tree("${cpp}" OFF before_list before_hashes)
    _mg_run_cpp("${cpp}" ${id} crc cout cerr)
    set(prc "-")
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
        _mg_tree("${cpp}" OFF after_list after_hashes)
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

    if(_have_py)
        _mg_setup(${name} "${py}")
        _mg_run_py("${py}" ${id} prc pout perr)
        if(DEFINED C_SECOND)
            _mg_ledger_file("${py}" "${C_SECOND}")
            _mg_run_py("${py}" ${id} prc2 pout2 perr2)
            if(NOT prc2 STREQUAL "0" OR NOT pout2 STREQUAL pout)
                _mg_fail("${name}: second Python bind differs from the first:\n${pout}---\n${pout2}")
                set(verdict "DIFF")
            endif()
        endif()
        set(cmp_out "${cout}")
        if(mask)
            string(REGEX REPLACE "${_ts_re}" "@NOW@" cmp_out "${cmp_out}")
            string(REGEX REPLACE "${_ts_re}" "@NOW@" pout "${pout}")
        endif()
        if(NOT crc STREQUAL prc)
            _mg_fail("${name}: exit codes differ: mg_ledger ${crc}, python ${prc}")
            set(verdict "DIFF")
        endif()
        if(NOT cmp_out STREQUAL pout)
            _mg_fail("${name}: stdout differs\n--- mg_ledger\n${cmp_out}--- python\n${pout}")
            set(verdict "DIFF")
        endif()
        if(NOT cerr STREQUAL perr)
            _mg_fail("${name}: stderr differs\n--- mg_ledger\n${cerr}--- python\n${perr}")
            set(verdict "DIFF")
        endif()
        _mg_tree("${cpp}" ${mask} clist chashes)
        _mg_tree("${py}" ${mask} plist phashes)
        list(LENGTH clist nfiles)
        if(NOT clist STREQUAL plist)
            _mg_fail("${name}: file lists differ\n--- mg_ledger\n${clist}\n--- python\n${plist}")
            set(verdict "DIFF")
        elseif(NOT chashes STREQUAL phashes)
            foreach(c p IN ZIP_LISTS chashes phashes)
                if(NOT c STREQUAL p)
                    _mg_fail("${name}: file content differs: ${c} vs ${p}")
                endif()
            endforeach()
            set(verdict "DIFF")
        endif()
    else()
        _mg_tree("${cpp}" OFF clist chashes)
        list(LENGTH clist nfiles)
        set(verdict "${verdict} (mg_ledger only)")
    endif()
    message(STATUS "case ${name}: expected ${expected_rc}, mg_ledger ${crc}, python ${prc}: ${verdict}")
    list(APPEND _rows "| ${name} | ${expected_rc} | ${crc} | ${prc} | ${verdict} | ${nfiles} |")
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
# Cutover check (plan US5 1, 3): CLAUDE.md's ledger, evidence, owner-review, wording and Spec Kit binding lines name
# no file under scripts/ (they name mg_ledger), and CLAUDE.md, CONTRIBUTING.md and docs/guides/build.md name no file
# this feature deleted.
function(cutover_docs)
    set(fails 0)
    file(STRINGS "${REPO}/CLAUDE.md" claude)
    set(seen 0)
    foreach(line IN LISTS claude)
        if(line MATCHES "^Execution ledger:|^After every ledger update|wording note [(]|bind it [(]|refuses unchecked items")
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
        list(APPEND _rows "| cutover_docs | 0 | ${fails} failure(s) | - | DIFF | CLAUDE.md, CONTRIBUTING.md, docs/guides/build.md |")
    else()
        list(APPEND _rows "| cutover_docs | 0 | 0 | - | ok | CLAUDE.md, CONTRIBUTING.md, docs/guides/build.md |")
    endif()
    set(_rows "${_rows}" PARENT_SCOPE)
endfunction()
cutover_docs()

# ------------------------------------------------------------------------------------------------------------ report
list(JOIN _rows "\n" _table)
set(_head "| Case | Expected exit | mg_ledger exit | python exit | Verdict | Files compared |")
string(APPEND _head "\n|---|---|---|---|---|---|")
file(WRITE "${REPORT}" "# mg_ledger bind parity (bind_diff.cmake)\n\n${_head}\n${_table}\n")
if(_failures GREATER 0)
    message(FATAL_ERROR "bind_diff.cmake: ${_failures} failure(s); table in ${REPORT}")
endif()
message(STATUS "bind_diff.cmake: all cases ok")
