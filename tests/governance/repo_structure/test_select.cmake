# MG-1036 (reengineering backlog R8F26-AC01..AC04, R8F03-AC03/AC04) CTest governance.r8_test_select_fixture.
#   cmake -DREPO_CHECK=<mg_repo_check> -DSOURCE=<repo> -DWORK=<dir> [-DGIT=<git>] [-DCTEST=<ctest>]
#         [-DBUILD_DIR=<build> -DCONFIG=<cfg>] -P test_select.cmake
# Plants a git repository (WORK/repo) holding a LANGUAGES NONE test project (no compiler) and a map (WORK/map.tsv),
# configures it into WORK/build (tests run as configuration Debug, which also suits multi-config generators) and runs cmake/test_select.cmake on planted changes:
#   AC01 leaf change and leaf mutant (selection vs full run), declared input; AC02 unknown resource, mapped full, stale
#   row, no changes, unknown base; AC03 rename, delete, rename to unmapped, stale record, omitted dependency; AC04 a
#   selected case that skips gives an incomplete aggregate. With BUILD_DIR it also runs `test-select --check-map` on
#   the real map and a fresh listing of that build (SC-005). Prints `SKIPPED:` (never a pass) without git and
#   `test_select_fixture: OK` last. Writes only below WORK.
cmake_minimum_required(VERSION 3.29)
foreach(v REPO_CHECK SOURCE WORK)
    if(NOT ${v})
        message(FATAL_ERROR "test_select_fixture: FAIL ${v} is required")
    endif()
endforeach()
if(NOT GIT)
    find_program(GIT NAMES git)
endif()
if(NOT GIT)
    message("SKIPPED: git not found (the planted repository needs git)")
    return()
endif()
if(NOT CTEST)
    set(CTEST "${CMAKE_CTEST_COMMAND}")
endif()
set(R "${WORK}/repo")
set(B "${WORK}/build")
set(failures 0)

function(fail text)
    message("test_select_fixture: FAIL ${text}")
    math(EXPR n "${failures} + 1")
    set(failures ${n} PARENT_SCOPE)
endfunction()

function(g)
    execute_process(COMMAND "${GIT}" -c user.name=fixture -c user.email=fixture@example.invalid -c commit.gpgsign=false
                            -c core.autocrlf=false ${ARGN}
                    WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "test_select_fixture: FAIL git ${ARGN}: ${e}")
    endif()
    set(git_out "${o}" PARENT_SCOPE)
endfunction()

# ---- plant ----
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${R}")
file(WRITE "${R}/checks/check.cmake" [=[
foreach(f IN LISTS FILES)
    file(READ "${ROOT}/${f}" t)
    if(t MATCHES "BROKEN")
        message(FATAL_ERROR "broken ${f}")
    elseif(t MATCHES "SKIP")
        message("SKIPPED: planted skip in ${f}")
        return()
    endif()
endforeach()
message("check ok")
]=])
foreach(f area_a/data.txt area_b/data.txt other/dep.txt resources/res.txt named/n.txt skip/flag.txt smoke/s.txt
          fullpath/x.txt stalearea/x.txt)
    file(WRITE "${R}/${f}" "ok\n")
endforeach()
file(WRITE "${R}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.25)
project(select_fixture LANGUAGES NONE)
enable_testing()
set(C "${CMAKE_CURRENT_SOURCE_DIR}/checks/check.cmake")
function(t name files)
    add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} "-DROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DFILES=${files}" -P "${C}" ${ARGN})
    set_tests_properties(${name} PROPERTIES LABELS tier_gate PASS_REGULAR_EXPRESSION "check ok"
                                            SKIP_REGULAR_EXPRESSION "SKIPPED:")
endfunction()
# t.a also reads other/dep.txt without declaring it (the omitted dependency); t.r reads an unmapped resource.
t(t.a "area_a/data.txt;other/dep.txt")
t(t.b "area_b/data.txt")
t(t.r "resources/res.txt")
t(t.skip "skip/flag.txt")
# t.n names its input in the command line (declared input; no map row)
t(t.n "named/n.txt" "${CMAKE_CURRENT_SOURCE_DIR}/named/n.txt")
t(t.smoke "smoke/s.txt")
set_tests_properties(t.smoke PROPERTIES LABELS "tier_gate;tier_fast")
]=])
file(WRITE "${WORK}/map.tsv" "pattern\tselector\tnote\n"
                             "area_a/**\ttest:^t\\.a$\tarea A\n"
                             "area_b/**\ttest:^t\\.b$\tarea B\n"
                             "skip/**\ttest:^t\\.skip$\tskip probe\n"
                             "smoke/**\tlabel:^tier_fast$\tsmoke\n"
                             "fullpath/**\tfull\tshared\n"
                             "stalearea/**\ttest:^t\\.gone$\tstale row\n"
                             "checks/**\tfull\tthe check script\n"
                             "CMakeLists.txt\tfull\tbuild file\n")
g(init -q)
g(add -A)
g(commit -q -m base)
g(rev-parse HEAD)
string(STRIP "${git_out}" BASE)
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${R}" -B "${B}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT rc EQUAL 0)
    message("${o}${e}")
    message("SKIPPED: no generator could configure the planted LANGUAGES NONE project")
    return()
endif()

# sel(<case> [VAR=value ...]): runs the driver into WORK/out-<case>; sets sel_rc, sel_out and reads the outputs.
function(sel case)
    set(defs "")
    foreach(a IN LISTS ARGN)
        list(APPEND defs "-D${a}")
    endforeach()
    set(out "${WORK}/out-${case}")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DSOURCE=${R}" "-DBUILD_DIR=${B}" "-DOUT=${out}"
                            "-DREPO_CHECK=${REPO_CHECK}" "-DMAP=${WORK}/map.tsv" "-DGIT=${GIT}" "-DCTEST=${CTEST}"
                            "-DJOBS=2" "-DBASE=${BASE}" -DCONFIG=Debug ${defs} -P "${SOURCE}/cmake/test_select.cmake"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    set(sel_rc ${rc} PARENT_SCOPE)
    set(sel_out "${o}${e}" PARENT_SCOPE)
    foreach(f selection selected run verify)
        set(c "")
        if(EXISTS "${out}/${f}.txt")
            file(READ "${out}/${f}.txt" c)
        endif()
        set(sel_${f} "${c}" PARENT_SCOPE)
    endforeach()
endfunction()

function(reset)
    g(reset -q --hard ${BASE})
    g(clean -fdq)
endfunction()

macro(expect_match name text regex)
    if(NOT "${text}" MATCHES "${regex}")
        fail("${name}: '${regex}' not found in: ${text}")
    endif()
endmacro()

# full run of the planted project: sets full_failed (sorted names) and full_all
function(full_run)
    execute_process(COMMAND "${CTEST}" -C Debug --output-junit "${WORK}/full.xml" WORKING_DIRECTORY "${B}"
                    OUTPUT_QUIET ERROR_QUIET)
    file(READ "${WORK}/full.xml" x)
    string(REGEX MATCHALL "<testcase name=\"[^\"]+\"[^>]*status=\"fail\"" fl "${x}")
    set(names "")
    foreach(l IN LISTS fl)
        string(REGEX REPLACE "<testcase name=\"([^\"]+)\".*" "\\1" n "${l}")
        list(APPEND names "${n}")
    endforeach()
    list(SORT names)
    set(full_failed "${names}" PARENT_SCOPE)
endfunction()

# ---- AC01 known leaf change ----
file(WRITE "${R}/area_a/data.txt" "ok but changed\n")
sel(leaf)
if(NOT sel_rc EQUAL 0 OR NOT sel_selected STREQUAL "t.a\n" OR NOT sel_run STREQUAL "t.a\nt.smoke\n"
   OR NOT sel_verify MATCHES "test-select verify: pass selected=2")
    fail("AC01 leaf: expected t.a (+ smoke) selected and a pass; got rc=${sel_rc} ${sel_selection}${sel_verify}")
endif()
file(WRITE "${R}/area_a/data.txt" "BROKEN\n")
sel(leaf_mutant)
full_run()
string(REPLACE "\n" ";" selected_list "${sel_selected}")
set(missed "${full_failed}")
if(missed AND selected_list)
    list(REMOVE_ITEM missed ${selected_list})
endif()
if(sel_rc EQUAL 0 OR NOT sel_verify MATCHES "case t.a fail" OR NOT full_failed STREQUAL "t.a" OR missed)
    fail("AC01 mutant: full-run failures (${full_failed}) must be inside the selection (${selected_list}) and the run must fail; rc=${sel_rc}")
else()
    message("AC01 leaf mutant: selected t.a; full run failed only t.a; selected run failed (6 tests in full, 2 selected)")
endif()
reset()
file(WRITE "${R}/named/n.txt" "changed\n")
sel(declared DRY_RUN=ON)
expect_match("AC01 declared input selects t.n" "${sel_selection}" "select t.n input:named/n.txt")
reset()

# ---- AC02 unknown resource, mapped full, stale row, no changes, unknown base ----
file(WRITE "${R}/resources/res.txt" "BROKEN\n")
sel(unknown)
if(NOT sel_selection MATCHES "verdict full-gate" OR NOT sel_selection MATCHES "reason unknown path resources/res.txt"
   OR sel_rc EQUAL 0 OR NOT sel_verify MATCHES "case t.r fail" OR NOT sel_run STREQUAL "t.a\nt.b\nt.n\nt.r\nt.skip\nt.smoke\n")
    fail("AC02 unknown resource: expected full-gate over all 6 tests and the failure of t.r; got ${sel_selection}${sel_verify}")
else()
    message("AC02 unknown resource: full-gate, executed list == full list (6), t.r failure found")
endif()
reset()
file(WRITE "${R}/fullpath/x.txt" "changed\n")
sel(mapped_full DRY_RUN=ON)
expect_match("AC02 mapped full" "${sel_selection}" "reason mapped full fullpath/x.txt")
reset()
file(WRITE "${R}/stalearea/x.txt" "changed\n")
sel(stale_row DRY_RUN=ON)
expect_match("AC02 stale row" "${sel_selection}" "reason stale map row map:7")
reset()
sel(no_changes)
if(NOT sel_rc EQUAL 0 OR NOT sel_selection MATCHES "verdict no-changes" OR NOT sel_run STREQUAL "t.smoke\n")
    fail("AC02 no changes: expected the smoke set only; got rc=${sel_rc} ${sel_selection}")
endif()
sel(no_changes_no_smoke SMOKE=OFF)
if(sel_rc EQUAL 0 OR NOT sel_out MATCHES "REFUSED verdict no-changes leaves nothing to run")
    fail("AC02 no changes without smoke must refuse; got rc=${sel_rc} ${sel_out}")
endif()
sel(bad_base BASE=0123456789abcdef0123456789abcdef01234567)
if(sel_rc EQUAL 0 OR NOT sel_out MATCHES "REFUSED git" OR EXISTS "${WORK}/out-bad_base/junit-1.xml")
    fail("AC02 unknown base must refuse and run nothing; got rc=${sel_rc}")
endif()

# ---- AC03 rename, delete, stale record, omitted dependency ----
g(mv area_a/data.txt area_b/moved.txt)
sel(rename DRY_RUN=ON)
if(NOT sel_selection MATCHES "change R-old area_a/data.txt" OR NOT sel_selection MATCHES "change R-new area_b/moved.txt"
   OR NOT sel_selected STREQUAL "t.a\nt.b\n")
    fail("AC03 rename: both paths and both areas expected; got ${sel_selection}")
endif()
reset()
file(MAKE_DIRECTORY "${R}/unmapped_dir")
g(mv area_a/data.txt unmapped_dir/data.txt)
sel(rename_unmapped DRY_RUN=ON)
expect_match("AC03 rename to unmapped" "${sel_selection}" "reason unknown path unmapped_dir/data.txt")
reset()
file(REMOVE "${R}/area_b/data.txt")
sel(delete_mapped DRY_RUN=ON)
if(NOT sel_selection MATCHES "change D area_b/data.txt" OR NOT sel_selected STREQUAL "t.b\n")
    fail("AC03 delete mapped: expected t.b; got ${sel_selection}")
endif()
reset()
file(REMOVE "${R}/resources/res.txt")
sel(delete_unmapped DRY_RUN=ON)
expect_match("AC03 delete unmapped" "${sel_selection}" "reason unknown path resources/res.txt")
reset()
# stale record: an earlier run's record and results claiming a pass must vanish
file(WRITE "${WORK}/out-stale/selection.txt" "test-select v1\nverdict selected\nselect planted.cached pass\n")
file(WRITE "${WORK}/out-stale/junit-9.xml" "<testsuite><testcase name=\"planted.cached\" status=\"run\"/></testsuite>\n")
file(WRITE "${R}/area_b/data.txt" "changed again\n")
sel(stale)
if(sel_selection MATCHES "planted.cached" OR EXISTS "${WORK}/out-stale/junit-9.xml" OR sel_verify MATCHES "planted.cached"
   OR NOT sel_selected STREQUAL "t.b\n")
    fail("AC03 stale record reused: ${sel_selection}${sel_verify}")
endif()
reset()
# omitted dependency: t.a reads other/dep.txt, which no row and no declared input names
file(WRITE "${R}/other/dep.txt" "BROKEN\n")
sel(omitted)
if(NOT sel_selection MATCHES "reason unknown path other/dep.txt" OR sel_rc EQUAL 0 OR NOT sel_verify MATCHES "case t.a fail")
    fail("AC03 omitted dependency: expected the full-gate fallback to find t.a; got ${sel_selection}${sel_verify}")
else()
    message("AC03 omitted dependency: full-gate fallback found the t.a failure")
endif()
reset()

# ---- AC04 batch: a selected case that skips ----
file(WRITE "${R}/skip/flag.txt" "SKIP\n")
sel(skip)
if(sel_rc EQUAL 0 OR NOT sel_verify MATCHES "case t.skip not-run" OR NOT sel_verify MATCHES "case t.smoke pass"
   OR NOT sel_verify MATCHES "test-select verify: incomplete")
    fail("AC04 skip: expected t.skip not-run and an incomplete aggregate; got rc=${sel_rc} ${sel_verify}")
else()
    message("AC04 batch: t.skip not-run, t.smoke pass, aggregate incomplete (non-zero)")
endif()
reset()

# ---- SC-005 real map against the real build's listing ----
if(BUILD_DIR)
    set(cfg_args "")
    if(CONFIG)
        set(cfg_args -C "${CONFIG}")
    endif()
    execute_process(COMMAND "${CTEST}" --show-only=json-v1 ${cfg_args} WORKING_DIRECTORY "${BUILD_DIR}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE listing ERROR_VARIABLE e)
    if(NOT rc EQUAL 0)
        fail("real listing of ${BUILD_DIR}: ${e}")
    else()
        file(WRITE "${WORK}/real-listing.json" "${listing}")
        execute_process(COMMAND "${REPO_CHECK}" test-select --check-map --map "${SOURCE}/cmake/test_selection_map.tsv"
                                --listing "${WORK}/real-listing.json" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
        message("${o}${e}")
        if(NOT rc EQUAL 0)
            fail("the real map has stale rows")
        endif()
    endif()
endif()

if(failures GREATER 0)
    message(FATAL_ERROR "test_select_fixture: ${failures} case(s) failed")
endif()
message("test_select_fixture: OK")
