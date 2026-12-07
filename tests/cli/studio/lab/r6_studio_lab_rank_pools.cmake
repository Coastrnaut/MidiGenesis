# Chore C28 cli.r6_studio_lab_rank_pools: `studio lab rank` pools through midigenesis_ws (cmake -P, offline, development
# and planted inputs only; no registered song, no holdout):
#  - a real development pool of 32 seeds (tests/fixtures/mgl/genres/pop.mgl at seeds 1..32, --plan --seeds) ranked by
#    pareto, composite, chebyshev and sweep, each identical twice: 32 candidates, 32 compiled, nothing excluded;
#  - the same pool as pool.json {plan, seeds} (the E11 runner's pool form) gives the same ranking; repeated
#    --compile-seed gives one candidate per seed; listed files ({candidates: [{file, seed}]}) and one --compile-seed
#    per .mgl file compile each file at its own seed;
#  - a planted plan whose notes do not depend on the seed (explicit theme only): all 32 seeds give identical notes and
#    the pool still counts 32 candidates; every ranker's top pick is the lowest seed (ties go to the lowest seed);
#  - a file that does not compile is reported in pool.excluded and left out; a pool where nothing compiles exits 5;
#  - a planted prompt_attributes.json beside pool.json (made unreadable first) changes nothing: the answers are
#    byte-identical to the pool without it and lab rank never fails on it;
#  - usage and validation refusals: count mismatch, both --seeds and repeated --compile-seed, --pool with --plan, a
#    pool.json without seeds (exit 5 naming the key and pool.json), seeds given beside pool.json.
# Inputs: -DWS= -DREPO=<source root> -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

function(run_rank out_var rc_var)
    execute_process(COMMAND "${WS}" studio lab rank ${ARGN} --json OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

macro(check_twice out label)
    run_rank(_a _ra ${ARGN})
    run_rank(_b _rb ${ARGN})
    if(NOT _ra EQUAL 0 OR NOT _rb EQUAL 0)
        fail("${label}: exit ${_ra}/${_rb}: ${_a}")
    elseif(NOT _a STREQUAL _b)
        fail("${label}: two runs differ")
    endif()
    set(${out} "${_a}")
endmacro()

macro(expect_exit want label)
    run_rank(_o _rc ${ARGN})
    if(NOT _rc EQUAL ${want})
        fail("${label}: exit ${_rc}, want ${want}: ${_o}")
    endif()
endmacro()

# pool_counts(<json> <label> <candidates> <compiled> <excluded> <mode>)
function(pool_counts json label nc ncomp nexc mode)
    string(JSON _n ERROR_VARIABLE _e1 LENGTH "${json}" result candidates)
    string(JSON _c ERROR_VARIABLE _e2 GET "${json}" result pool compiled)
    string(JSON _x ERROR_VARIABLE _e3 LENGTH "${json}" result pool excluded)
    string(JSON _m ERROR_VARIABLE _e4 GET "${json}" result pool mode)
    string(JSON _o ERROR_VARIABLE _e5 LENGTH "${json}" result ranking order)
    if(_e1 OR _e2 OR _e3 OR _e4 OR NOT _n EQUAL ${nc} OR NOT _c EQUAL ${ncomp} OR NOT _x EQUAL ${nexc} OR NOT _m STREQUAL "${mode}"
       OR NOT _o EQUAL ${nc})
        message(STATUS "FAIL: ${label}: want ${nc} candidates, ${ncomp} compiled, ${nexc} excluded, mode ${mode}; got ${_n}, ${_c}, ${_x}, ${_m}, order ${_o}")
        set(_pool_bad 1 PARENT_SCOPE)
    endif()
endfunction()
macro(expect_pool json label nc ncomp nexc mode)
    set(_pool_bad 0)
    pool_counts("${json}" "${label}" ${nc} ${ncomp} ${nexc} ${mode})
    if(_pool_bad)
        math(EXPR _failures "${_failures} + 1")
    endif()
endmacro()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/e11" "${WORK}/attr" "${WORK}/files" "${WORK}/listed" "${WORK}/broken" "${WORK}/nokey" "${WORK}/fixed")
set(_dev "${REPO}/tests/fixtures/mgl/genres/pop.mgl")
set(_seeds "")
foreach(i RANGE 1 32)
    list(APPEND _seeds ${i})
endforeach()
string(REPLACE ";" ", " _seed_json "${_seeds}")

# ---- a real development pool of 32 seeds, all four rankers ----
foreach(ranker pareto composite chebyshev sweep)
    check_twice(_rk "dev pool ${ranker}" --plan "${_dev}" --seeds 1..32 --ranker ${ranker})
    expect_pool("${_rk}" "dev pool ${ranker}" 32 32 0 plan_seeds)
    string(JSON _first ERROR_VARIABLE _e GET "${_rk}" result candidates 0)
    string(JSON _sha ERROR_VARIABLE _e2 GET "${_rk}" result pool members 0 sha256)
    if(NOT _first STREQUAL "seed-01" OR NOT _sha MATCHES "^[0-9a-f]+$")
        fail("dev pool ${ranker}: candidates in seed order from seed-01 with the plan's sha256: ${_first} ${_sha}")
    endif()
    if(ranker STREQUAL "composite")
        set(_dev_composite "${_rk}")
        file(WRITE "${WORK}/dev-composite.json" "${_rk}")
    endif()
endforeach()
string(JSON _rk1 GET "${_dev_composite}" result ranking order 0 values)
string(JSON _rk2 GET "${_dev_composite}" result ranking order 31 values)
if(_rk1 STREQUAL _rk2)
    fail("dev pool: the seeds of pop.mgl should realise different songs (first and last values are equal)")
endif()

# ---- the E11 pool form: pool.json {plan, seeds} ----
file(WRITE "${WORK}/e11/pool.json" "{\"plan\": \"${_dev}\", \"seeds\": [${_seed_json}]}\n")
check_twice(_pj "pool.json composite" --pool "${WORK}/e11" --ranker composite)
expect_pool("${_pj}" "pool.json composite" 32 32 0 plan_seeds)
string(JSON _r_a GET "${_dev_composite}" result ranking)
string(JSON _r_b GET "${_pj}" result ranking)
string(JSON _src GET "${_pj}" result pool source)
if(NOT _r_a STREQUAL _r_b OR NOT _src STREQUAL "pool.json")
    fail("pool.json: the ranking must equal the --plan --seeds ranking (source ${_src})")
endif()

# ---- a planted prompt_attributes.json beside pool.json changes nothing and is never read ----
file(COPY "${WORK}/e11/pool.json" DESTINATION "${WORK}/attr")
foreach(ranker composite pareto)
    run_rank(_before _rb0 --pool "${WORK}/attr" --ranker ${ranker})
    set(_before_${ranker} "${_before}")
endforeach()
file(WRITE "${WORK}/attr/prompt_attributes.json" "{\"planted\": \"attribute verdicts lab rank must never open\", \"seed-01\": {\"pass\": false}}\n")
file(WRITE "${WORK}/attr/holdout_attributes.json" "{\"planted\": true}\n")
set(_locked OFF)
if(CMAKE_HOST_WIN32)
    # The test's PATH is the Qt bin folder plus the configure-time PATH: name icacls by its System32 path.
    find_program(_icacls NAMES icacls HINTS "$ENV{SystemRoot}/System32" "$ENV{WINDIR}/System32" "C:/Windows/System32" NO_DEFAULT_PATH)
    if(NOT _icacls)
        find_program(_icacls NAMES icacls)
    endif()
    foreach(f prompt_attributes.json holdout_attributes.json)
        file(TO_NATIVE_PATH "${WORK}/attr/${f}" _native)
        execute_process(COMMAND "${_icacls}" "${_native}" /deny "*S-1-1-0:(RD)" OUTPUT_VARIABLE _ico ERROR_VARIABLE _ice RESULT_VARIABLE _ic)
        if(NOT _ic EQUAL 0)
            message(STATUS "icacls ${f}: ${_ic} ${_ice}")
        endif()
    endforeach()
else()
    execute_process(COMMAND chmod 000 "${WORK}/attr/prompt_attributes.json" "${WORK}/attr/holdout_attributes.json")
endif()
# cmake -E cat exits 0 even when it cannot read, so unreadable means: the planted text does not come back.
execute_process(COMMAND "${CMAKE_COMMAND}" -E cat "${WORK}/attr/prompt_attributes.json" OUTPUT_VARIABLE _cat_out ERROR_QUIET)
if(NOT _cat_out MATCHES "planted")
    set(_locked ON)
endif()
foreach(ranker composite pareto)
    run_rank(_after _ra0 --pool "${WORK}/attr" --ranker ${ranker})
    if(NOT _ra0 EQUAL 0 OR NOT _after STREQUAL _before_${ranker})
        fail("planted attribute files changed lab rank ${ranker} (exit ${_ra0}): ${_after}")
    endif()
endforeach()
if(CMAKE_HOST_WIN32 AND NOT _locked)
    fail("the planted prompt_attributes.json could not be made unreadable (icacls), so not-opened is not shown")
endif()
if(CMAKE_HOST_WIN32)
    foreach(f prompt_attributes.json holdout_attributes.json)
        file(TO_NATIVE_PATH "${WORK}/attr/${f}" _native)
        execute_process(COMMAND "${_icacls}" "${_native}" /remove:d "*S-1-1-0" OUTPUT_QUIET ERROR_QUIET)
    endforeach()
else()
    execute_process(COMMAND chmod 644 "${WORK}/attr/prompt_attributes.json" "${WORK}/attr/holdout_attributes.json")
endif()
message(STATUS "planted attribute files unreadable during the run: ${_locked}")

# ---- repeated --compile-seed: one candidate per seed ----
check_twice(_rep "repeated --compile-seed" --plan "${_dev}" --compile-seed 7 --compile-seed 3 --compile-seed 12 --ranker composite)
expect_pool("${_rep}" "repeated --compile-seed" 3 3 0 plan_seeds)
string(JSON _c0 GET "${_rep}" result candidates 0)
string(JSON _c2 GET "${_rep}" result candidates 2)
if(NOT _c0 STREQUAL "seed-03" OR NOT _c2 STREQUAL "seed-12")
    fail("repeated --compile-seed: candidates in seed order seed-03 .. seed-12: ${_c0} ${_c2}")
endif()

# ---- one --compile-seed per .mgl file of the pool, and listed files ----
configure_file("${_dev}" "${WORK}/files/a.mgl" COPYONLY)
configure_file("${REPO}/tests/fixtures/mgl/genres/rock.mgl" "${WORK}/files/b.mgl" COPYONLY)
check_twice(_fs "files per seed" --pool "${WORK}/files" --compile-seed 9 --compile-seed 4 --ranker chebyshev)
expect_pool("${_fs}" "files per seed" 2 2 0 files_per_seed)
string(JSON _f0 GET "${_fs}" result pool members 0 id)
string(JSON _s0 GET "${_fs}" result pool members 0 seed)
if(NOT _f0 STREQUAL "seed-4-b.mgl" OR NOT _s0 EQUAL 4)
    fail("files per seed: b.mgl (second in name order) gets seed 4 and sorts first: ${_f0} ${_s0}")
endif()
run_rank(_one _r1 --pool "${WORK}/files" --compile-seed 9 --ranker chebyshev)
expect_pool("${_one}" "files at one seed (MG-720 form)" 2 2 0 files)
string(JSON _id0 GET "${_one}" result candidates 0)
if(NOT _id0 STREQUAL "a.mgl")
    fail("files at one seed: ids stay the file names: ${_id0}")
endif()
file(WRITE "${WORK}/listed/bad.mgl" "MGL 1\nCOMPOSITION \"Broken\"\nTRACK X { ENGINE no_such_engine_c28; }\nTHIS IS NOT MGL\n")
file(WRITE "${WORK}/listed/pool.json"
     "{\"candidates\": [{\"file\": \"${_dev}\", \"seed\": 2}, {\"file\": \"bad.mgl\", \"seed\": 1}, {\"file\": \"${_dev}\", \"seed\": 1}]}\n")
check_twice(_ls "listed with one broken file" --pool "${WORK}/listed" --ranker sweep)
expect_pool("${_ls}" "listed with one broken file" 2 2 1 listed)
string(JSON _xid ERROR_VARIABLE _e GET "${_ls}" result pool excluded 0 id)
string(JSON _xcode ERROR_VARIABLE _e2 GET "${_ls}" result pool excluded 0 code)
if(NOT _xid STREQUAL "seed-1-bad.mgl" OR NOT _xcode MATCHES "^studio[.]validation[.]")
    fail("listed: the broken file is reported with its code: ${_xid} ${_xcode}")
endif()
file(COPY "${WORK}/listed/bad.mgl" DESTINATION "${WORK}/broken")
file(WRITE "${WORK}/broken/pool.json" "{\"candidates\": [{\"file\": \"bad.mgl\", \"seed\": 1}, {\"file\": \"bad.mgl\", \"seed\": 2}]}\n")
run_rank(_none _rn --pool "${WORK}/broken" --ranker composite)
string(JSON _code ERROR_VARIABLE _e GET "${_none}" error code)
if(NOT _rn EQUAL 5 OR NOT _code STREQUAL "studio.validation.lab.pool_none_compiles")
    fail("no candidate compiles: exit ${_rn} code ${_code} (want 5, studio.validation.lab.pool_none_compiles)")
endif()

# ---- planted: a plan whose notes do not depend on the seed ----
file(WRITE "${WORK}/fixed/fixed.mgl" "MGL 1
COMPOSITION \"Fixed Line\"
KEY C_MAJOR
TEMPO 100
METER 4/4
SECTION A 4 BARS { TYPE VERSE; ENERGY 0.5; HARMONY h }
HARMONY h { I | IV | V | I }
THEME T { MOTIF C5 D5 E5 G5 E5 D5 C5 G4; RHYTHM 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 }
TRACK LINE { ROLE LEAD; THEME T }
")
foreach(ranker pareto composite chebyshev sweep)
    check_twice(_fx "identical notes ${ranker}" --plan "${WORK}/fixed/fixed.mgl" --seeds 1..32 --ranker ${ranker})
    expect_pool("${_fx}" "identical notes ${ranker}" 32 32 0 plan_seeds)
    string(JSON _top ERROR_VARIABLE _e GET "${_fx}" result ranking order 0 id)
    string(JSON _v0 ERROR_VARIABLE _e2 GET "${_fx}" result ranking order 0 values)
    string(JSON _v9 ERROR_VARIABLE _e3 GET "${_fx}" result ranking order 9 values)
    if(NOT _top STREQUAL "seed-01" OR NOT _v0 STREQUAL _v9)
        fail("identical notes ${ranker}: identical values and the lowest seed on top: top ${_top}, values ${_v0} vs ${_v9}")
    endif()
endforeach()

# ---- refusals ----
expect_exit(2 "one --compile-seed per file: count mismatch" --pool "${WORK}/files" --compile-seed 1 --compile-seed 2 --compile-seed 3 --ranker pareto)
expect_exit(2 "--seeds and repeated --compile-seed" --plan "${_dev}" --seeds 1,2 --compile-seed 1 --compile-seed 2 --ranker pareto)
expect_exit(2 "--pool with --plan" --pool "${WORK}/files" --plan "${_dev}" --seeds 1 --ranker pareto)
expect_exit(2 "--plan without seeds" --plan "${_dev}" --ranker pareto)
expect_exit(2 "bad --seeds" --plan "${_dev}" --seeds 3..1 --ranker pareto)
expect_exit(2 "seeds beside pool.json" --pool "${WORK}/e11" --seeds 1,2 --ranker pareto)
file(WRITE "${WORK}/nokey/pool.json" "{\"plan\": \"${_dev}\"}\n")
run_rank(_nk _rnk --pool "${WORK}/nokey" --ranker pareto)
string(JSON _msg ERROR_VARIABLE _e GET "${_nk}" error message)
if(NOT _rnk EQUAL 5 OR NOT _msg MATCHES "pool[.]json: key 'seeds' missing")
    fail("pool.json without seeds: exit ${_rnk} (want 5) naming the key and the file: ${_msg}")
endif()
file(WRITE "${WORK}/nokey/pool.json" "{\"plan\": \"${_dev}\", \"seeds\": [1, 1]}\n")
expect_exit(5 "a seed listed twice" --pool "${WORK}/nokey" --ranker pareto)

if(_failures GREATER 0)
    message(FATAL_ERROR "cli.r6_studio_lab_rank_pools: ${_failures} failure(s)")
endif()
message(STATUS "cli.r6_studio_lab_rank_pools: OK")
