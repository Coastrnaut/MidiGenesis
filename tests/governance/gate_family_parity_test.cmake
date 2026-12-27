# governance.gate_family_parity (MG-1202, FR-005..FR-010): cmake/gate_family_parity.cmake passes a VS gate run and a
# Ninja gate run of one commit only when their per-test results, pinned-file digests and required tests agree.
#
#   cmake -DROOT=<repo> -DWORK=<scratch dir> -P family_parity_test.cmake
#
# Planted inputs only: a private git repository with a small pins manifest (two pinned files, one property-check test
# demo.prop) and planted run folders (manifest.json, test logs, pins-digest.txt). No gate runs, nothing is built.
cmake_minimum_required(VERSION 3.25)
if(POLICY CMP0219)
    cmake_policy(SET CMP0219 OLD)  # neg() passes escaped list separators through the macro on purpose
endif()
set(failures 0)
set(checks 0)
find_program(GIT git REQUIRED)

function(check cond msg)
    cmake_language(EVAL CODE "if(${cond})\n set(_ok ON)\nelse()\n set(_ok OFF)\nendif()")
    math(EXPR c "${checks} + 1")
    set(checks ${c} PARENT_SCOPE)
    if(_ok)
        message("PASS ${msg}")
    else()
        message("FAIL ${msg}")
        math(EXPR f "${failures} + 1")
        set(failures ${f} PARENT_SCOPE)
    endif()
endfunction()

function(git_in dir)
    execute_process(COMMAND "${GIT}" -c user.name=fixture -c user.email=fixture@invalid -c core.autocrlf=false ${ARGN}
                    WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err
                    OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "git ${ARGN} failed: ${err}")
    endif()
    set(GIT_OUT "${out}" PARENT_SCOPE)
endfunction()

# The pins digest hash: sha256 of the text with CRLF read as LF (cmake/gate.cmake _gate_pins_digest).
function(norm_sha out path)
    file(READ "${path}" c)
    string(REPLACE "\r\n" "\n" c "${c}")
    string(SHA256 h "${c}")
    set(${out} "${h}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")
set(R "${WORK}/repo")
file(MAKE_DIRECTORY "${R}/tests/fixtures" "${R}/include")
file(WRITE "${R}/tests/a.json" "{\"sha\": \"0000\"}\n")
file(WRITE "${R}/include/b.h" "// b\n")
file(WRITE "${R}/tests/fixtures/pins-manifest.json" [=[{
  "schema": "mg.pins.manifest/1",
  "roots": [
    "tests",
    "include"
  ],
  "rules": [],
  "files": [
    {
      "path": "include/b.h",
      "class": "behaviour",
      "count": 1,
      "property_check": {
        "test": "demo.prop",
        "what": "planted"
      }
    },
    {
      "path": "tests/a.json",
      "class": "determinism",
      "count": 1
    }
  ]
}
]=])
git_in("${R}" init -q -b main)
git_in("${R}" add -A)
git_in("${R}" commit -q -m c1)
git_in("${R}" rev-parse HEAD)
set(REV "${GIT_OUT}")

norm_sha(HB "${R}/include/b.h")
norm_sha(HA "${R}/tests/a.json")
set(DIGEST "${HB}  include/b.h\n${HA}  tests/a.json\n")

# A ctest result line as the gate logs show them.
function(res_line out i name result)
    if(result STREQUAL "Passed")
        set(l "  ${i}/9 Test #${i}: ${name} ..........   Passed    0.01 sec")
    else()
        set(l "  ${i}/9 Test #${i}: ${name} .......***${result}    0.01 sec")
    endif()
    set(${out} "${l}" PARENT_SCOPE)
endfunction()

# run(<dir> [FAMILY f] [REV r] [DIRTY true] [FAIL step] [NODIGEST] [DIGEST text] [RELEASE "name=result;..."]
#     [CORE "name=result;..."] [NOCORE])
function(run dir)
    cmake_parse_arguments(A "NODIGEST;NOCORE" "FAMILY;REV;DIRTY;FAIL;DIGEST" "RELEASE;CORE" ${ARGN})
    if(NOT DEFINED A_REV)
        set(A_REV "${REV}")
    endif()
    if(NOT DEFINED A_DIRTY)
        set(A_DIRTY false)
    endif()
    if(NOT DEFINED A_RELEASE)
        set(A_RELEASE "demo.a=Passed;demo.b=Passed;demo.prop=Passed;demo.golden_out=Passed;demo.off=Not Run")
    endif()
    if(NOT DEFINED A_CORE)
        set(A_CORE "core.one=Passed")
    endif()
    file(MAKE_DIRECTORY "${dir}")
    set(steps configure build-release test-release)
    if(NOT A_NOCORE)
        list(APPEND steps core-test-release)
    endif()
    set(js "")
    set(sep "")
    foreach(s IN LISTS steps)
        set(code 0)
        if(s STREQUAL "${A_FAIL}")
            set(code 1)
        endif()
        string(APPEND js "${sep}\n    {\n      \"name\": \"${s}\",\n      \"command\": \"planted\",\n      \"exit_code\": ${code},\n      \"log\": \"${s}.log\"\n    }")
        set(sep ",")
        set(body "ok\n")
        if(s STREQUAL "test-release" OR s STREQUAL "core-test-release")
            if(s STREQUAL "test-release")
                set(list "${A_RELEASE}")
            else()
                set(list "${A_CORE}")
            endif()
            set(body "")
            set(i 0)
            foreach(e IN LISTS list)
                math(EXPR i "${i} + 1")
                string(REGEX MATCH "^([^=]+)=(.*)$" _ "${e}")
                res_line(l ${i} "${CMAKE_MATCH_1}" "${CMAKE_MATCH_2}")
                string(APPEND body "${l}\n")
            endforeach()
            # A wrapped failure message with brackets must not disturb the parser.
            string(APPEND body "Required regular expression not found. Regex=[demo: OK\n]\n")
        endif()
        file(WRITE "${dir}/${s}.log" "${body}")
    endforeach()
    set(fam "")
    if(DEFINED A_FAMILY)
        set(fam "  \"preset_family\": \"${A_FAMILY}\",\n")
    endif()
    file(WRITE "${dir}/manifest.json" "{\n  \"feature\": \"MG-1202\",\n  \"run_id\": \"x\",\n  \"source_revision\": \"${A_REV}\",\n  \"worktree_dirty\": ${A_DIRTY},\n  \"kind\": \"native-windows\",\n${fam}  \"steps\": [${js}\n  ]\n}\n")
    if(NOT A_NODIGEST)
        if(NOT DEFINED A_DIGEST)
            set(A_DIGEST "${DIGEST}")
        endif()
        file(WRITE "${dir}/pins-digest.txt" "${A_DIGEST}")
    endif()
endfunction()

# parity(<vs> <ninja> <out var> [extra -D...]) -> "<rc>|<output>"; the report text goes to <out var>_REPORT.
function(parity vs nj out)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DPARITY_VS=${vs}" "-DPARITY_NINJA=${nj}" "-DPARITY_REPO=${R}" ${ARGN}
                            -P "${ROOT}/cmake/gate_family_parity.cmake"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    string(REGEX REPLACE "[ \t\r\n]+" " " msg "${o}${e}")
    # The script's own verdict word is lower-cased here: this test's CTest FAIL_REGULAR_EXPRESSION is "FAIL ".
    string(REPLACE "FAIL" "fail" msg "${msg}")
    set(${out} "${rc}|${msg}" PARENT_SCOPE)
    set(rep "")
    if(EXISTS "${nj}/family-parity.txt")
        file(READ "${nj}/family-parity.txt" rep)
    endif()
    set(${out}_REPORT "${rep}" PARENT_SCOPE)
endfunction()

set(V "${WORK}/vs")
set(N "${WORK}/ninja")
run("${V}")
run("${N}" FAMILY windows-msvc-ninja)

# P1: identical runs pass and write the report beside the Ninja run.
parity("${V}" "${N}" o)
check("o MATCHES \"^0[|]\" AND o MATCHES \"family-parity: PASS\"" "P1 identical runs pass (${o})")
check("o_REPORT MATCHES \"test-release: vs 5 tests, ninja 5 tests, 0 difference\"" "P1 report counts the tests per step")
check("o_REPORT MATCHES \"2 pinned file.s., 0 difference\"" "P1 report counts the pinned files")
check("o_REPORT MATCHES \"2 required test.s.: 2 passed in both\"" "P1 property-check and golden tests passed in both")
# P2: an explicit windows-msvc family on the VS side and a VS run folder without pins-digest.txt (gate before MG-1202).
set(V2 "${WORK}/vs2")
run("${V2}" FAMILY windows-msvc NODIGEST)
parity("${V2}" "${N}" o)
check("o MATCHES \"^0[|]\" AND o_REPORT MATCHES \"vs: committed\"" "P2 old VS folder passes on the committed digest, labelled")
# P3: a required test that ran in neither gate is listed, not failed.
set(V3 "${WORK}/vs3")
set(N3 "${WORK}/ninja3")
run("${V3}" RELEASE "demo.a=Passed;demo.golden_out=Passed")
run("${N3}" FAMILY windows-msvc-ninja RELEASE "demo.a=Passed;demo.golden_out=Passed")
parity("${V3}" "${N3}" o)
check("o MATCHES \"^0[|]\" AND o_REPORT MATCHES \"not run in either gate .information.: demo.prop\""
      "P3 a property-check test outside both gates is listed as not run, not failed")

# Negatives: each planted difference fails and is named.
# n(<label> <vs args> <ninja args> <expected text>)
set(k 0)
macro(neg label vsargs njargs want)
    math(EXPR k "${k} + 1")
    set(_v "${WORK}/n${k}v")
    set(_n "${WORK}/n${k}n")
    run("${_v}" ${vsargs})
    run("${_n}" ${njargs})
    parity("${_v}" "${_n}" o)
    check("NOT o MATCHES \"^0[|]\" AND o MATCHES \"${want}\"" "${label} (${o})")
endmacro()
neg("N1 a per-test result difference fails" "" "FAMILY;windows-msvc-ninja;RELEASE;demo.a=Passed\\;demo.b=Failed\\;demo.prop=Passed\\;demo.golden_out=Passed\\;demo.off=Not Run"
    "test-release: demo.b: vs=Passed ninja=Failed")
neg("N2 a test missing on one side fails (golden)" "" "FAMILY;windows-msvc-ninja;RELEASE;demo.a=Passed\\;demo.b=Passed\\;demo.prop=Passed\\;demo.off=Not Run"
    "demo.golden_out: vs=Passed ninja=absent")
neg("N3 a pins digest difference fails" "" "FAMILY;windows-msvc-ninja;DIGEST;${HB}  include/b.h\n0000  tests/a.json\n"
    "pins: tests/a.json: vs=${HA} ninja=0000 committed=${HA}")
neg("N4 a property-check test not passed in both fails" "RELEASE;demo.prop=Failed"
    "FAMILY;windows-msvc-ninja;RELEASE;demo.prop=Failed" "required test demo.prop: vs=Failed ninja=Failed")
neg("N5 different revisions are refused" "" "FAMILY;windows-msvc-ninja;REV;${HA}" "REFUSED different source revisions")
neg("N6 a failed step is refused" "" "FAMILY;windows-msvc-ninja;FAIL;build-release" "REFUSED NINJA step build-release exit code 1")
neg("N7 a Ninja run without the Ninja family is refused" "" "" "REFUSED the Ninja run's preset_family is ''")
neg("N8 a VS run on another family is refused" "FAMILY;linux-gcc" "FAMILY;windows-msvc-ninja"
    "REFUSED the VS run's preset_family is 'linux-gcc'")
neg("N9 a dirty worktree is refused" "DIRTY;true" "FAMILY;windows-msvc-ninja" "REFUSED VS run recorded a dirty worktree")
neg("N10 different test steps fail" "" "FAMILY;windows-msvc-ninja;NOCORE"
    "test steps differ: vs core-test-release,test-release, ninja test-release")
neg("N11 both runs agreeing on a changed pinned file still fail against the committed file"
    "DIGEST;${HB}  include/b.h\n1111  tests/a.json\n" "FAMILY;windows-msvc-ninja;DIGEST;${HB}  include/b.h\n1111  tests/a.json\n"
    "pins: tests/a.json: vs=1111 ninja=1111 committed=${HA}")
# MG-1202 SC-003 (reader ae11, 2026-12-23): the two classes of the ten that had no negative of their own.
neg("N13 a golden test not passed in both fails" "RELEASE;demo.golden_out=Failed"
    "FAMILY;windows-msvc-ninja;RELEASE;demo.golden_out=Failed" "required test demo.golden_out: vs=Failed ninja=Failed")
neg("N14 a property-check test that ran in one gate only fails" ""
    "FAMILY;windows-msvc-ninja;RELEASE;demo.a=Passed\\;demo.b=Passed\\;demo.golden_out=Passed\\;demo.off=Not Run"
    "demo.prop: vs=Passed ninja=absent")
# N12: an unknown option is refused, naming it.
parity("${V}" "${N}" o -DPARITY_FOO=1)
check("NOT o MATCHES \"^0[|]\" AND o MATCHES \"unknown option.s. PARITY_FOO\"" "N12 unknown PARITY_FOO refused (${o})")
# The comparison leaves no temporary folder behind (FR-010).
file(GLOB left "$ENV{TEMP}/mg-family-parity-*")
check("NOT left" "no mg-family-parity-* temporary folder left (${left})")

if(failures GREATER 0)
    message(FATAL_ERROR "gate_family_parity: ${failures} of ${checks} checks failed")
endif()
message("gate_family_parity: OK (${checks} checks)")
