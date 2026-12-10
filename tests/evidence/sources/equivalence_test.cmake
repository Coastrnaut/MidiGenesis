# MG-1017 (Round 8 F36, AC06): `mg_evidence sources check` against the historical oracle scripts/experiments/citations.py
# (MG-663) on 5 planted roots: the MG-663 fixture tests/r6/paper/citations/fixtures/paper (copied to a scratch folder)
# and 4 variants of it (a missing key, a duplicate link, a cached file with a changed byte, no cache folder). The
# finding sets must be equal: keys (kind, id, lines, status, reason), recount (every field but the oracle's
# informational `reference` and its per-use list), cache (status, counts, records) and the exit codes. A planted rule
# file of version 2 must give a different finding set, reported as `method-mismatch`.
#
# The oracle reads its counting rule from docs/lab/paper/tools/integrate.py, the only docs/lab/paper file read here,
# read-only (its sha256 is taken before and after); the historical golden tests/r6/paper/citations/report-golden.json
# is only hashed. Python runs with -I. Nothing is written outside WORK.
#   cmake -DEVIDENCE=<mg_evidence> -DPYTHON=<python> -DREPO=<source root> -DWORK=<scratch> -P equivalence_test.cmake
# Ends with FATAL_ERROR (non-zero exit) when any check fails; prints "r8_sources_equivalence: OK checks=N" otherwise.
cmake_minimum_required(VERSION 3.21)
foreach(v EVIDENCE PYTHON REPO WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "equivalence_test: -D${v}= is required")
    endif()
endforeach()

set(_failures 0)
set(_checks 0)
macro(check msg)
    math(EXPR _checks "${_checks} + 1")
    if(NOT (${ARGN}))
        message("FAIL equivalence: ${msg}")
        math(EXPR _failures "${_failures} + 1")
    endif()
endmacro()

set(rule_py "${REPO}/docs/lab/paper/tools/integrate.py")
set(golden "${REPO}/tests/r6/paper/citations/report-golden.json")
file(SHA256 "${rule_py}" rule_before)
file(SHA256 "${golden}" golden_before)

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(src "${REPO}/tests/r6/paper/citations/fixtures/paper")
file(COPY "${src}/" DESTINATION "${WORK}/base")

# The cache bytes of the MG-663 test (CACHE_BYTES of tests/r6/paper/citations/test_citations.py).
foreach(name alpha beta sub/delta)
    get_filename_component(stem "${name}" NAME)
    file(WRITE "${WORK}/cache/${name}.pdf" "%PDF-1.4\n% mg663 fixture ${stem}\n")
    file(WRITE "${WORK}/cache-flipped/${name}.pdf" "%PDF-1.4\n% mg663 fixture ${stem}\n")
endforeach()
file(WRITE "${WORK}/escape.pdf" "%PDF-1.4\n% mg663 fixture evil\n")  # outside the cache folder: never opened
# One changed byte in beta.pdf (the test's flip of the last character before the newline: a -> `).
file(WRITE "${WORK}/cache-flipped/beta.pdf" "%PDF-1.4\n% mg663 fixture bet`\n")

# Variant roots.
file(COPY "${src}/" DESTINATION "${WORK}/missing-key")
file(APPEND "${WORK}/missing-key/manuscript.md" "\nA planted missing key: [@Nobody2001nobody].\n")
file(COPY "${src}/" DESTINATION "${WORK}/duplicate-link")
file(READ "${WORK}/duplicate-link/evidence/literature/C01.json" c01)
string(REGEX REPLACE "(\n[ ]*\\{\"work_key\": \"doi:10\\.1000/beta\"[^\n]*)" "\\1\\1" c01dup "${c01}")
file(WRITE "${WORK}/duplicate-link/evidence/literature/C01.json" "${c01dup}")
check("duplicate link planted" NOT c01dup STREQUAL c01)

# name|root|cache folder
set(roots
    "fixture|${WORK}/base|${WORK}/cache"
    "missing-key|${WORK}/missing-key|${WORK}/cache"
    "duplicate-link|${WORK}/duplicate-link|${WORK}/cache"
    "changed-byte|${WORK}/base|${WORK}/cache-flipped"
    "no-cache|${WORK}/base|${WORK}/no-such-cache")

function(run_oracle name root cache out_json out_rc)
    execute_process(COMMAND "${PYTHON}" -I "${REPO}/scripts/experiments/citations.py" --paper-dir "${root}"
                            --pdf-dir "${cache}" --rule-file "${rule_py}" --out-dir "${WORK}/py-${name}"
                    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc TIMEOUT 300)
    set(doc "")
    if(EXISTS "${WORK}/py-${name}/citation-integrity.json")
        file(READ "${WORK}/py-${name}/citation-integrity.json" doc)
    endif()
    set(${out_json} "${doc}" PARENT_SCOPE)
    set(${out_rc} "${rc}" PARENT_SCOPE)
endfunction()

function(run_native name root cache out_json out_rc)
    execute_process(COMMAND "${EVIDENCE}" sources check --paper-dir "${root}" --pdf-dir "${cache}" ${ARGN} --json
                    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc TIMEOUT 300)
    set(${out_json} "${o}" PARENT_SCOPE)
    set(${out_rc} "${rc}" PARENT_SCOPE)
endfunction()

# compare(<out_var> <oracle json> <native envelope>): "" when equal, else the names of the differing parts.
function(compare out py na)
    set(diff "")
    string(JSON pk ERROR_VARIABLE e1 GET "${py}" result checks keys)
    string(JSON pr ERROR_VARIABLE e2 GET "${py}" result checks recount)
    string(JSON pc ERROR_VARIABLE e3 GET "${py}" result checks cache_hashes)
    string(JSON nk ERROR_VARIABLE e4 GET "${na}" result keys)
    string(JSON nr ERROR_VARIABLE e5 GET "${na}" result recount)
    string(JSON nc ERROR_VARIABLE e6 GET "${na}" result cache)
    if(e1 OR e2 OR e3 OR e4 OR e5 OR e6)
        set(${out} "unreadable report" PARENT_SCOPE)
        return()
    endif()
    string(JSON pr REMOVE "${pr}" reference)
    string(JSON pr REMOVE "${pr}" uses)
    foreach(part k r c)
        string(JSON same EQUAL "${p${part}}" "${n${part}}")
        if(NOT same)
            list(APPEND diff "${part}")
        endif()
    endforeach()
    set(${out} "${diff}" PARENT_SCOPE)
endfunction()

foreach(entry IN LISTS roots)
    string(REPLACE "|" ";" f "${entry}")
    list(GET f 0 name)
    list(GET f 1 root)
    list(GET f 2 cache)
    run_oracle(${name} "${root}" "${cache}" py py_rc)
    run_native(${name} "${root}" "${cache}" na na_rc)
    check("${name}: exit codes oracle ${py_rc}, native ${na_rc}" py_rc STREQUAL na_rc)
    compare(diff "${py}" "${na}")
    check("${name}: finding sets differ in [${diff}] (k keys, r recount, c cache)" diff STREQUAL "")
    string(JSON ks GET "${py}" result checks keys status)
    string(JSON rs GET "${py}" result checks recount status)
    string(JSON cs GET "${py}" result checks cache_hashes status)
    string(JSON lt GET "${py}" result checks recount recomputed links_total)
    message("${name}: oracle exit ${py_rc} keys ${ks} recount ${rs} cache ${cs} links ${lt}; native exit ${na_rc}; differing [${diff}]")
    set(state_${name} "${ks} ${rs} ${cs} ${lt}")
endforeach()
# The variants really differ from the fixture (planting checks).
check("missing key planted: ${state_missing-key}" state_missing-key MATCHES "^fail ")
check("duplicate link planted: ${state_duplicate-link}" NOT state_duplicate-link STREQUAL state_fixture)
check("changed byte planted: ${state_changed-byte}" state_changed-byte MATCHES " fail [0-9]+$")
check("no cache planted: ${state_no-cache}" state_no-cache MATCHES " absent [0-9]+$")

# Method mismatch: a rule data file of version 2 with one countable condition changed.
file(READ "${REPO}/tools/evidence/sources/rule-v1.json" rule1)
string(JSON rule2 SET "${rule1}" version 2)
string(JSON rule2 SET "${rule2}" countable finding_accurate_prefix "\"fully\"")
file(WRITE "${WORK}/rule-v2.json" "${rule2}")
run_oracle(fixture "${WORK}/base" "${WORK}/cache" py py_rc)
run_native(v2 "${WORK}/base" "${WORK}/cache" na na_rc --rule "${WORK}/rule-v2.json")
string(JSON version GET "${na}" result rule version)
compare(diff "${py}" "${na}")
check("rule version 2 named in the native result (got ${version})" version STREQUAL "2")
check("rule version 2 gives a different finding set" NOT diff STREQUAL "")
if(NOT diff STREQUAL "")
    message("method-mismatch: native rule version ${version} (--rule rule-v2.json) against the oracle's integrate.py rule; differing [${diff}]")
endif()

file(SHA256 "${rule_py}" rule_after)
file(SHA256 "${golden}" golden_after)
check("integrate.py unchanged" rule_before STREQUAL rule_after)
check("historical golden unchanged" golden_before STREQUAL golden_after)

if(_failures GREATER 0)
    message(FATAL_ERROR "r8_sources_equivalence: ${_failures} of ${_checks} checks failed")
endif()
message("r8_sources_equivalence: OK checks=${_checks}")
