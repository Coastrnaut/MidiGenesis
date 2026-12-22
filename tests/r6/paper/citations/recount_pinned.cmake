cmake_minimum_required(VERSION 3.25)
# MG-1116 (F43-D2) governance.r6_citations_recount: the C++ recount (`mg_evidence sources check --paper-pins`) reads the
# paper files as pinned git objects (tests/fixtures/citations/paper-pins.json: commit, path and one sha256 per file),
# never the working-tree docs/lab/paper, and gives the base recount of tests/fixtures/citations/baseline-recount.json:
# counted links, per reason, provenance-gated, the sources.json summary and the SOURCES.md line. Planted: a changed pin
# and a missing pin row are refused with sources.validation.pin (exit 5); a changed baseline value is seen.
# Offline; reads git objects only; nothing under out/ is read.
#   cmake -DEVIDENCE=<mg_evidence> -DREPO=<source root> -DWORK=<scratch> -P recount_pinned.cmake
foreach(v EVIDENCE REPO WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "r6_citations_recount: -D${v}=... is required")
    endif()
endforeach()
set(pins "${REPO}/tests/fixtures/citations/paper-pins.json")
file(READ "${REPO}/tests/fixtures/citations/baseline-recount.json" base)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(failed "")

function(run_check pins_file out_var rc_var)
    execute_process(COMMAND "${EVIDENCE}" sources check --paper-pins "${pins_file}" --root "${REPO}"
                            --pdf-dir "${WORK}/no-cache" --json
                    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc TIMEOUT 600)
    set(${out_var} "${o}${e}" PARENT_SCOPE)
    set(${rc_var} "${rc}" PARENT_SCOPE)
endfunction()

# 1. The pinned source gives the base recount.
run_check("${pins}" native rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "r6_citations_recount: mg_evidence sources check --paper-pins exited ${rc}: ${native}")
endif()
string(JSON status GET "${native}" result recount status)
string(JSON counted GET "${native}" result recount recomputed counted_links)
string(JSON gated GET "${native}" result recount provenance_gated counted)
string(JSON recorded GET "${native}" result recount recorded counted_links)
string(JSON md GET "${native}" result recount sources_md_counted)
string(JSON per_reason GET "${native}" result recount per_reason)
foreach(pair "countedLinks:${counted}" "provenanceGated:${gated}" "sourcesJson:${recorded}" "sourcesMdLine:${md}")
    string(REPLACE ":" ";" pair "${pair}")
    list(GET pair 0 key)
    list(GET pair 1 got)
    string(JSON want GET "${base}" ${key})
    if(NOT got STREQUAL want)
        list(APPEND failed "${key} ${got}, base ${want}")
    endif()
endforeach()
string(JSON base_reasons GET "${base}" perReason)
string(JSON same EQUAL "${per_reason}" "${base_reasons}")
if(NOT same)
    list(APPEND failed "per-reason counts differ from the base")
endif()
if(NOT status STREQUAL "pass")
    list(APPEND failed "recount status ${status}")
endif()
string(JSON n_inputs LENGTH "${native}" result inputs)
string(JSON n_reasons LENGTH "${base}" perReason)

# 2. A changed pin is refused (planted).
file(READ "${pins}" pins_text)
string(REGEX REPLACE "(\"path\": \"SOURCES.md\", \"sha256\": \")[0-9a-f]" "\\1x" bad "${pins_text}")
string(REPLACE "\"sha256\": \"x" "\"sha256\": \"0" bad "${bad}")
if(bad STREQUAL pins_text)
    message(FATAL_ERROR "r6_citations_recount: the planted pin change did not apply")
endif()
file(WRITE "${WORK}/changed-pin.json" "${bad}")
run_check("${WORK}/changed-pin.json" o rc)
if(NOT rc EQUAL 5 OR NOT o MATCHES "sources.validation.pin" OR NOT o MATCHES "SOURCES.md sha256")
    list(APPEND failed "a changed pin was not refused (exit ${rc})")
endif()

# 3. A read file without a pin row is refused (planted).
string(REGEX REPLACE "\n  {\"path\": \"bibliography.bib\", \"sha256\": \"[0-9a-f]+\"}," "" unpinned "${pins_text}")
if(unpinned STREQUAL pins_text)
    message(FATAL_ERROR "r6_citations_recount: the planted missing row did not apply")
endif()
file(WRITE "${WORK}/missing-row.json" "${unpinned}")
run_check("${WORK}/missing-row.json" o rc)
if(NOT rc EQUAL 5 OR NOT o MATCHES "bibliography.bib has no pinned sha256")
    list(APPEND failed "an unpinned read was not refused (exit ${rc})")
endif()

# 4. A changed baseline value is seen (planted).
string(JSON changed SET "${base_reasons}" C01-R1 99999)
string(JSON same EQUAL "${per_reason}" "${changed}")
if(same)
    list(APPEND failed "a planted per-reason difference was not seen")
endif()

if(failed)
    message(FATAL_ERROR "r6_citations_recount: ${failed}")
endif()
message("r6_citations_recount: OK ${counted} counted links, ${gated} provenance-gated, ${n_reasons} reasons, ${n_inputs} pinned files; changed pin and unpinned read refused")
