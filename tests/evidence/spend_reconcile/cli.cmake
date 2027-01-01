cmake_minimum_required(VERSION 3.25)
# evidence.spend_reconcile_cli (MG-1336, contracts/spend-reconcile.md): the mg_evidence spend-reconcile round trip on the
# synthetic fixtures. Exit 0 on the reconciled fixture, 5 on a mismatch (provider total, policy), 7 on a sealed path and
# on an unregistered policy (no report) and on an --out that is one of the inputs (FR-001), a byte-identical rerun, and a report with none of the given paths (FR-013).
#   cmake -DEXE=<mg_evidence> -DSRC=<tests/evidence/spend_reconcile> -DWORK=<dir> -P cli.cmake
# Hand-computed from fixtures/tariff.json (micro-USD): a1 billed 6000; a2 billed 6750 (uncached 16800); b1 billed 10500
# (batch 1/2 of 21000); b2 unanswered, held 40000; c1 billed 11104 (fee 10000); c2 refused. Run totals: billed 34354,
# booked 74354, held 40000. provider-total-differs.json puts lane-b 500 above its bill.
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(F "${SRC}/fixtures")
set(failures "")
file(SHA256 "${F}/policy-billed.json" billed_sha)
file(SHA256 "${F}/policy-uncached.json" uncached_sha)

# Runs spend-reconcile with --json; sets rc and text (stdout + stderr).
function(reconcile out policy sha provider)
    execute_process(COMMAND "${EXE}" spend-reconcile --journal "${F}/journal-3lanes.jsonl" --usage "${F}/usage.tsv"
                            --tariff "${F}/tariff.json" --policy "${F}/${policy}" --policy-sha256 "${sha}"
                            --provider-total "${F}/${provider}" --manifest "${F}/manifest.json" --out "${out}" --json
                    RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
    string(REPLACE "\r" "" t "${o}${e}")
    set(rc "${r}" PARENT_SCOPE)
    set(text "${t}" PARENT_SCOPE)
endfunction()

macro(expect label want_rc want_text)
    if(NOT rc STREQUAL "${want_rc}")
        list(APPEND failures "${label}: exit ${rc}, expected ${want_rc}: ${text}")
    endif()
    if(NOT "${want_text}" STREQUAL "")
        string(FIND "${text}" "${want_text}" at)
        if(at EQUAL -1)
            list(APPEND failures "${label}: output lacks '${want_text}': ${text}")
        endif()
    endif()
endmacro()

# Reconciled, twice: exit 0 and byte-identical reports.
reconcile("${WORK}/one.json" policy-billed.json "${billed_sha}" provider-total.json)
expect(reconciled 0 "\"reconciled\": true")
reconcile("${WORK}/two.json" policy-billed.json "${billed_sha}" provider-total.json)
expect(rerun 0 "")
file(READ "${WORK}/one.json" one)
file(READ "${WORK}/two.json" two)
if(NOT one STREQUAL two)
    list(APPEND failures "rerun: the two reports differ")
endif()
foreach(want "\"billed_micros\": 34354" "\"booked_micros\": 74354" "\"held_micros\": 40000" "\"schema\": \"mg.spend_reconcile/1\""
             "\"tariff_dated\": \"2026-12-01\"" "\"policy_sha256\": \"${billed_sha}\"")
    string(FIND "${one}" "${want}" at)
    if(at EQUAL -1)
        list(APPEND failures "report lacks ${want}")
    endif()
endforeach()
# FR-013: no path or file name of the inputs in the report.
foreach(bad "${SRC}" "fixtures" "journal-3lanes" "usage.tsv" "tariff.json" "policy-billed" "provider-total" "manifest.json")
    string(FIND "${one}" "${bad}" at)
    if(NOT at EQUAL -1)
        list(APPEND failures "the report holds the input text '${bad}'")
    endif()
endforeach()

# Mismatch: a provider total 500 above lane-b's bill (exit 5, report written, lane and code named).
reconcile("${WORK}/differs.json" policy-billed.json "${billed_sha}" provider-total-differs.json)
expect(provider_difference 5 "spend.provider_difference lane lane-b")
if(NOT EXISTS "${WORK}/differs.json")
    list(APPEND failures "provider_difference: no report written on a mismatch")
else()
    file(READ "${WORK}/differs.json" differs)
    string(FIND "${differs}" "\"difference_micros\": 500" at)
    if(at EQUAL -1)
        list(APPEND failures "provider_difference: the signed difference 500 is not in the report")
    endif()
endif()

# Mismatch: the uncached policy (registered with its own hash) books a2 and b1 above what the ledger booked.
reconcile("${WORK}/uncached.json" policy-uncached.json "${uncached_sha}" provider-total.json)
expect(policy_mismatch 5 "spend.policy_mismatch lane lane-a request a2")
expect(policy_mismatch_b1 5 "spend.policy_mismatch lane lane-b request b1")

# Refused: an unregistered policy (the billed policy under the uncached policy's hash); no report.
reconcile("${WORK}/unregistered.json" policy-billed.json "${uncached_sha}" provider-total.json)
expect(unregistered 7 "\"code\": \"spend.policy_unregistered\"")
if(EXISTS "${WORK}/unregistered.json")
    list(APPEND failures "unregistered: a report was written")
endif()

# Refused: sealed paths, before any file is opened (the paths do not exist).
foreach(sealed bin-root freeze reserve-build)
    reconcile("${WORK}/${sealed}/out.json" policy-billed.json "${billed_sha}" provider-total.json)
    expect(sealed_${sealed} 7 "\"code\": \"spend_reconcile.forbidden_path\"")
endforeach()

# Refused: --out is one of the inputs (FR-001). Every way to name it again leaves all six inputs as they were.
# The runs work on copies, because a program without the refusal would replace them.
set(own "${WORK}/own")
set(names journal-3lanes.jsonl usage.tsv tariff.json policy-billed.json provider-total.json manifest.json)
function(own_copies)
    file(REMOVE_RECURSE "${own}")
    file(MAKE_DIRECTORY "${own}/deeper")
    foreach(n IN LISTS names)
        configure_file("${SRC}/fixtures/${n}" "${own}/${n}" COPYONLY)
    endforeach()
endfunction()
# Runs on the copies with --out `out` and wants the refusal, unchanged inputs and no report beside them.
macro(own_refused label out)
    set(F_before "${F}")
    set(F "${own}")
    reconcile("${out}" policy-billed.json "${billed_sha}" provider-total.json)
    set(F "${F_before}")
    expect("${label}" 7 "\"code\": \"spend_reconcile.out_is_input\"")
    foreach(n IN LISTS names)
        file(SHA256 "${F}/${n}" want)
        file(SHA256 "${own}/${n}" got)
        if(NOT got STREQUAL want)
            list(APPEND failures "${label}: the input ${n} was changed")
        endif()
    endforeach()
endmacro()
foreach(n IN LISTS names)
    own_copies()
    own_refused("out_is_${n}" "${own}/${n}")
endforeach()
own_copies()
own_refused(out_other_spelling "${own}/deeper/../usage.tsv")
set(not_checked "")  # named in the last line of the test
if(EXISTS "${own}/USAGE.TSV")
    own_refused(out_other_case "${own}/USAGE.TSV")
else()
    list(APPEND not_checked "another letter case (it names another file here)")
endif()
# A hard link needs no rights, so one that can't be made is a failure. Windows may forbid a symbolic link; the last line says so then.
foreach(kind hard symbolic)
    own_copies()
    if(kind STREQUAL "symbolic")
        file(CREATE_LINK "${own}/usage.tsv" "${own}/link.json" RESULT made SYMBOLIC)
    else()
        file(CREATE_LINK "${own}/usage.tsv" "${own}/link.json" RESULT made)
    endif()
    if(made EQUAL 0)
        own_refused("out_${kind}_link" "${own}/link.json")
    elseif(kind STREQUAL "hard")
        list(APPEND failures "out_hard_link: no hard link can be made here, so the case was not checked: ${made}")
    else()
        list(APPEND not_checked "a symbolic link (none can be made here: ${made})")
    endif()
endforeach()
# A copy of an input under another name is refused too, on purpose: through a network share the same file can look like another one,
# and then only its bytes tell. The hidden file is compared in the same way.
own_copies()
foreach(n IN LISTS names)
    configure_file("${own}/${n}" "${own}/copy.json" COPYONLY)
    own_refused("out_copy_of_${n}" "${own}/copy.json")
    file(SHA256 "${own}/copy.json" got)
    file(SHA256 "${own}/${n}" want)
    if(NOT got STREQUAL want)
        list(APPEND failures "out_copy_of_${n}: the copy was changed")
    endif()
endforeach()
file(REMOVE "${own}/copy.json")
configure_file("${own}/usage.tsv" "${own}/.copy.json.tmp" COPYONLY)
own_refused(out_hidden_copy "${own}/copy.json")
if(EXISTS "${own}/copy.json" OR NOT EXISTS "${own}/.copy.json.tmp")
    list(APPEND failures "out_hidden_copy: a report was written or the hidden file is gone")
endif()
# The report is written through the hidden file .<name>.tmp first, so that name must not be an input either.
own_copies()
file(RENAME "${own}/usage.tsv" "${own}/.new.json.tmp")
execute_process(COMMAND "${EXE}" spend-reconcile --journal "${own}/journal-3lanes.jsonl" --usage "${own}/.new.json.tmp"
                        --tariff "${own}/tariff.json" --policy "${own}/policy-billed.json" --policy-sha256 "${billed_sha}"
                        --provider-total "${own}/provider-total.json" --manifest "${own}/manifest.json" --out "${own}/new.json" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
set(text "${o}${e}")
expect(out_hidden_file 7 "\"code\": \"spend_reconcile.out_is_input\"")
if(EXISTS "${own}/new.json" OR NOT EXISTS "${own}/.new.json.tmp")
    list(APPEND failures "out_hidden_file: a report was written or the usage file is gone")
endif()
# An older report is no input: it is replaced, as before.
own_copies()
file(WRITE "${own}/report.json" "an older report")
set(F_before "${F}")
set(F "${own}")
reconcile("${own}/report.json" policy-billed.json "${billed_sha}" provider-total.json)
set(F "${F_before}")
expect(out_older_report 0 "\"reconciled\": true")
file(READ "${own}/report.json" again)
if(NOT again STREQUAL one)
    list(APPEND failures "out_older_report: the older report was not replaced by the same report")
endif()

# A folder is no input: the report can't be written, which ends with 3.
own_copies()
file(MAKE_DIRECTORY "${own}/folder.json")
set(F_before "${F}")
set(F "${own}")
reconcile("${own}/folder.json" policy-billed.json "${billed_sha}" provider-total.json)
set(F "${F_before}")
expect(out_is_a_folder 3 "\"code\": \"evidence.io.write\"")
if(NOT IS_DIRECTORY "${own}/folder.json" OR EXISTS "${own}/.folder.json.tmp")
    list(APPEND failures "out_is_a_folder: the folder is gone, or the hidden file is left")
endif()

# Usage: a missing option.
execute_process(COMMAND "${EXE}" spend-reconcile --journal "${F}/journal-3lanes.jsonl" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
set(text "${o}${e}")
expect(usage 2 "evidence.usage.argument")

if(failures)
    list(JOIN failures "\n  " msg)
    message(FATAL_ERROR "spend_reconcile_cli: FAIL\n  ${msg}")
endif()
if(not_checked)
    list(JOIN not_checked "; " msg)
    message("spend_reconcile_cli: OK, but NOT CHECKED: ${msg}")
else()
    message("spend_reconcile_cli: OK")
endif()
