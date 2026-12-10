# Oracle independence check (MG-843, R6-267), CMake script mode:
#   cmake -DLIST=<build>/oracles/<list>.targets -DROOT=<source dir> -P cmake/OracleIndependence.cmake
# Reads the build-generated oracle target list (cmake/MidiGenesisOracles.cmake) and fails on:
#   - an empty or missing list (an empty list proves nothing);
#   - a link item naming a product library (mg_*);
#   - an include directory containing include/midigenesis, providing a midigenesis/ header folder, or under ROOT/src;
#   - a source or header in an oracle source folder that includes a midigenesis/ or src/ header.
#   MG-1047 (R8F33) additions:
#   (a) any oracle source or header including a file named like a product statistics or portable-math header
#       (portable_math.h, python_math.h, experiment_stats.h, paired_stats.h, py_random.h, py_sum.h), wherever it lives;
#   strict oracle folders only (path ending in tests/oracles/stats_methods or tests/oracles/theory, or under
#   tests/oracles/planted/strict_):
#   (b) a decimal floating literal with 8 or more significant digits (comments stripped; normalised: suffix, exponent,
#       decimal point, leading and trailing zeros removed) that also occurs in a product file of the folder's kind and is
#       not on the folder's constants.txt allow-list;
#   (c) a missing PROTOCOL.md, or one lacking a non-empty Author:, Date:, Sources read: or Not read: line or the
#       method -> R2 case table.
#   MG-1049 (S18, after MG-1047 and MG-1048): rule (a) also names the product theory headers (checkers.h,
#   checkers_cadence_v2.h, checkers_harmony.h, fixtures.h, preprocess_v2.h, theory.h, key_estimate.h); rule (b) compares
#   tests/oracles/theory with src/theory/*.cpp and src/analysis/key_estimate.cpp.
#   MG-1048 (S18, after the MG-1047 guard): the new statistics oracle sources (adjust, pcg32, bootstrap, normal, bca,
#   icc) sit in the strict stats folder and are checked by (a)-(c) as they are; the product comparison set already
#   holds every src/analysis/stats/experiment_stats*.cpp file (MG-1029 moved them into stats/), which includes the product's adjustment and bootstrap code.
#   Known limits (research interim ruling 2026-12-09, separate backlog row): compile definitions, forced includes, data
#   reads and subfolders are not checked here; links are judged by the mg_ prefix only.
# One line per defect: `oracle independence: <target>: <defect>`; success: `oracle independence: <n> targets, 0 defects`.
# Portable: standard CMake only.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED LIST OR NOT DEFINED ROOT)
    message(FATAL_ERROR "usage: cmake -DLIST=<targets file> -DROOT=<source dir> -P OracleIndependence.cmake")
endif()
file(TO_CMAKE_PATH "${ROOT}" root)
set(defects 0)
set(count 0)

function(_defect target text)
    message("oracle independence: ${target}: ${text}")
endfunction()

set(_forbidden_headers portable_math.h python_math.h experiment_stats.h paired_stats.h py_random.h py_sum.h
    # MG-1049 (R8F34, research R7): the product theory header names
    checkers.h checkers_cadence_v2.h checkers_harmony.h fixtures.h preprocess_v2.h theory.h key_estimate.h)

# Strict folder kind: stats (statistics oracle and the planted strict cases), theory (MG-1049), or empty.
function(_strict_kind folder out)
    set(kind "")
    if(folder MATCHES "/tests/oracles/stats_methods$" OR folder MATCHES "/tests/oracles/planted/strict_[^/]*$")
        set(kind stats)
    elseif(folder MATCHES "/tests/oracles/theory$")
        set(kind theory)
    endif()
    set(${out} "${kind}" PARENT_SCOPE)
endfunction()

# Product files compared by rule (b), per strict folder kind (MG-1049 adds the theory list).
function(_product_files kind out)
    set(files "")
    if(kind STREQUAL "stats")
        file(GLOB files "${root}/src/analysis/stats/experiment_stats*.cpp")
        list(APPEND files "${root}/src/analysis/stats/paired_stats.cpp" "${root}/src/core/portable_math.cpp"
            "${root}/include/midigenesis/core/portable_math.h" "${root}/include/midigenesis/core/python_math.h"
            "${root}/include/midigenesis/analysis/experiment_stats.h" "${root}/include/midigenesis/analysis/paired_stats.h")
    elseif(kind STREQUAL "theory")
        # MG-1049 (R8F34): the product theory checkers and the key estimate
        file(GLOB files "${root}/src/theory/*.cpp")
        list(APPEND files "${root}/src/analysis/key_estimate.cpp")
    endif()
    set(${out} "${files}" PARENT_SCOPE)
endfunction()

# Normalised digit string of a decimal literal (suffix, exponent, point, leading and trailing zeros removed).
function(_norm_literal lit out)
    string(REGEX REPLACE "[fFlL]$" "" m "${lit}")
    string(REGEX REPLACE "[eE][-+]?[0-9]+$" "" m "${m}")
    string(REPLACE "." "" m "${m}")
    string(REGEX REPLACE "^0+" "" m "${m}")
    string(REGEX REPLACE "0+$" "" m "${m}")
    set(${out} "${m}" PARENT_SCOPE)
endfunction()

# Literals with 8+ significant digits in a text: list of "<normalised>=<literal>".
function(_long_literals text out)
    string(REGEX MATCHALL "[0-9]*\\.[0-9]+([eE][-+]?[0-9]+)?" lits "${text}")
    set(found "")
    foreach(l IN LISTS lits)
        _norm_literal("${l}" n)
        string(LENGTH "${n}" len)
        if(len GREATER_EQUAL 8)
            list(APPEND found "${n}=${l}")
        endif()
    endforeach()
    set(${out} "${found}" PARENT_SCOPE)
endfunction()

function(_strip_comments text out)
    string(REGEX REPLACE "/\\*([^*]|\\*+[^*/])*\\*+/" "" t "${text}")
    string(REGEX REPLACE "//[^\n]*" "" t "${t}")
    set(${out} "${t}" PARENT_SCOPE)
endfunction()

if(NOT EXISTS "${LIST}")
    message("oracle independence: -: empty target list ${LIST} (missing)")
    message(FATAL_ERROR "oracle independence: 1 defects")
endif()
file(STRINGS "${LIST}" lines)
set(target "")
foreach(line IN LISTS lines)
    if(line MATCHES "^target=(.*)$")
        set(target "${CMAKE_MATCH_1}")
        math(EXPR count "${count} + 1")
    elseif(line MATCHES "^links=(.*)$")
        set(links "${CMAKE_MATCH_1}")
        foreach(item IN LISTS links)
            if(item MATCHES "(^|[^A-Za-z0-9_])(mg_[A-Za-z0-9_]*)")
                _defect("${target}" "links product library ${CMAKE_MATCH_2}")
                math(EXPR defects "${defects} + 1")
            endif()
        endforeach()
    elseif(line MATCHES "^includes=(.*)$")
        set(dirs "${CMAKE_MATCH_1}")
        foreach(dir IN LISTS dirs)
            file(TO_CMAKE_PATH "${dir}" d)
            if(d MATCHES "include/midigenesis" OR EXISTS "${d}/midigenesis" OR d MATCHES "^${root}/src(/|$)")
                _defect("${target}" "uses product include directory ${d}")
                math(EXPR defects "${defects} + 1")
            endif()
        endforeach()
    elseif(line MATCHES "^sources=(.*)$")
        set(srcs "${CMAKE_MATCH_1}")
        set(folders "")
        foreach(src IN LISTS srcs)
            get_filename_component(folder "${src}" DIRECTORY)
            list(APPEND folders "${folder}")
        endforeach()
        list(REMOVE_DUPLICATES folders)
        set(files "")
        foreach(folder IN LISTS folders)
            file(GLOB found LIST_DIRECTORIES false "${folder}/*.h" "${folder}/*.hpp" "${folder}/*.cpp" "${folder}/*.cc")
            list(APPEND files ${found} ${srcs})
        endforeach()
        list(REMOVE_DUPLICATES files)
        foreach(f IN LISTS files)
            file(STRINGS "${f}" incs REGEX "^[ \t]*#[ \t]*include")
            foreach(inc IN LISTS incs)
                if(inc MATCHES "#[ \t]*include[ \t]*[<\"]([^>\"]*)[>\"]")
                    set(path "${CMAKE_MATCH_1}")
                    if(path MATCHES "(^|/)midigenesis/" OR path MATCHES "(^|/)src/")
                        _defect("${target}" "source ${f} includes product header ${path}")
                        math(EXPR defects "${defects} + 1")
                    endif()
                    # MG-1047 rule (a): product statistics / portable-math header names, wherever the file lives.
                    get_filename_component(hname "${path}" NAME)
                    if(hname IN_LIST _forbidden_headers)
                        _defect("${target}" "source ${f} includes forbidden product header name ${hname}")
                        math(EXPR defects "${defects} + 1")
                    endif()
                endif()
            endforeach()
        endforeach()
        # MG-1047 rules (b) and (c) for strict folders.
        foreach(folder IN LISTS folders)
            file(TO_CMAKE_PATH "${folder}" folder)
            _strict_kind("${folder}" kind)
            if(kind STREQUAL "")
                continue()
            endif()
            if(NOT EXISTS "${folder}/PROTOCOL.md")
                _defect("${target}" "strict folder ${folder} has no PROTOCOL.md")
                math(EXPR defects "${defects} + 1")
            else()
                file(READ "${folder}/PROTOCOL.md" protocol)
                foreach(field "Author:" "Date:" "Sources read:" "Not read:")
                    if(NOT protocol MATCHES "(^|\n)${field}[ \t]*[^ \t\r\n]")
                        _defect("${target}" "PROTOCOL.md in ${folder} lacks ${field}")
                        math(EXPR defects "${defects} + 1")
                    endif()
                endforeach()
                if(NOT protocol MATCHES "\\|[^\n]*R2 case[^\n]*\\|")
                    _defect("${target}" "PROTOCOL.md in ${folder} lacks the R2 case table")
                    math(EXPR defects "${defects} + 1")
                endif()
            endif()
            set(allowed "")
            if(EXISTS "${folder}/constants.txt")
                file(STRINGS "${folder}/constants.txt" clines)
                foreach(cl IN LISTS clines)
                    if(cl MATCHES "^[ \t]*([0-9.eE+-]+[fFlL]?)[ \t]*\\|")
                        _norm_literal("${CMAKE_MATCH_1}" n)
                        list(APPEND allowed "${n}")
                    endif()
                endforeach()
            endif()
            _product_files("${kind}" pfiles)
            set(product_literals "")
            foreach(pf IN LISTS pfiles)
                if(EXISTS "${pf}")
                    file(READ "${pf}" ptext)
                    _long_literals("${ptext}" plits)
                    foreach(pl IN LISTS plits)
                        string(REGEX REPLACE "=.*$" "" pn "${pl}")
                        list(APPEND product_literals "${pn}=${pf}")
                    endforeach()
                endif()
            endforeach()
            file(GLOB ffiles LIST_DIRECTORIES false "${folder}/*.h" "${folder}/*.hpp" "${folder}/*.cpp" "${folder}/*.cc")
            foreach(f IN LISTS ffiles)
                file(READ "${f}" text)
                _strip_comments("${text}" text)
                _long_literals("${text}" lits)
                foreach(entry IN LISTS lits)
                    string(REGEX REPLACE "=.*$" "" n "${entry}")
                    string(REGEX REPLACE "^[^=]*=" "" lit "${entry}")
                    if(n IN_LIST allowed)
                        continue()
                    endif()
                    foreach(pe IN LISTS product_literals)
                        string(REGEX REPLACE "=.*$" "" pn "${pe}")
                        if(pn STREQUAL n)
                            string(REGEX REPLACE "^[^=]*=" "" ppath "${pe}")
                            _defect("${target}" "source ${f} shares constant ${lit} with product file ${ppath} (not on constants.txt)")
                            math(EXPR defects "${defects} + 1")
                            break()
                        endif()
                    endforeach()
                endforeach()
            endforeach()
        endforeach()
    endif()
endforeach()

if(count EQUAL 0)
    message("oracle independence: -: empty target list ${LIST}")
    math(EXPR defects "${defects} + 1")
endif()
if(defects GREATER 0)
    message(FATAL_ERROR "oracle independence: ${count} targets, ${defects} defects")
endif()
message("oracle independence: ${count} targets, 0 defects")
