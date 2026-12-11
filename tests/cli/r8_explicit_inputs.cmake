# MG-1022 (Round 8 F07-4, R8F07-AC04 part) cli.r8_explicit_inputs (cmake -P, offline, both hosts): the studio research
# readers take their inputs only from explicit options and never fall back to a docs/ path.
#  - 6 equal-output cases: corpus attributes, corpus holdout-verify, corpus taxonomy, stats power --entry, theory fixtures
#    check and write-manifest, run in a root WITHOUT docs/ (inputs under inputs/) and in a reference root holding the
#    same files at their old docs locations, named with the same options: same exit code, same stdout and same written
#    files. One field records the given input path by design and is compared as that path instead: taxonomy
#    result.inputs.p1.path (root-relative). attributes reports outcome "differs" in both roots (the synthetic sidecars
#    match neither regeneration; its stdout names no input path), so its rows counts prove the inputs were read.
#  - 9 missing-input cases (attributes x3, holdout-verify, taxonomy, stats power --entry, theory fixtures check,
#    check-definitions, write-manifest): exit 2, studio.usage.input_missing, the option named, nothing written.
#  - 1 docs-default case: the reference root holds every old docs file and the options are left out: still refused.
# Inputs are synthetic or committed development fixtures (tests/fixtures/r7/corpus/planted, tests/r6/stats/r7/data,
# tests/r6/theory/fixtures and the frozen definitions); nothing here touches the sealed holdout or its backup.
# Usage: cmake -DWS=<midigenesis_ws> -DCORE=<midigenesis_studio_core> -DREPO=<source> -DWORK=<scratch> -P this file
cmake_minimum_required(VERSION 3.25)
foreach(_v WS CORE REPO WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "r8_explicit_inputs: -D${_v}= is required")
    endif()
endforeach()
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
function(studio exe out_var rc_var)
    execute_process(COMMAND "${exe}" studio ${ARGN} --json OUTPUT_VARIABLE _o ERROR_VARIABLE _e RESULT_VARIABLE _rc)
    set(${out_var} "${_o}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

set(FIX "${REPO}/tests/fixtures/r7/corpus/planted")
set(DOCS_TUNING "docs/lab/engineering/protocol/prompts/tuning.json")
set(DOCS_HOLDOUT "docs/lab/engineering/protocol/prompts/holdout.json")
set(DOCS_PREREG "docs/lab/engineering/protocol/preregistration-v1.json")
set(DOCS_EVIDENCE "docs/lab/engineering/rounds/round6/evidence-build.json")
set(DOCS_P1 "docs/lab/p1/RESULTS.md")
set(DOCS_EXPERIMENTS "docs/lab/round6/experiments-r6.md")
set(DOCS_DEFS "docs/lab/engineering/rounds/round6/contracts/theory-definitions.md")

file(REMOVE_RECURSE "${WORK}")
set(A "${WORK}/nodocs")
set(B "${WORK}/reference")

# ---- the shared tree of both roots (no input file in it) ----
foreach(_root "${A}" "${B}")
    file(COPY "${FIX}/ev" "${FIX}/registry.json" DESTINATION "${_root}")
    file(COPY "${FIX}/scripts/experiments/corpus_sources.json" DESTINATION "${_root}/scripts/experiments")
    # synthetic sidecars that match no regeneration (outcome differs in both roots)
    file(WRITE "${_root}/scripts/experiments/prompt_attributes.json" "{}\n")
    file(WRITE "${_root}/scripts/experiments/holdout_attributes.json" "{}\n")
    file(COPY "${REPO}/tests/r6/theory/fixtures" DESTINATION "${_root}/tests/r6/theory")
    # a holdout stand-in (tests/fixtures/r6/holdout layout) whose unseal record names another commit than the
    # evidence-build record: outcome unseal_not_after_freeze, decided before any git query
    set(_h "${_root}/tests/fixtures/r6/holdout")
    file(WRITE "${_h}/briefs/a.txt" "a synthetic brief\n")
    file(SHA256 "${_h}/briefs/a.txt" _sha)
    set(_line "${_sha}  briefs/a.txt")
    string(SHA256 _set "${_line}")
    # LF only: file(WRITE) writes CRLF on Windows here and the record parser refuses a CR
    file(CONFIGURE OUTPUT "${_h}/sealed.sha256" CONTENT "${_line}\nset ${_set}\n" NEWLINE_STYLE UNIX)
    file(CONFIGURE OUTPUT "${_h}/unseal.json" NEWLINE_STYLE UNIX CONTENT
         "{\"evidence_source_commit\": \"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\", \"excluded\": [], \"schema\": \"midigenesis.r6.holdout_unseal.v1\", \"set_sha256\": \"${_set}\"}\n")
endforeach()
# ---- the inputs: under inputs/ in A, at the old docs locations in B ----
set(_evidence "{\"schema\": \"midigenesis.r6.evidence_build.v1\", \"source_commit\": \"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb\"}\n")
function(place root rel src)
    get_filename_component(_dir "${root}/${rel}" DIRECTORY)
    file(MAKE_DIRECTORY "${_dir}")
    file(COPY_FILE "${src}" "${root}/${rel}")
endfunction()
file(WRITE "${WORK}/evidence-build.json" "${_evidence}")
set(_inputs
    "${DOCS_TUNING}|inputs/tuning.json|${FIX}/prompts/tuning.json"
    "${DOCS_HOLDOUT}|inputs/holdout.json|${FIX}/prompts/holdout.json"
    "${DOCS_PREREG}|inputs/prereg.json|${FIX}/prereg.json"
    "${DOCS_EVIDENCE}|inputs/evidence-build.json|${WORK}/evidence-build.json"
    "${DOCS_P1}|inputs/RESULTS.md|${FIX}/RESULTS.md"
    "${DOCS_EXPERIMENTS}|inputs/experiments.md|${REPO}/tests/r6/stats/r7/data/power-entries.md"
    "${DOCS_DEFS}|inputs/theory-definitions.md|${REPO}/${DOCS_DEFS}")
foreach(_row IN LISTS _inputs)
    string(REPLACE "|" ";" _row "${_row}")
    list(GET _row 0 _docs)
    list(GET _row 1 _plain)
    list(GET _row 2 _src)
    place("${B}" "${_docs}" "${_src}")
    place("${A}" "${_plain}" "${_src}")
endforeach()
if(EXISTS "${A}/docs")
    fail("the no-docs root has a docs folder")
endif()

# The option values of one root: R_<name> = the input's path in that root.
macro(inputs_of root)
    if("${root}" STREQUAL "${A}")
        set(R_TUNING "${A}/inputs/tuning.json")
        set(R_HOLDOUT "${A}/inputs/holdout.json")
        set(R_PREREG "${A}/inputs/prereg.json")
        set(R_EVIDENCE "${A}/inputs/evidence-build.json")
        set(R_P1 "${A}/inputs/RESULTS.md")
        set(R_EXPERIMENTS "${A}/inputs/experiments.md")
        set(R_DEFS "${A}/inputs/theory-definitions.md")
    else()
        set(R_TUNING "${B}/${DOCS_TUNING}")
        set(R_HOLDOUT "${B}/${DOCS_HOLDOUT}")
        set(R_PREREG "${B}/${DOCS_PREREG}")
        set(R_EVIDENCE "${B}/${DOCS_EVIDENCE}")
        set(R_P1 "${B}/${DOCS_P1}")
        set(R_EXPERIMENTS "${B}/${DOCS_EXPERIMENTS}")
        set(R_DEFS "${B}/${DOCS_DEFS}")
    endif()
endmacro()

# run_case(<case> <root> <out_dir> <out_var> <rc_var>): one equal-output command in one root.
function(run_case exe case root outdir out_var rc_var)
    inputs_of("${root}")
    file(MAKE_DIRECTORY "${outdir}")
    if(case STREQUAL "attributes")
        studio("${exe}" _o _rc corpus attributes --root "${root}" --tuning-prompts "${R_TUNING}" --holdout-prompts "${R_HOLDOUT}"
               --preregistration "${R_PREREG}")
    elseif(case STREQUAL "holdout_verify")
        studio("${exe}" _o _rc corpus holdout-verify --root "${root}" --evidence-build "${R_EVIDENCE}")
    elseif(case STREQUAL "taxonomy")
        studio("${exe}" _o _rc corpus taxonomy --root "${root}" --registry "${root}/registry.json" --p1 "${R_P1}"
               --json-out "${outdir}/taxonomy.json" --md "${outdir}/taxonomy.md")
    elseif(case STREQUAL "stats_power")
        studio("${exe}" _o _rc stats power --entry E02 --experiments "${R_EXPERIMENTS}" --params "{\"searches\": false}" --reps 2000)
    elseif(case STREQUAL "theory_check")
        studio("${exe}" _o _rc theory fixtures check --root "${root}" --definitions "${R_DEFS}" --no-regenerate)
    elseif(case STREQUAL "theory_write_manifest")
        studio("${exe}" _o _rc theory fixtures write-manifest --root "${root}" --definitions "${R_DEFS}" --out "${outdir}")
    endif()
    set(${out_var} "${_o}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

# Files written under a folder: "<relative path> <sha256>" lines, sorted.
function(tree_listing dir out_var)
    set(_lines "")
    if(EXISTS "${dir}")
        file(GLOB_RECURSE _files RELATIVE "${dir}" "${dir}/*")
        list(SORT _files)
        foreach(_f IN LISTS _files)
            file(SHA256 "${dir}/${_f}" _s)
            list(APPEND _lines "${_f} ${_s}")
        endforeach()
    endif()
    set(${out_var} "${_lines}" PARENT_SCOPE)
endfunction()

set(_equal 0)
set(_cases attributes holdout_verify taxonomy stats_power theory_check theory_write_manifest)
foreach(_exe "${WS}" "${CORE}")
    get_filename_component(_host "${_exe}" NAME_WE)
    set(_host_equal 0)
    foreach(_case IN LISTS _cases)
        run_case("${_exe}" ${_case} "${A}" "${WORK}/out/${_host}/${_case}/a" _oa _rca)
        run_case("${_exe}" ${_case} "${B}" "${WORK}/out/${_host}/${_case}/b" _ob _rcb)
        if(NOT _rca EQUAL 0)
            fail("${_host} ${_case}: exit ${_rca} without docs: ${_oa}")
            continue()
        endif()
        if(_case STREQUAL "taxonomy")
            string(JSON _pa ERROR_VARIABLE _e1 GET "${_oa}" result inputs p1 path)
            string(JSON _pb ERROR_VARIABLE _e2 GET "${_ob}" result inputs p1 path)
            if(NOT _pa STREQUAL "inputs/RESULTS.md" OR NOT _pb STREQUAL "${DOCS_P1}")
                fail("${_host} taxonomy: inputs.p1.path names the given file ('${_pa}', '${_pb}')")
            endif()
            string(JSON _oa ERROR_VARIABLE _e3 REMOVE "${_oa}" result inputs p1 path)
            string(JSON _ob ERROR_VARIABLE _e4 REMOVE "${_ob}" result inputs p1 path)
            # the written-file records (taxonomy.json and taxonomy.md) hash that path too: drop their sizes and
            # hashes (the files themselves are compared below with the path normalised)
            foreach(_side a b)
                foreach(_wi 0 1)
                    string(JSON _wname ERROR_VARIABLE _e6 GET "${_o${_side}}" result written ${_wi} name)
                    if(NOT _wname MATCHES "^taxonomy\\.(json|md)$")
                        fail("${_host} taxonomy: written[${_wi}] is '${_wname}'")
                    endif()
                    string(JSON _o${_side} ERROR_VARIABLE _e7 REMOVE "${_o${_side}}" result written ${_wi} bytes)
                    string(JSON _o${_side} ERROR_VARIABLE _e8 REMOVE "${_o${_side}}" result written ${_wi} sha256)
                endforeach()
            endforeach()
            # the written files carry the same path field (corpus.py format); compare them without it
            foreach(_side a b)
                file(READ "${WORK}/out/${_host}/${_case}/${_side}/taxonomy.json" _tj)
                string(JSON _tj ERROR_VARIABLE _e5 REMOVE "${_tj}" inputs p1 path)
                file(WRITE "${WORK}/out/${_host}/${_case}/${_side}/taxonomy.json" "${_tj}")
                file(READ "${WORK}/out/${_host}/${_case}/${_side}/taxonomy.md" _tm)
                string(REPLACE "inputs/RESULTS.md" "P1FILE" _tm "${_tm}")
                string(REPLACE "${DOCS_P1}" "P1FILE" _tm "${_tm}")
                file(WRITE "${WORK}/out/${_host}/${_case}/${_side}/taxonomy.md" "${_tm}")
            endforeach()
        endif()
        if(_case STREQUAL "attributes")
            # both sidecars were compared with a regeneration from the given prompt sets, and a given path that
            # does not exist is an error (so the named files, not some default, are what is read)
            string(JSON _reasons ERROR_VARIABLE _e GET "${_oa}" result reasons)
            string(REGEX MATCHALL "differs from its regeneration" _regen "${_reasons}")
            list(LENGTH _regen _nregen)
            inputs_of("${A}")
            studio("${_exe}" _om _rcm corpus attributes --root "${A}" --tuning-prompts "${A}/inputs/absent.json"
                   --holdout-prompts "${R_HOLDOUT}" --preregistration "${R_PREREG}")
            if(NOT _nregen EQUAL 2 OR _rcm EQUAL 0)
                fail("${_host} attributes: the given prompt sets were not read (regenerations ${_nregen}, absent input exit ${_rcm})")
            endif()
        endif()
        tree_listing("${WORK}/out/${_host}/${_case}/a" _fa)
        tree_listing("${WORK}/out/${_host}/${_case}/b" _fb)
        if(NOT _rca EQUAL _rcb OR NOT _oa STREQUAL _ob OR NOT "${_fa}" STREQUAL "${_fb}")
            fail("${_host} ${_case}: not reference-equal (exit ${_rca}/${_rcb})\n  no docs: ${_oa}\n  reference: ${_ob}\n  files: ${_fa} | ${_fb}")
        else()
            math(EXPR _host_equal "${_host_equal} + 1")
        endif()
    endforeach()
    if(_host STREQUAL "midigenesis_ws")
        set(_equal ${_host_equal})
    elseif(NOT _host_equal EQUAL _equal)
        fail("the hosts differ: ${_equal} and ${_host_equal} equal cases")
    endif()
endforeach()

# ---- missing inputs: refused by name, exit 2, nothing written ----
set(_refused 0)
inputs_of("${B}")
set(_m "${WORK}/missing")
file(MAKE_DIRECTORY "${_m}")
set(_attr_all --tuning-prompts "${R_TUNING}" --holdout-prompts "${R_HOLDOUT}" --preregistration "${R_PREREG}")
# <label>|<option>|<args...> (the args leave exactly that option out)
set(_missing_cases
    "attributes-tuning|tuning-prompts|corpus,attributes,--root,${B},--holdout-prompts,${R_HOLDOUT},--preregistration,${R_PREREG}"
    "attributes-holdout|holdout-prompts|corpus,attributes,--root,${B},--tuning-prompts,${R_TUNING},--preregistration,${R_PREREG}"
    "attributes-preregistration|preregistration|corpus,attributes,--root,${B},--tuning-prompts,${R_TUNING},--holdout-prompts,${R_HOLDOUT}"
    "holdout-verify|evidence-build|corpus,holdout-verify,--root,${B}"
    "taxonomy|p1|corpus,taxonomy,--root,${B},--registry,${B}/registry.json,--json-out,${_m}/taxonomy.json,--md,${_m}/taxonomy.md"
    "stats-power-entry|experiments|stats,power,--entry,E02"
    "theory-check|definitions|theory,fixtures,check,--root,${B},--no-regenerate"
    "theory-check-definitions|definitions|theory,fixtures,check-definitions,--root,${B}"
    "theory-write-manifest|definitions|theory,fixtures,write-manifest,--root,${B},--out,${_m}")
foreach(_exe "${WS}" "${CORE}")
    get_filename_component(_host "${_exe}" NAME_WE)
    foreach(_row IN LISTS _missing_cases)
        string(FIND "${_row}" "|" _p1)
        string(SUBSTRING "${_row}" 0 ${_p1} _label)
        math(EXPR _s1 "${_p1} + 1")
        string(SUBSTRING "${_row}" ${_s1} -1 _rest)
        string(FIND "${_rest}" "|" _p2)
        string(SUBSTRING "${_rest}" 0 ${_p2} _option)
        math(EXPR _s2 "${_p2} + 1")
        string(SUBSTRING "${_rest}" ${_s2} -1 _args)
        string(REPLACE "," ";" _args "${_args}")
        studio("${_exe}" _o _rc ${_args})
        string(JSON _code ERROR_VARIABLE _e GET "${_o}" error code)
        string(JSON _msg ERROR_VARIABLE _e GET "${_o}" error message)
        string(FIND "${_msg}" "missing input --${_option} (" _named)
        tree_listing("${_m}" _written)
        if(NOT _rc EQUAL 2 OR NOT _code STREQUAL "studio.usage.input_missing" OR _named EQUAL -1 OR _written)
            fail("${_host} ${_label}: exit ${_rc}, code '${_code}', message '${_msg}', written '${_written}'")
        elseif(_host STREQUAL "midigenesis_ws")
            math(EXPR _refused "${_refused} + 1")
        endif()
    endforeach()
    # all three attribute inputs missing: one line per option, in contract order
    studio("${_exe}" _o _rc corpus attributes --root "${B}")
    string(JSON _msg ERROR_VARIABLE _e GET "${_o}" error message)
    set(_want "missing input --tuning-prompts (tuning prompt set)\nmissing input --holdout-prompts (holdout prompt set)\nmissing input --preregistration (preregistration record)")
    if(NOT _rc EQUAL 2 OR NOT _msg STREQUAL _want)
        fail("${_host} attributes without any input: exit ${_rc}, message '${_msg}'")
    endif()
endforeach()

# ---- the old docs files are present (reference root) but the options are left out: still refused ----
set(_ignored 0)
studio("${WS}" _o _rc corpus taxonomy --root "${B}" --registry "${B}/registry.json")
string(JSON _code ERROR_VARIABLE _e GET "${_o}" error code)
if(EXISTS "${B}/${DOCS_P1}" AND _rc EQUAL 2 AND _code STREQUAL "studio.usage.input_missing")
    set(_ignored 1)
else()
    fail("taxonomy with docs/lab/p1/RESULTS.md present and no --p1: exit ${_rc}, code '${_code}'")
endif()

if(_failures)
    message(FATAL_ERROR "r8_explicit_inputs: ${_failures} failure(s)")
endif()
message(STATUS "r8_explicit_inputs: OK (${_equal}/6 equal, ${_refused}/9 refused by name, ${_ignored}/1 docs default ignored)")
