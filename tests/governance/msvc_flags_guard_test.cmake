# governance.msvc_flags_guard (lead chore 2026-12-06): planted caches for cmake/msvc_flags_guard.cmake. A cache with the
# default MSVC flags passes; one with an empty CMAKE_CXX_FLAGS_RELEASE or no /EHsc is refused by the function and by the
# command-line form (nonzero exit, clear message); a NONE-language cache (no CXX entries) passes; a missing cache fails.
# Also checks that cmake/agent_slot.cmake and cmake/gate.cmake call the guard after configure and pin no toolset.
cmake_minimum_required(VERSION 3.25)
include("${ROOT}/cmake/msvc_flags_guard.cmake")
set(_fails 0)
set(_n 0)
# _ok(<condition text> <what>): the condition is evaluated in the caller's scope.
macro(_ok cond what)
    math(EXPR _n "${_n} + 1")
    cmake_language(EVAL CODE "if(${cond})\nset(_r ON)\nelse()\nset(_r OFF)\nendif()")
    if(_r)
        message("ok   ${what}")
    else()
        message("FAIL ${what}")
        math(EXPR _fails "${_fails} + 1")
    endif()
endmacro()

function(_plant dir cxx rel)
    file(REMOVE_RECURSE "${WORK}/${dir}")
    file(MAKE_DIRECTORY "${WORK}/${dir}")
    set(t "# planted\nCMAKE_BUILD_TYPE:STRING=Release\n")
    if(NOT cxx STREQUAL "<none>")
        string(APPEND t "CMAKE_CXX_FLAGS:STRING=${cxx}\nCMAKE_CXX_FLAGS_RELEASE:STRING=${rel}\n")
    endif()
    file(WRITE "${WORK}/${dir}/CMakeCache.txt" "${t}")
endfunction()

_plant(good "/DWIN32 /D_WINDOWS /EHsc" "/O2 /Ob2 /DNDEBUG")
_plant(norel "/DWIN32 /D_WINDOWS /EHsc" "")
_plant(noeh "/DWIN32 /D_WINDOWS" "/O2 /Ob2 /DNDEBUG")
_plant(empty "" "")
_plant(lookalike "/DWIN32 /EHs" "/O2x /DNDEBUG")
_plant(none "<none>" "")
file(REMOVE_RECURSE "${WORK}/missing")

mg_msvc_flags_problem("${WORK}/good" p)
_ok([[p STREQUAL ""]] "default MSVC flags pass")
mg_msvc_flags_problem("${WORK}/norel" p)
_ok([[p MATCHES "CMAKE_CXX_FLAGS_RELEASE lacks /O2" AND NOT p MATCHES "EHsc"]] "empty Release flags refused")
mg_msvc_flags_problem("${WORK}/noeh" p)
_ok([[p MATCHES "CMAKE_CXX_FLAGS lacks /EHsc" AND NOT p MATCHES "RELEASE lacks"]] "missing /EHsc refused")
mg_msvc_flags_problem("${WORK}/empty" p)
_ok([[p MATCHES "lacks /O2" AND p MATCHES "lacks /EHsc" AND p MATCHES "msvc_env"]] "both empty: both named, fix named")
mg_msvc_flags_problem("${WORK}/lookalike" p)
_ok([[p MATCHES "lacks /O2" AND p MATCHES "lacks /EHsc"]] "look-alike flags (/O2x, /EHs) are not accepted")
mg_msvc_flags_problem("${WORK}/none" p)
_ok([[p STREQUAL ""]] "NONE-language cache (no CXX) passes")
mg_msvc_flags_problem("${WORK}/missing" p)
_ok([[p MATCHES "no CMakeCache.txt"]] "missing cache fails")

execute_process(COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${WORK}/norel" -P "${ROOT}/cmake/msvc_flags_guard.cmake"
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
string(REGEX REPLACE "[ \t\r\n]+" " " e "${e}")  # FATAL_ERROR text is word-wrapped
_ok([[NOT rc EQUAL 0 AND e MATCHES "lacks /O2"]] "command line refuses a planted bad cache")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${WORK}/good" -P "${ROOT}/cmake/msvc_flags_guard.cmake"
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
_ok([[rc EQUAL 0]] "command line accepts a good cache")

file(READ "${ROOT}/cmake/agent_slot.cmake" slot)
file(READ "${ROOT}/cmake/gate.cmake" gate)
_ok([[slot MATCHES "mg_msvc_flags_problem[(]" AND slot MATCHES "include[(][^)]*msvc_flags_guard"]] "agent_slot calls the guard")
_ok([[gate MATCHES "mg_msvc_flags_problem[(]" AND gate MATCHES "include[(][^)]*msvc_flags_guard"]] "gate calls the guard")
_ok([[NOT slot MATCHES "CMAKE_GENERATOR_TOOLSET|MSVC_VERSION|MSVC_TOOLSET_VERSION"]] "agent_slot pins no toolset or version")
_ok([[NOT gate MATCHES "CMAKE_GENERATOR_TOOLSET|MSVC_VERSION|MSVC_TOOLSET_VERSION"]] "gate pins no toolset or version")

if(_fails EQUAL 0)
    message("msvc_flags_guard: OK (${_n} checks)")
else()
    message(FATAL_ERROR "msvc_flags_guard: ${_fails} of ${_n} checks failed")
endif()
