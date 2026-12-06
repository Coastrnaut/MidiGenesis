# MG-747 (R6-159) cli.r6_critique_check: `midigenesis_ws studio critique check` through the executable (cmake -P,
# offline, mock fixtures only):
#  - faithful critique + facts: exit 0, outcome all_supported, 0 contradicted and 0 unsupported;
#  - planted critique + facts: exit 0, outcome unsupported_present, one contradicted, one unsupported; the result equals
#    the golden tests/r6/critique/check/golden-check.json; the JSON form ({"text": ...}) gives the same result;
#  - song mode (studio --input <mgl>): exit 0, facts_source song, the facts used are listed; the result is
#    byte-identical over two runs (the envelope revision id of a song import is per run);
#  - two runs give byte-identical stdout;
#  - a missing critique exits 3, facts that do not parse exit 4, no or two fact sources exit 2, a critique over 1 MiB
#    exits 2; every error envelope carries its code;
#  - one `studio run --script` line runs the check in song mode (batch mode).
# Inputs: -DWS= -DREPO=<source root> -DWORK=  (-DUPDATE=ON rewrites the golden from the current build; review the diff)
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

function(run_check out_var rc_var)
    execute_process(COMMAND "${WS}" studio ${ARGN} --json OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc
                    WORKING_DIRECTORY "${WORK}")
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

macro(expect_error want code label)
    run_check(_o _rc ${ARGN})
    if(NOT _rc EQUAL ${want})
        fail("${label}: exit ${_rc}, want ${want}: ${_o}")
    else()
        string(JSON _code ERROR_VARIABLE _e GET "${_o}" error code)
        if(_e OR NOT _code STREQUAL "${code}")
            fail("${label}: error code '${_code}', want ${code}")
        endif()
    endif()
endmacro()

set(_dir "${REPO}/tests/r6/critique/check")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# ---- faithful ----
run_check(_f _rf critique check --critique "${_dir}/faithful.txt" --facts "${_dir}/facts.json")
string(JSON _fo ERROR_VARIABLE _e GET "${_f}" result outcome)
string(JSON _fc ERROR_VARIABLE _e2 GET "${_f}" result counts contradicted)
string(JSON _fu ERROR_VARIABLE _e3 GET "${_f}" result counts unsupported)
if(NOT _rf EQUAL 0 OR NOT _fo STREQUAL "all_supported" OR NOT _fc EQUAL 0 OR NOT _fu EQUAL 0)
    fail("faithful: exit ${_rf}, outcome '${_fo}', contradicted ${_fc}, unsupported ${_fu}: ${_f}")
endif()

# ---- planted, twice; golden ----
run_check(_p _rp critique check --critique "${_dir}/planted.txt" --facts "${_dir}/facts.json")
run_check(_p2 _rp2 critique check --critique "${_dir}/planted.txt" --facts "${_dir}/facts.json")
string(JSON _po ERROR_VARIABLE _e GET "${_p}" result outcome)
string(JSON _pc ERROR_VARIABLE _e2 GET "${_p}" result counts contradicted)
string(JSON _pu ERROR_VARIABLE _e3 GET "${_p}" result counts unsupported)
if(NOT _rp EQUAL 0 OR NOT _po STREQUAL "unsupported_present" OR NOT _pc EQUAL 1 OR NOT _pu EQUAL 1)
    fail("planted: exit ${_rp}, outcome '${_po}', contradicted ${_pc}, unsupported ${_pu}: ${_p}")
endif()
if(NOT _p STREQUAL _p2)
    fail("planted: two runs differ")
endif()
string(JSON _pres ERROR_VARIABLE _e GET "${_p}" result)
if(UPDATE)
    file(WRITE "${_dir}/golden-check.json" "${_pres}\n")
    message(STATUS "wrote ${_dir}/golden-check.json")
elseif(NOT EXISTS "${_dir}/golden-check.json")
    fail("golden-check.json missing")
else()
    file(READ "${_dir}/golden-check.json" _golden)
    string(JSON _same ERROR_VARIABLE _e EQUAL "${_pres}" "${_golden}")
    if(_e OR NOT _same)
        fail("planted: result differs from golden-check.json: ${_pres}")
    endif()
endif()

# ---- JSON critique gives the same result ----
run_check(_j _rj critique check --critique "${_dir}/planted.json" --facts "${_dir}/facts.json")
string(JSON _jres ERROR_VARIABLE _e GET "${_j}" result)
string(JSON _same ERROR_VARIABLE _e2 EQUAL "${_jres}" "${_pres}")
if(NOT _rj EQUAL 0 OR _e OR NOT _same)
    fail("JSON critique: exit ${_rj}, result differs from the text form: ${_j}")
endif()

# ---- song mode ----
file(WRITE "${WORK}/song-critique.txt" "harmony.chord_tone_ratio is 0.12. The groove sparkle is 0.50.\n")
run_check(_s _rs critique check --critique "${WORK}/song-critique.txt" --input "${REPO}/tests/fixtures/r6/main/songs/main-01.mgl")
string(JSON _ss ERROR_VARIABLE _e GET "${_s}" result facts_source)
string(JSON _sn ERROR_VARIABLE _e2 LENGTH "${_s}" result facts facts)
string(JSON _sm ERROR_VARIABLE _e3 GET "${_s}" result matches 0 fact_id)
if(NOT _rs EQUAL 0 OR NOT _ss STREQUAL "song" OR _e2 OR _sn LESS 10 OR NOT _sm STREQUAL "M-harmony.chord_tone_ratio")
    fail("song mode: exit ${_rs}, facts_source '${_ss}', ${_sn} facts, first fact '${_sm}': ${_s}")
endif()
# song mode twice: the result is byte-identical (the envelope's revision id of the song import is per run)
run_check(_s2 _rs2 critique check --critique "${WORK}/song-critique.txt" --input "${REPO}/tests/fixtures/r6/main/songs/main-01.mgl")
string(JSON _sres ERROR_VARIABLE _e4 GET "${_s}" result)
string(JSON _sres2 ERROR_VARIABLE _e5 GET "${_s2}" result)
if(_e4 OR _e5 OR NOT _sres STREQUAL _sres2)
    fail("song mode: two runs give different results")
endif()

# ---- errors ----
expect_error(3 studio.io.critique "missing critique" critique check --critique "${WORK}/missing.txt" --facts "${_dir}/facts.json")
file(WRITE "${WORK}/bad-facts.json" "{ not json")
expect_error(4 studio.parse.facts "facts that do not parse" critique check --critique "${_dir}/planted.txt" --facts "${WORK}/bad-facts.json")
expect_error(2 studio.usage.critique_check "no fact source" critique check --critique "${_dir}/planted.txt")
expect_error(2 studio.usage.critique_check "two fact sources" critique check --critique "${_dir}/planted.txt" --facts "${_dir}/facts.json"
             --input "${REPO}/tests/fixtures/r6/main/songs/main-01.mgl")
string(REPEAT "x" 1100000 _big)
file(WRITE "${WORK}/big.txt" "${_big}")
expect_error(2 studio.usage.critique_check "critique over 1 MiB" critique check --critique "${WORK}/big.txt" --facts "${_dir}/facts.json")

# ---- batch: one script line ----
file(TO_CMAKE_PATH "${_dir}" _cdir)
# (a script runs against its opened song, so the line uses song mode: the critique only)
file(WRITE "${WORK}/script.jsonl"
     "{\"command\": \"critique check\", \"params\": {\"critique\": \"${_cdir}/planted.txt\"}}\n")
run_check(_b _rb run --script "${WORK}/script.jsonl" --transcript "${WORK}/transcript.jsonl"
          --input "${REPO}/tests/fixtures/r6/main/songs/main-01.mgl" --clock 2026-01-01T00:00:00Z --seed 1)
if(NOT _rb EQUAL 0)
    fail("studio run --script with a critique check line: exit ${_rb}: ${_b}")
else()
    file(READ "${WORK}/transcript.jsonl" _t)
    string(FIND "${_t}" "\"command\":\"critique check\",\"content_hash\"" _at)
    string(FIND "${_t}" "\"outcome\":\"completed\"" _done)
    if(_at LESS 0 OR _done LESS 0)
        fail("studio run --script: the transcript holds no completed critique check line")
    endif()
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "cli.r6_critique_check: ${_failures} failure(s)")
endif()
message("cli.r6_critique_check: OK")
