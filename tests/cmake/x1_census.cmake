# RP-180 #7 (rse-02, rse-05) regression.x1_census: the paper's X1 determinism census as a hash check.
#
# X1 (docs/lab/paper/experiments.md sec. 3, a1369a447:docs/lab/paper/exp/x12_run.py) ran, with the pinned midigenesis:
#   - `midigenesis mgl compile <fixture> --out <mid> --seed <s> --project <proj>` for the 20 lab MGL fixtures in
#     docs/lab/ep-pilot, docs/lab/songs and docs/lab/songs2 at seeds 1-3 (60 outputs), and
#   - `midigenesis generate --prompt <prose> --seed <s> --out <mid> --project <proj>` for the 24 held-out briefs of
#     a1369a447:docs/lab/paper/exp/briefs.json at seeds 1-3 (72 outputs; MG-1118: read from the byte-unchanged copy
#     tests/fixtures/x1_census/briefs.json, whose sha256 must equal the artifact-manifest.json pin before any command),
# and recorded only booleans (same bytes in a second process). This test runs the same 132 commands once and compares
# each input hash (fixture file bytes; brief prose string) and each SMF output hash with the committed table
# tests/fixtures/x1_census/hashes_v3.tsv (hashes_v1.tsv and hashes_v2.tsv keep the earlier outputs). A changed input, a changed MIDI byte, a missing or an extra row fails it.
# The table pins the outputs of the build it was written from (see its header), not the paper's pin 6e97dd06.
#
# Usage:
#   check: cmake -DMG=<midigenesis> -DROOT=<source dir> -DTABLE=<hashes.tsv> -DWORK=<dir> -P x1_census.cmake
#   write: cmake -DMG=<midigenesis> -DROOT=<source dir> -DWORK=<dir> -DWRITE=<hashes.tsv> -DREASON=<text> -P ...
# The table is a determinism pin (tests/fixtures/pins-manifest.json): a value never changes in place. A deliberate
# output change writes hashes_v(N+1).tsv with a reason (recorded in its header), points regression.x1_census at it and
# regenerates the pin manifest (cmake -DCLASS=pins -DREASON=... -P cmake/goldens_update.cmake), all in one commit.
# Portable: standard CMake only; no shell, cmd or PowerShell.
cmake_minimum_required(VERSION 3.25)

foreach(v MG ROOT WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "x1_census: -D${v}=... is required")
    endif()
endforeach()
if(DEFINED WRITE)
    if(NOT DEFINED REASON OR "${REASON}" STREQUAL "")
        message(FATAL_ERROR "x1_census: writing a table needs -DREASON=<why the outputs changed>")
    endif()
elseif(NOT DEFINED TABLE OR NOT EXISTS "${TABLE}")
    message(FATAL_ERROR "x1_census: -DTABLE=<hashes.tsv> is required and must exist (got '${TABLE}')")
endif()

# Relative paths are taken from the current directory (the commands run in WORK).
get_filename_component(MG "${MG}" ABSOLUTE)
get_filename_component(ROOT "${ROOT}" ABSOLUTE)
get_filename_component(WORK "${WORK}" ABSOLUTE)

include("${CMAKE_CURRENT_LIST_DIR}/x1_inputs.cmake")
set(BRIEFS tests/fixtures/x1_census/briefs.json)
# MG-1118: the artifact-manifest.json pin of the briefs; checked before any command runs.
set(BRIEFS_SHA256 3b1a61af473c1be0c3090b3daa37a0fc33b7ee4049acc3cdb88ad2ff5a124c72)
file(SHA256 "${ROOT}/${BRIEFS}" _briefs_sha)
if(NOT _briefs_sha STREQUAL BRIEFS_SHA256)
    message(FATAL_ERROR "x1_census: briefs sha256 ${_briefs_sha} != pinned ${BRIEFS_SHA256}")
endif()
set(SEEDS 1 2 3)

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

set(ROWS "")      # row ids: "<kind>\t<input>\t<seed>"
set(N_COMPILE 0)
set(N_GENERATE 0)
set(N_RUN_FAIL 0)

# run_one(<row id> <out base> <args...>): runs midigenesis, sets OUT_<idx> to the SMF hash or "run-failed".
function(run_one key base)
    # MG-1544 amendment 005: new songs get the pad and bass guard by default; X1 ran before the guard existed, so the
    # census switches it off and keeps the paper's commands and the table's bytes.
    execute_process(COMMAND "${MG}" ${ARGN} --no-guard-pad-bass --out "${base}.mid" --project "${base}.mgproj"
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err WORKING_DIRECTORY "${WORK}" TIMEOUT 300)
    if(NOT rc EQUAL 0 OR NOT EXISTS "${base}.mid")
        message("RUNFAIL ${key}: exit ${rc}: ${err}")
        set(h "run-failed")
    else()
        file(SHA256 "${base}.mid" h)
    endif()
    set(RUN_HASH "${h}" PARENT_SCOPE)
endfunction()

# ---- X1 part 1: mgl compile of the lab fixtures ----
foreach(group IN LISTS x1_groups)
    set(dir "${x1_dir_${group}}")
    file(GLOB fixtures LIST_DIRECTORIES false "${ROOT}/${dir}/*.mgl")
    list(SORT fixtures)
    foreach(f IN LISTS fixtures)
        get_filename_component(name "${f}" NAME)
        get_filename_component(stem "${f}" NAME_WE)
        # The table pins the LF bytes git stores (.gitattributes eol=lf); a checkout made before that rule may still hold
        # CRLF, so hash the text with CRLF folded to LF (same value as the stored blob in both cases).
        file(READ "${f}" in_text)
        string(REPLACE "\r\n" "\n" in_text "${in_text}")
        string(SHA256 in_hash "${in_text}")
        foreach(s IN LISTS SEEDS)
            set(key "compile\tdocs/lab/${group}/${name}\t${s}")
            run_one("${key}" "${WORK}/compile_${stem}_s${s}" mgl compile "${f}" --seed ${s})
            string(MD5 k "${key}")
            set(IN_${k} "${in_hash}")
            set(OUT_${k} "${RUN_HASH}")
            list(APPEND ROWS "${key}")
            math(EXPR N_COMPILE "${N_COMPILE} + 1")
        endforeach()
    endforeach()
endforeach()

# ---- X1 part 2: generate --prompt for the held-out briefs ----
file(READ "${ROOT}/${BRIEFS}" briefs_json)
string(JSON n_briefs LENGTH "${briefs_json}" briefs)
math(EXPR last "${n_briefs} - 1")
foreach(i RANGE 0 ${last})
    string(JSON id GET "${briefs_json}" briefs ${i} brief_id)
    string(JSON prose GET "${briefs_json}" briefs ${i} prose)
    if(prose MATCHES ";")
        message(FATAL_ERROR "x1_census: brief ${id} prose contains ';' (would split the argument)")
    endif()
    string(SHA256 in_hash "${prose}")
    foreach(s IN LISTS SEEDS)
        set(key "generate\t${id}\t${s}")
        run_one("${key}" "${WORK}/generate_${id}_s${s}" generate --prompt "${prose}" --seed ${s})
        string(MD5 k "${key}")
        set(IN_${k} "${in_hash}")
        set(OUT_${k} "${RUN_HASH}")
        list(APPEND ROWS "${key}")
        math(EXPR N_GENERATE "${N_GENERATE} + 1")
    endforeach()
endforeach()

list(LENGTH ROWS N_ROWS)

# ---- write mode ----
if(DEFINED WRITE)
    string(TIMESTAMP now "%Y-%m-%dT%H:%M:%SZ" UTC)
    execute_process(COMMAND "${MG}" --version OUTPUT_VARIABLE MG_VERSION OUTPUT_STRIP_TRAILING_WHITESPACE)
    string(REGEX REPLACE "^midigenesis " "" MG_VERSION "${MG_VERSION}")
    set(text "# X1 census hash table (RP-180 #7): checked by CTest regression.x1_census (tests/cmake/x1_census.cmake).\n")
    string(APPEND text "# Columns: kind, input (fixture path or brief id), seed, input sha256 (file bytes or prose string), SMF sha256.\n")
    string(APPEND text "# Written ${now} with midigenesis ${MG_VERSION}; reason: ${REASON}\n")
    foreach(key IN LISTS ROWS)
        string(MD5 k "${key}")
        if(OUT_${k} STREQUAL "run-failed")
            message(FATAL_ERROR "x1_census: refusing to write a table with a failed run (${key})")
        endif()
        string(APPEND text "${key}\t${IN_${k}}\t${OUT_${k}}\n")
    endforeach()
    file(WRITE "${WRITE}" "${text}")
    message("x1_census: wrote ${N_ROWS} rows (${N_COMPILE} compile, ${N_GENERATE} generate) to ${WRITE}")
    return()
endif()

# ---- check mode ----
file(STRINGS "${TABLE}" lines)
set(DEFECTS 0)
set(SEEN "")
foreach(line IN LISTS lines)
    string(REGEX REPLACE "\r$" "" line "${line}")
    if(line STREQUAL "" OR line MATCHES "^#")
        continue()
    endif()
    if(NOT line MATCHES "^([a-z]+)\t([^\t]+)\t([0-9]+)\t([0-9a-f]+)\t([0-9a-f]+)$")
        message("MALFORMED ${line}")
        math(EXPR DEFECTS "${DEFECTS} + 1")
        continue()
    endif()
    set(key "${CMAKE_MATCH_1}\t${CMAKE_MATCH_2}\t${CMAKE_MATCH_3}")
    set(want_in "${CMAKE_MATCH_4}")
    set(want_out "${CMAKE_MATCH_5}")
    string(REPLACE "\t" " " label "${key}")
    string(MD5 k "${key}")
    if(NOT DEFINED OUT_${k})
        message("EXTRA ${label}: in the table, not produced by the census")
        math(EXPR DEFECTS "${DEFECTS} + 1")
        continue()
    endif()
    list(APPEND SEEN "${k}")
    if(NOT IN_${k} STREQUAL want_in)
        message("MISMATCH input ${label}: got ${IN_${k}} want ${want_in}")
        math(EXPR DEFECTS "${DEFECTS} + 1")
    endif()
    if(NOT OUT_${k} STREQUAL want_out)
        message("MISMATCH output ${label}: got ${OUT_${k}} want ${want_out}")
        math(EXPR DEFECTS "${DEFECTS} + 1")
    endif()
endforeach()
foreach(key IN LISTS ROWS)
    string(MD5 k "${key}")
    if(NOT k IN_LIST SEEN)
        string(REPLACE "\t" " " label "${key}")
        message("MISSING ${label}: produced by the census, not in the table")
        math(EXPR DEFECTS "${DEFECTS} + 1")
    endif()
endforeach()
if(DEFECTS GREATER 0)
    message(FATAL_ERROR "x1_census: ${DEFECTS} defect(s) over ${N_ROWS} outputs")
endif()
message("x1_census: OK ${N_ROWS} outputs (${N_COMPILE} compile, ${N_GENERATE} generate) match ${TABLE}")
