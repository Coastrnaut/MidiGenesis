# MG-652 governance.r6_test_lists_per_area: tests are registered in per-area lists tests/<area>/CMakeLists.txt (or
# tests/*.cmake topic files) that the top-level tests/CMakeLists.txt only includes; the split lost no test name.
# MG-972 (Round 7 HB): converted from the Python harness tests/r6/process/test_test_lists_per_area.py (four unittest
# cases; assertion map specs/972-mg-972-convert-runner-process/evidence/test_lists_per_area.assertion-map.md). Subject:
# the repository's tests/ layout and the CTest list of the build tree; expected values are the hand-written planted
# problems and the committed name snapshot tests/r6/process/test-names-before-split.txt. CMake only.
#
#   cmake -DROOT=<repo> -DWORK=<scratch> [-DCTEST=<exe> -DBUILD_DIR=<tree> -DCONFIG=<cfg> -DOPTIONS=QT=ON]
#         [-DRETIREMENT=<mg.r8.retirement/1 table>]
#         -P tests/r6/process/test_lists_per_area.cmake
# With CTEST and BUILD_DIR, every snapshot name must still be listed by `ctest -N` when OPTIONS equals the snapshot's
# options line (the Release configuration of the windows-msvc preset); otherwise that case is skipped (exit 0, as the
# old unittest skip). Prints `r6_test_lists_per_area: OK checks=<n>` and exits 0, or one `FAIL <id>: ...` line per
# failed check and a non-zero exit.
cmake_minimum_required(VERSION 3.25)
foreach(_v ROOT WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "r6_test_lists_per_area: pass -D${_v}=")
    endif()
endforeach()
set(_checks 0)
set(_fails "")
# check(<id> <message> <condition>...): the condition words are passed unquoted, as if() takes them.
macro(check id msg)
    math(EXPR _checks "${_checks} + 1")
    if(NOT (${ARGN}))
        string(REPLACE ";" ", " _msg "${msg}")
        list(APPEND _fails "FAIL ${id}: ${_msg}")
    endif()
endmacro()

# Layout problems of a tests/ directory: no add_test in the top-level list (comments removed), every included list
# present, every per-area list included. Result: a list of problem strings in ${out}.
function(layout_problems out tests_dir)
    file(READ "${tests_dir}/CMakeLists.txt" _raw)
    string(REPLACE ";" "<SEMI>" _raw "${_raw}")
    string(REPLACE "[" "<LB>" _raw "${_raw}")
    string(REPLACE "]" "<RB>" _raw "${_raw}")
    string(REPLACE "\r" "" _raw "${_raw}")
    string(REPLACE "\n" ";" _lines "${_raw}")
    set(_problems "")
    set(_included "")
    set(_n 0)
    foreach(_ln IN LISTS _lines)
        math(EXPR _n "${_n} + 1")
        string(FIND "${_ln}" "#" _h)
        if(_h GREATER_EQUAL 0)
            string(SUBSTRING "${_ln}" 0 ${_h} _ln)
        endif()
        if(_ln MATCHES "^[ \t]*[aA][dD][dD]_[tT][eE][sS][tT][ \t]*\\(")
            list(APPEND _problems "add_test in top-level CMakeLists.txt line ${_n}")
        endif()
        if(_ln MATCHES "^[ \t]*[iI][nN][cC][lL][uU][dD][eE][ \t]*\\([ \t]*\"?\\\${CMAKE_CURRENT_SOURCE_DIR}/([^\") \t]+)\"?[ \t]*\\)")
            list(APPEND _included "${CMAKE_MATCH_1}")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES _included)
    list(SORT _included)
    foreach(_rel IN LISTS _included)
        if(NOT EXISTS "${tests_dir}/${_rel}" OR IS_DIRECTORY "${tests_dir}/${_rel}")
            list(APPEND _problems "included list missing: tests/${_rel}")
        endif()
    endforeach()
    file(GLOB _areas RELATIVE "${tests_dir}" "${tests_dir}/*/CMakeLists.txt")
    list(SORT _areas)
    foreach(_rel IN LISTS _areas)
        if(NOT _rel IN_LIST _included)
            list(APPEND _problems "per-area list not included: tests/${_rel}")
        endif()
    endforeach()
    set(${out} "${_problems}" PARENT_SCOPE)
endfunction()

# Layout.test_repository_layout
layout_problems(_p "${ROOT}/tests")
list(LENGTH _p _np)
check("TL-001" "layout problems: ${_p}" _np EQUAL 0)

# Layout.test_per_area_lists_exist
file(GLOB _areas "${ROOT}/tests/*/CMakeLists.txt")
list(LENGTH _areas _na)
check("TL-002" "only ${_na} per-area lists" _na GREATER_EQUAL 5)

# Layout.test_planted_regressions_fail
set(_t "${WORK}/planted")
file(REMOVE_RECURSE "${_t}")
file(WRITE "${_t}/unit/CMakeLists.txt" "add_test(NAME unit.a COMMAND x)\n")
file(WRITE "${_t}/orphan/CMakeLists.txt" "add_test(NAME orphan.a COMMAND x)\n")
file(WRITE "${_t}/CMakeLists.txt"
     "include(\"\${CMAKE_CURRENT_SOURCE_DIR}/unit/CMakeLists.txt\")\n"
     "include(\"\${CMAKE_CURRENT_SOURCE_DIR}/gone/CMakeLists.txt\")\n"
     "# add_test(NAME commented.out COMMAND x)\n"
     "  add_test(NAME back.in.top COMMAND x)\n")
layout_problems(_got "${_t}")
foreach(_want "add_test in top-level CMakeLists.txt line 4" "included list missing: tests/gone/CMakeLists.txt"
              "per-area list not included: tests/orphan/CMakeLists.txt")
    if(_want IN_LIST _got)
        set(_in TRUE)
    else()
        set(_in FALSE)
    endif()
    check("TL-003" "planted problem not reported: ${_want} (got ${_got})" _in)
endforeach()
list(LENGTH _got _ng)
check("TL-004" "planted problems: ${_ng} reported, 3 expected: ${_got}" _ng EQUAL 3)
file(REMOVE_RECURSE "${_t}")

# Names.test_snapshot_names_still_registered
set(_snap "${ROOT}/tests/r6/process/test-names-before-split.txt")
set(_skip "")
set(_have_snap FALSE)
if(EXISTS "${_snap}")
    set(_have_snap TRUE)
endif()
check("TL-005" "snapshot of the pre-split test names is missing" _have_snap)
if(_have_snap)
    file(STRINGS "${_snap}" _snl)
    list(GET _snl 0 _header)
    list(SUBLIST _snl 1 -1 _names)
    list(FILTER _names EXCLUDE REGEX "^[ \t]*$")
    list(LENGTH _names _nn)
    check("TL-006" "only ${_nn} names in the snapshot" _nn GREATER 1000)
    set(_uniq ${_names})
    list(REMOVE_DUPLICATES _uniq)
    list(LENGTH _uniq _nu)
    check("TL-007" "the snapshot has duplicate names (${_nn} lines, ${_nu} names)" _nu EQUAL _nn)
    if(NOT BUILD_DIR)
        set(_skip "no build directory given (run through CTest)")
    elseif(NOT _header STREQUAL "# options: ${OPTIONS}")
        set(_skip "build options differ from the snapshot (${_header})")
    else()
        execute_process(COMMAND "${CTEST}" --test-dir "${BUILD_DIR}" -C "${CONFIG}" -N
                        RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
        check("TL-008" "ctest -N exit ${_rc}: ${_err}" _rc EQUAL 0)
        string(REGEX MATCHALL "Test +#[0-9]+: [^\r\n]+" _rows "${_out}")
        set(_listed "")
        foreach(_r IN LISTS _rows)
            string(REGEX REPLACE "^Test +#[0-9]+: " "" _r "${_r}")
            string(STRIP "${_r}" _r)
            string(REGEX REPLACE " \\(Disabled\\)$" "" _r "${_r}")  # ctest -N marks DISABLED tests (MAC-TEST-041)
            list(APPEND _listed "${_r}")
        endforeach()
        # build.parallel_compile checks the Visual Studio project file, so only VS-generator trees register it.
        set(_missing ${_names})
        list(REMOVE_ITEM _missing ${_listed} build.parallel_compile)
        # MG-1087: names recorded as retired or relabelled in tests/governance/retirement.json are moved, not lost
        # (RETIREMENT overrides the table; a malformed table stops the run)
        if(NOT RETIREMENT)
            set(RETIREMENT "${ROOT}/tests/governance/retirement.json")
        endif()
        include("${CMAKE_CURRENT_LIST_DIR}/retired_names.cmake")
        mg_retired_names("${RETIREMENT}" _recorded)
        if(_recorded)
            list(REMOVE_ITEM _missing ${_recorded})
        endif()
        # Off Windows, names registered only inside if(WIN32) blocks are listed in tests/windows_only.cmake, whose
        # registry rows carry present 0 there; those are not lost names. Windows keeps the full comparison (the rule of
        # the Python check this replaced, carried over for MAC-TEST-041).
        set(_registry "${BUILD_DIR}/windows_only/registry.tsv")
        if(NOT CMAKE_HOST_WIN32 AND EXISTS "${_registry}")
            file(STRINGS "${_registry}" _wo_rows)
            foreach(_wo IN LISTS _wo_rows)
                if(_wo MATCHES "^([^\t]+)\t[^\t]*\t0$")
                    list(REMOVE_ITEM _missing "${CMAKE_MATCH_1}")
                endif()
            endforeach()
        endif()
        list(LENGTH _missing _nm)
        check("TL-009" "${_nm} test(s) of the snapshot are no longer registered: ${_missing}" _nm EQUAL 0)
    endif()
endif()

foreach(_f IN LISTS _fails)
    message("${_f}")
endforeach()
list(LENGTH _fails _nf)
if(_nf GREATER 0)
    message(FATAL_ERROR "r6_test_lists_per_area: FAILED ${_nf} of ${_checks} checks")
endif()
if(_skip)
    message("r6_test_lists_per_area: snapshot case skipped: ${_skip}")
endif()
message("r6_test_lists_per_area: OK checks=${_checks}")
