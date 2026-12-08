# research.r6_e32_fixtures (chore C59, owner option A 2026-12-08): E32's registered album fixtures
# (tests/fixtures/r6/album-reuse, tests/fixtures/r6/album-briefs) equal their regeneration by `mg_evidence fixtures
# e32`, byte for byte; two generator runs give byte-identical files; planted changes are caught (one changed byte in
# pairs.json, one changed byte in a brief, an extra brief file, a missing manifest). Reads the repository's songs and
# fixtures only (never out/ or the holdout); writes only below WORK.
#   cmake -DEXE=<mg_evidence> -DSRC=<repository root> -DWORK=<dir> -P fixtures_e32.cmake
cmake_minimum_required(VERSION 3.25)
foreach(v EXE SRC WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "fixtures_e32: -D${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(failures "")

macro(expect cond label)
    set(_ok FALSE)
    cmake_language(EVAL CODE "if(${cond})
set(_ok TRUE)
endif()")
    if(_ok)
        message(STATUS "ok: ${label}")
    else()
        list(APPEND failures "${label}")
        message(STATUS "FAIL: ${label}")
    endif()
endmacro()

function(run name)
    execute_process(COMMAND "${EXE}" fixtures e32 ${ARGN} --json RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err
                    TIMEOUT 300)
    set(${name}_RC "${rc}" PARENT_SCOPE)
    set(${name}_OUT "${out}" PARENT_SCOPE)
endfunction()

set(REUSE tests/fixtures/r6/album-reuse)
set(BRIEFS tests/fixtures/r6/album-briefs)

# 1. the committed fixtures equal their regeneration
run(c --root "${SRC}" --check)
expect("c_RC EQUAL 0" "committed fixtures equal their regeneration (exit ${c_RC}): ${c_OUT}")

# 2. two runs give byte-identical files, equal to the committed ones
run(g1 --root "${SRC}" --out "${WORK}/g1")
run(g2 --root "${SRC}" --out "${WORK}/g2")
expect("g1_RC EQUAL 0 AND g2_RC EQUAL 0" "two generator runs exit 0 (${g1_RC}, ${g2_RC})")
file(GLOB_RECURSE gen RELATIVE "${WORK}/g1" "${WORK}/g1/*")
list(LENGTH gen ngen)
expect("ngen EQUAL 28" "28 generated files (24 briefs, pairs, bible, none, MANIFEST; got ${ngen})")
set(same TRUE)
foreach(rel IN LISTS gen)
    file(SHA256 "${WORK}/g1/${rel}" h1)
    file(SHA256 "${WORK}/g2/${rel}" h2)
    file(SHA256 "${SRC}/${rel}" h0)
    if(NOT h1 STREQUAL h2 OR NOT h1 STREQUAL h0)
        set(same FALSE)
        message(STATUS "differs: ${rel}")
    endif()
endforeach()
expect("same" "both runs byte-identical to each other and to the committed files")

# 3. counts per fold, from the manifest
file(READ "${SRC}/${REUSE}/MANIFEST.json" man)
foreach(f A B)
    string(JSON nr GET "${man}" counts pairs ${f} reuse)
    string(JSON nu GET "${man}" counts pairs ${f} unrelated)
    expect("nr EQUAL 100 AND nu EQUAL 20" "fold ${f}: 100 reuse and 20 unrelated pairs (${nr}, ${nu})")
endforeach()
string(JSON nb GET "${man}" counts briefs)
expect("nb EQUAL 24" "24 album briefs (${nb})")

# 4. planted roots: a copy of the songs and fixtures with one change each
function(plant name)
    set(r "${WORK}/${name}")
    file(MAKE_DIRECTORY "${r}/tests/fixtures/r6/main")
    file(COPY "${SRC}/tests/fixtures/r6/main/songs" DESTINATION "${r}/tests/fixtures/r6/main")
    file(COPY "${SRC}/${REUSE}" "${SRC}/${BRIEFS}" DESTINATION "${r}/tests/fixtures/r6")
endfunction()

# file(WRITE) on Windows writes CR LF here; file(CONFIGURE ... NEWLINE_STYLE UNIX) keeps the planted copy LF, so the
# only difference from the committed bytes is the planted one (the fixtures hold no @ and no #cmakedefine).
function(lf_write file content)
    file(CONFIGURE OUTPUT "${file}" CONTENT "${content}" @ONLY NEWLINE_STYLE UNIX)
endfunction()

function(flip_one_byte file)  # the first "reuse" value becomes "reusf": exactly one byte changes
    file(READ "${file}" t)
    string(FIND "${t}" "\"kind\": \"reuse\"" at)
    math(EXPR at "${at} + 13")
    string(SUBSTRING "${t}" 0 ${at} head)
    math(EXPR rest "${at} + 1")
    string(SUBSTRING "${t}" ${rest} -1 tail)
    lf_write("${file}" "${head}f${tail}")
endfunction()

plant(control)
run(p0 --root "${WORK}/control" --check)
expect("p0_RC EQUAL 0" "an unchanged copy passes the check (exit ${p0_RC})")

plant(byte)
flip_one_byte("${WORK}/byte/${REUSE}/pairs.json")
file(SIZE "${WORK}/byte/${REUSE}/pairs.json" s1)
file(SIZE "${SRC}/${REUSE}/pairs.json" s0)
run(p1 --root "${WORK}/byte" --check)
expect("p1_RC EQUAL 5 AND s1 EQUAL s0 AND p1_OUT MATCHES \"differs tests/fixtures/r6/album-reuse/pairs.json\""
       "one changed byte in pairs.json is caught (exit ${p1_RC})")

plant(brief)
file(READ "${WORK}/brief/${BRIEFS}/album-07.json" t)
string(REPLACE "\"E31 album 07\"" "\"E31 album 0X\"" t "${t}")
lf_write("${WORK}/brief/${BRIEFS}/album-07.json" "${t}")
run(p2 --root "${WORK}/brief" --check)
expect("p2_RC EQUAL 5 AND p2_OUT MATCHES \"differs tests/fixtures/r6/album-briefs/album-07.json\""
       "one changed byte in a brief is caught (exit ${p2_RC})")

plant(extra)
file(WRITE "${WORK}/extra/${BRIEFS}/album-25.json" "{}\n")
run(p3 --root "${WORK}/extra" --check)
expect("p3_RC EQUAL 5 AND p3_OUT MATCHES \"unexpected tests/fixtures/r6/album-briefs/album-25.json\""
       "an extra brief file is caught (exit ${p3_RC})")

plant(missing)
file(REMOVE "${WORK}/missing/${REUSE}/MANIFEST.json")
run(p4 --root "${WORK}/missing" --check)
expect("p4_RC EQUAL 5 AND p4_OUT MATCHES \"missing tests/fixtures/r6/album-reuse/MANIFEST.json\""
       "a missing manifest is caught (exit ${p4_RC})")

file(REMOVE_RECURSE "${WORK}")
if(failures)
    list(LENGTH failures n)
    message(FATAL_ERROR "r6_e32_fixtures: ${n} failure(s): ${failures}")
endif()
message(STATUS "r6_e32_fixtures: OK")
