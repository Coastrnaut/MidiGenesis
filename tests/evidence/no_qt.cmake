# MG-906 governance.r7_evidence_no_qt: mg_evidence never links Qt or a network library.
# (1) tools/evidence/CMakeLists.txt defers mg_assert_qt_free(mg_evidence) to the end of the configure (so a tree in
#     which the guard fails cannot be configured or built) and links mg_evidence_lib only to mg_core and mg_ledger_lib;
# (2) the same guard, run on a fake mg_evidence graph in a compiler-free scratch project, passes the clean case and
#     refuses a Qt and a network (winsock) case with the chain named.
# `cmake -P` with -DREPO=<source root> -DWORK=<scratch dir> [-DGENERATOR=<name>]; offline; writes only below WORK.
cmake_minimum_required(VERSION 3.25)
foreach(v REPO WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "no_qt: -D${v} is required")
    endif()
endforeach()
set(failures 0)
macro(bad msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR failures "${failures} + 1")
endmacro()

file(READ "${REPO}/tools/evidence/CMakeLists.txt" cm)
string(REGEX REPLACE "#[^\n]*" "" code "${cm}")  # comments do not count
string(FIND "${code}" "cmake_language(DEFER DIRECTORY \"\${PROJECT_SOURCE_DIR}\" CALL mg_assert_qt_free mg_evidence)" defer_at)
if(defer_at EQUAL -1)
    bad("tools/evidence/CMakeLists.txt does not defer mg_assert_qt_free(mg_evidence)")
endif()
string(REGEX MATCHALL "target_link_libraries[(][^)]*[)]" links "${code}")
set(allowed "target_link_libraries(mg_evidence_lib PUBLIC mg_core mg_ledger_lib)"
            "target_link_libraries(mg_evidence PRIVATE mg_evidence_lib)")
foreach(l IN LISTS links)
    if(NOT l IN_LIST allowed)
        bad("unexpected link line in tools/evidence/CMakeLists.txt: ${l}")
    endif()
endforeach()
list(LENGTH links nlinks)
if(NOT nlinks EQUAL 2)
    bad("expected 2 link lines in tools/evidence/CMakeLists.txt, found ${nlinks}")
endif()

set(gen_args "")
if(GENERATOR)
    set(gen_args -G "${GENERATOR}")
endif()
function(run_case name expect_ok expect_text)
    set(dir "${WORK}/${name}")
    file(REMOVE_RECURSE "${dir}")
    execute_process(COMMAND "${CMAKE_COMMAND}" ${gen_args} -S "${REPO}/tests/evidence/no_qt_project" -B "${dir}"
                            "-DMG_CASE=${name}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    string(FIND "${out}${err}" "${expect_text}" pos)
    if((expect_ok AND NOT rc EQUAL 0) OR (NOT expect_ok AND rc EQUAL 0) OR pos LESS 0)
        message(STATUS "FAIL: case ${name}: rc=${rc}, expected ok=${expect_ok} and '${expect_text}'\n${out}${err}")
        math(EXPR f "${failures} + 1")
        set(failures ${f} PARENT_SCOPE)
    else()
        message(STATUS "case ${name}: rc=${rc}, found '${expect_text}'")
    endif()
endfunction()
run_case(clean TRUE "mg_evidence link closure")
run_case(qt FALSE "Qt: mg_evidence -> mg_evidence_lib -> mg_core -> Qt6::Core")
run_case(winsock FALSE "network: mg_evidence -> mg_evidence_lib -> mg_ledger_lib -> ws2_32")

if(failures GREATER 0)
    message(FATAL_ERROR "r7_evidence_no_qt: ${failures} check(s) failed")
endif()
message(STATUS "r7_evidence_no_qt: OK (deferred guard and 2 link lines in tools/evidence; clean case passes, Qt and network cases refused)")
