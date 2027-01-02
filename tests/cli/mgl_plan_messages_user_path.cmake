cmake_minimum_required(VERSION 3.25)
# The person's way through three mistakes in one plan (MG-2348, MG-3001, MG-3002): a pasted sharp sign, a harmony name used
# twice and an instrument that does not exist. After each `midigenesis mgl validate PLAN --lint` the plan is mended with the
# words of the message alone, and at the end it is accepted.
#   cmake -DEXE=<midigenesis> -DDIR=<dir> -P mgl_plan_messages_user_path.cmake
if(NOT EXE OR NOT DIR)
    message(FATAL_ERROR "mgl_plan_messages_user_path: pass -DEXE -DDIR")
endif()
set(_failures 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
string(ASCII 226 153 175 _sharp)
# The plan stands in one string; its semicolons are written as | until the file is written.
set(_plan "MGL 1
KEY C_MAJOR
TEMPO 100
METER 4/4
SECTION A 4 BARS { HARMONY H }
HARMONY H { C ! Am ! F ! G }
HARMONY H { C ! F ! G ! C }
THEME T { MOTIF C5 F${_sharp}5 G5 E5| RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD| INSTRUMENT kazoo_orchestra| THEME T }
")
# validate(WANT_EXIT): writes the plan and checks it; _text is what the person sees (both streams).
macro(validate want)
    string(REPLACE "|" ";" _written "${_plan}")
    string(REPLACE "!" "|" _written "${_written}")
    file(WRITE "${DIR}/plan.mgl" "${_written}")
    execute_process(COMMAND "${EXE}" mgl validate "${DIR}/plan.mgl" --lint RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
    set(_text "${_e}${_o}")
    if(NOT _rc EQUAL ${want})
        fail("mgl validate --lint exits ${_rc}, want ${want}:\n${_text}")
    endif()
endmacro()
macro(shows words)
    string(FIND "${_text}" "${words}" _at)
    if(_at LESS 0)
        fail("the output does not show \"${words}\":\n${_text}")
    endif()
endmacro()

# 1. The pasted sharp sign: the hint gives the spelling, and that spelling is used.
validate(4)
shows("8:21")
shows("write the sharp as '#', as in F#4")
string(REPLACE "${_sharp}" "#" _plan "${_plan}")

# 2. Two mistakes are left: one error line each, and the rules that could not run share one line.
validate(5)
shows("errors=2 ")
shows("harmony name 'H' is already used by the harmony declared on line 6")
shows("rename this harmony (for example H_2)")
if(_text MATCHES "mgl\\.sem\\.duplicate_name")
    fail("the double name is printed a second time:\n${_text}")
endif()
string(REGEX MATCHALL ": skipped " _skipped "${_text}")
list(LENGTH _skipped _n)
if(NOT _n EQUAL 1)
    fail("${_n} skipped lines, want 1:\n${_text}")
endif()
string(REPLACE "HARMONY H { C ! F" "HARMONY H_2 { C ! F" _plan "${_plan}")

# 3. The instrument: the hint lists the names, and a name taken from it is accepted.
validate(5)
shows("errors=1 ")
shows("unknown instrument 'kazoo_orchestra'")
if(_text MATCHES "hint: instruments: ([a-z0-9_, ]+)\\)")
    string(REPLACE ", " ";" _names "${CMAKE_MATCH_1}")
    if("synth_lead" IN_LIST _names)
        string(REPLACE "kazoo_orchestra" "synth_lead" _plan "${_plan}")
    else()
        fail("the list of instruments has no synth_lead: ${_names}")
    endif()
else()
    fail("the hint does not list the instruments:\n${_text}")
endif()

# 4. Nothing is refused any more.
validate(0)
shows("errors=0 ")

if(_failures GREATER 0)
    message(FATAL_ERROR "mgl_plan_messages_user_path: ${_failures} failures")
else()
    message("mgl_plan_messages_user_path: OK")
endif()
