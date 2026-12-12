# governance.r8_extended_tier (MG-1014 amendments/001.md, MG-1087 amendments/001.md; owner, PM session 2026-12-10
# 18:22 EST, "Pull it forward (Rec.)"): the historical old-versus-new comparison tests live in the extended test tier.
#   cmake -DREPO=<source root> -DCTEST=<ctest> -DBUILD_DIR=<configured build> [-DCONFIG=<cfg>] -P extended_tier.cmake
# Checks, in plain steps:
#   1. CMakePresets.json: every test preset that does not inherit another one (except the gate driver preset) leaves
#      out the label tier_extended, and every *-tier-extended preset selects exactly that label.
#   2. The build's test list: no test whose name starts with research.r6_e or research.r7_equiv_, and not
#      research.r7_runner_slim, is in the default selection (everything not labelled tier_extended).
#   3. Every such test is labelled tier_extended (so the extended presets list them all).
#   4. Count: all registered tests = default selection + extended tier.
# Prints `extended tier: OK (all=<n> default=<n> extended=<n> comparisons=<n>)`. Reads the build tree and the presets
# file only; runs no test.
cmake_minimum_required(VERSION 3.25)
foreach(v REPO CTEST BUILD_DIR)
    if(NOT ${v})
        message(FATAL_ERROR "extended tier: FAIL -D${v}= is required")
    endif()
endforeach()
set(fails 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR fails "${fails} + 1")
endmacro()

# 1. presets
file(READ "${REPO}/CMakePresets.json" presets)
string(JSON n LENGTH "${presets}" testPresets)
math(EXPR last "${n} - 1")
set(default_presets 0)
set(extended_presets 0)
foreach(i RANGE ${last})
    string(JSON name GET "${presets}" testPresets ${i} name)
    string(JSON parent ERROR_VARIABLE no_parent GET "${presets}" testPresets ${i} inherits)
    string(JSON excluded ERROR_VARIABLE no_exclude GET "${presets}" testPresets ${i} filter exclude label)
    string(JSON included ERROR_VARIABLE no_include GET "${presets}" testPresets ${i} filter include label)
    string(LENGTH "${name}" name_length)
    string(FIND "${name}" "-tier-extended" at REVERSE)
    math(EXPR ends_at "${name_length} - 14")
    if(at EQUAL ends_at AND at GREATER 0)
        math(EXPR extended_presets "${extended_presets} + 1")
        if(NOT included STREQUAL "^tier_extended$" OR NOT excluded STREQUAL "^$")
            fail("preset ${name}: must include the label tier_extended and cancel the default exclusion")
        endif()
    elseif(no_parent AND NOT name STREQUAL "gate")
        math(EXPR default_presets "${default_presets} + 1")
        if(NOT excluded STREQUAL "^tier_extended$")
            fail("preset ${name}: must leave out the label tier_extended (filter exclude label)")
        endif()
    endif()
endforeach()
if(extended_presets EQUAL 0)
    fail("no *-tier-extended test preset")
endif()

# _names(<out var> <ctest arguments...>): the test names `ctest -N` lists
function(_names out_var)
    execute_process(COMMAND "${CTEST}" -N ${ARGN} WORKING_DIRECTORY "${BUILD_DIR}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE text ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "extended tier: FAIL ctest -N ${ARGN} exited ${rc}: ${err}")
    endif()
    string(REPLACE "\r" "" text "${text}")
    string(REPLACE ";" "," text "${text}")
    string(REPLACE "\n" ";" lines "${text}")
    set(names "")
    foreach(line IN LISTS lines)
        string(STRIP "${line}" line)
        string(FIND "${line}" "Test" starts)
        string(FIND "${line}" ": " colon)
        if(starts EQUAL 0 AND colon GREATER 0)
            math(EXPR from "${colon} + 2")
            string(SUBSTRING "${line}" ${from} -1 name)
            string(STRIP "${name}" name)
            list(APPEND names "${name}")
        endif()
    endforeach()
    set(${out_var} "${names}" PARENT_SCOPE)
endfunction()

# _is_comparison(<test> <out var>): a historical old-versus-new comparison test
function(_is_comparison test out_var)
    set(found OFF)
    foreach(prefix research.r6_e research.r7_equiv_)
        string(FIND "${test}" "${prefix}" at)
        if(at EQUAL 0)
            set(found ON)
        endif()
    endforeach()
    if(test STREQUAL "research.r7_runner_slim")
        set(found ON)
    endif()
    set(${out_var} ${found} PARENT_SCOPE)
endfunction()

set(cfg "")
if(CONFIG)
    set(cfg -C "${CONFIG}")
endif()
# -FA .*: list only the selected tests, without the fixture setup tests a run would add for them
_names(all ${cfg})
_names(default ${cfg} -LE "^tier_extended$" -FA ".*")
_names(extended ${cfg} -L "^tier_extended$" -FA ".*")

# 2. and 3.
set(comparisons 0)
foreach(t IN LISTS all)
    _is_comparison("${t}" is_comparison)
    if(is_comparison)
        math(EXPR comparisons "${comparisons} + 1")
        if(t IN_LIST default)
            fail("${t} is in the default selection (it belongs to the extended tier)")
        endif()
        if(NOT t IN_LIST extended)
            fail("${t} is not labelled tier_extended")
        endif()
    endif()
endforeach()
if(comparisons EQUAL 0)
    fail("no research.r6_e*, research.r7_equiv_* or research.r7_runner_slim test is registered in ${BUILD_DIR}")
endif()

# 4. counts
list(LENGTH all n_all)
list(LENGTH default n_default)
list(LENGTH extended n_extended)
math(EXPR n_sum "${n_default} + ${n_extended}")
if(NOT n_sum EQUAL n_all)
    fail("count: all ${n_all} != default ${n_default} + extended ${n_extended}")
endif()

if(fails GREATER 0)
    message(FATAL_ERROR "extended tier: ${fails} failure(s)")
endif()
message("extended tier: OK (all=${n_all} default=${n_default} extended=${n_extended} comparisons=${comparisons}, "
        "presets: ${default_presets} default, ${extended_presets} extended)")
