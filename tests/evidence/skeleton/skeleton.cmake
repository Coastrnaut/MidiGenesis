# MG-906 evidence.r7_skeleton: the mg_evidence skeleton (help listing, version, mg.evidence.cli/1 envelope, R6-061
# exit codes, the three canonical JSON forms against expected bytes written by Python's own json module, repeat
# identity, LF-only output). `cmake -P` with -DEXE=<mg_evidence> -DSRC=<this folder> -DWORK=<scratch dir>; planted
# fixtures only, offline, writes only below WORK.
cmake_minimum_required(VERSION 3.25)
foreach(v EXE SRC WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "skeleton: -D${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(failures "")
set(n_checks 0)

# ev(<name> args...): runs mg_evidence; sets <name>_RC, <name>_OUT (text), <name>_ERR and <name>_SHA (stdout sha256).
function(ev name)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_FILE "${WORK}/${name}.out"
                    ERROR_FILE "${WORK}/${name}.err")
    file(READ "${WORK}/${name}.out" out)
    file(READ "${WORK}/${name}.err" err)
    file(SHA256 "${WORK}/${name}.out" sha)
    # A carriage return anywhere in stdout: a "0d" at a byte boundary of the hex dump, found by plain search. The old
    # regex ^(..)*0d overflowed CMake's regex recursion once the help listing passed about 31 KB (G004 added five
    # commands).
    file(READ "${WORK}/${name}.out" hex HEX)
    set(cr FALSE)
    set(_rest "${hex}")
    set(_base 0)
    while(TRUE)
        string(FIND "${_rest}" "0d" _at)
        if(_at EQUAL -1)
            break()
        endif()
        math(EXPR _abs "${_base} + ${_at}")
        math(EXPR _odd "${_abs} % 2")
        if(_odd EQUAL 0)
            set(cr TRUE)
            break()
        endif()
        math(EXPR _next "${_at} + 1")
        string(SUBSTRING "${_rest}" ${_next} -1 _rest)
        math(EXPR _base "${_abs} + 1")
    endwhile()
    set(${name}_RC "${rc}" PARENT_SCOPE)
    set(${name}_OUT "${out}" PARENT_SCOPE)
    set(${name}_ERR "${err}" PARENT_SCOPE)
    set(${name}_SHA "${sha}" PARENT_SCOPE)
    set(${name}_CR "${cr}" PARENT_SCOPE)
endfunction()

macro(expect cond label)
    math(EXPR n_checks "${n_checks} + 1")
    # the condition is one string here: evaluate it as code so its words become if() arguments
    set(_expect_ok FALSE)
    cmake_language(EVAL CODE "if(${cond})
set(_expect_ok TRUE)
endif()")
    if(NOT _expect_ok)
        list(APPEND failures "${label}")
        message(STATUS "FAIL: ${label}")
    endif()
endmacro()

# --- help and version -------------------------------------------------------------------------------------------
ev(h1 --help --json)
ev(h2 --help --json)
expect("h1_RC EQUAL 0" "--help --json exits 0 (got ${h1_RC})")
expect("h1_SHA STREQUAL h2_SHA" "--help --json is byte-identical on repeat")
expect("NOT h1_CR" "--help --json output has no CR byte")
string(JSON schema ERROR_VARIABLE e GET "${h1_OUT}" schema)
string(JSON ok ERROR_VARIABLE e GET "${h1_OUT}" ok)
string(JSON envs ERROR_VARIABLE e GET "${h1_OUT}" result envelope_schema)
string(JSON ncmd ERROR_VARIABLE e LENGTH "${h1_OUT}" result commands)
string(JSON nexit ERROR_VARIABLE e LENGTH "${h1_OUT}" result exit_codes)
expect("schema STREQUAL \"mg.evidence.cli/1\" AND ok STREQUAL \"ON\" AND envs STREQUAL \"mg.evidence.cli/1\""
       "help envelope fields (schema ${schema}, ok ${ok}, envelope_schema ${envs})")
expect("nexit EQUAL 6" "help lists the six R6-061 exit codes (got ${nexit})")
set(names "")
math(EXPR last "${ncmd} - 1")
foreach(i RANGE ${last})
    string(JSON nm GET "${h1_OUT}" result commands ${i} name)
    string(JSON sc GET "${h1_OUT}" result commands ${i} schema)
    list(APPEND names "${nm}")
    expect("NOT sc STREQUAL \"\"" "command ${nm} names its output schema")
endforeach()
expect("\"canon\" IN_LIST names" "help lists canon (got ${names})")
set(sorted ${names})
list(SORT sorted)
expect("sorted STREQUAL names" "help lists the commands sorted by name")
ev(ht --help)
expect("ht_RC EQUAL 0" "--help exits 0")
string(FIND "${ht_OUT}" "canon FILE" pos)
expect("pos GREATER -1" "--help text names canon with its arguments")
ev(v --version --json)
string(JSON ver ERROR_VARIABLE e GET "${v_OUT}" result version)
expect("v_RC EQUAL 0 AND ver STREQUAL \"mg_evidence/1 (MG-906)\"" "--version --json reports the fixed version (got ${ver})")

# --- canon forms against Python json bytes ------------------------------------------------------------------------
foreach(input values nested)
    foreach(form pretty compact compact-ascii)
        file(SHA256 "${SRC}/expected/${input}.${form}.json" want)
        ev(c1 canon "${SRC}/input/${input}.json" --form ${form})
        ev(c2 canon "${SRC}/input/${input}.json" --form=${form})
        expect("c1_RC EQUAL 0" "canon ${input} ${form} exits 0 (got ${c1_RC}: ${c1_ERR})")
        expect("c1_SHA STREQUAL want" "canon ${input} ${form} equals the Python json bytes")
        expect("c1_SHA STREQUAL c2_SHA" "canon ${input} ${form} is byte-identical on repeat")
        ev(cj canon "${SRC}/input/${input}.json" --form ${form} --json)
        string(JSON jsha ERROR_VARIABLE e GET "${cj_OUT}" result sha256)
        string(JSON jform ERROR_VARIABLE e GET "${cj_OUT}" result form)
        expect("jsha STREQUAL want AND jform STREQUAL form" "canon --json ${input} ${form} reports form and sha256")
    endforeach()
endforeach()
file(SHA256 "${SRC}/expected/values.pretty.json" want)
ev(cd canon "${SRC}/input/values.json")
expect("cd_SHA STREQUAL want" "canon without --form prints the pretty form")

# --- failures: exit code, error code, channel ----------------------------------------------------------------------
# label, expected exit, expected error code, arguments (separated by "!": a ";" would split the list item)
set(cases
    "unknown command|2|evidence.usage.command|nope"
    "unknown option|2|evidence.usage.option|canon!${SRC}/input/values.json!--bogus"
    "missing argument|2|evidence.usage.argument|canon"
    "extra argument|2|evidence.usage.argument|canon!a!b"
    "option without value|2|evidence.usage.argument|canon!${SRC}/input/values.json!--form"
    "unknown form|2|evidence.usage.form|canon!${SRC}/input/values.json!--form!yaml"
    "missing file|3|evidence.io.read|canon!${WORK}/absent.json"
    "not JSON|5|evidence.validation.json|canon!${SRC}/input/notjson.txt"
    "integer outside 64-bit|5|evidence.validation.json|canon!${SRC}/input/bigint.json"
    "duplicate key|5|evidence.validation.json|canon!${SRC}/input/dup.json")
set(k 0)
foreach(case IN LISTS cases)
    string(REPLACE "|" ";" parts "${case}")
    list(GET parts 0 label)
    list(GET parts 1 want_rc)
    list(GET parts 2 want_code)
    list(SUBLIST parts 3 -1 args)
    string(REPLACE "!" ";" args "${args}")
    ev(fj ${args} --json)
    string(JSON fok ERROR_VARIABLE e GET "${fj_OUT}" ok)
    string(JSON fcode ERROR_VARIABLE e GET "${fj_OUT}" error code)
    expect("fj_RC EQUAL want_rc AND fok STREQUAL \"OFF\" AND fcode STREQUAL want_code"
           "${label}: --json exit ${fj_RC} ok ${fok} code ${fcode}, want ${want_rc} ${want_code}")
    ev(fp ${args})
    string(FIND "${fp_ERR}" "error: " epos)
    expect("fp_RC EQUAL want_rc AND fp_OUT STREQUAL \"\" AND epos EQUAL 0"
           "${label}: plain exit ${fp_RC}, nothing on stdout and one error line on stderr")
    math(EXPR k "${k} + 1")
endforeach()

list(LENGTH failures nf)
if(nf GREATER 0)
    message(FATAL_ERROR "r7_skeleton: ${nf} of ${n_checks} checks failed")
endif()
message(STATUS "r7_skeleton: OK (${n_checks} checks; 6 canonical form files; ${k} failure cases)")
