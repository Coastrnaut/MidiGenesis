# governance.r6_repin_cause (MG-651 User Story 5; batch R6-284, MG-859): the former tests/r6/goldens/test_repin_cause.py.
# Plants commits in a temporary git repository and runs cmake/repin_cause.cmake (which runs mg_repo_check repin-cause)
# over each one:
#   1. a fixture-only modification without a cause -> exit 1 naming the commit and the file;
#   2. fixture + product source in one commit -> accepted (cause product);
#   3. "Re-pin-cause: MG-651" and "Re-pin-cause: <sha>" -> accepted; "Re-pin-cause:" without a value, a value with extra
#      words and a mid-line mention -> rejected;
#   4. a reason entry added to the modified fixture -> accepted; prose containing the word is not a reason entry;
#   5. added and deleted fixture files and merge commits are not events; a test source whose changed line differs only
#      in a hex literal is an event (rejected without a cause); a bad range is a usage error (2).
#   cmake -DSRC=<repo> -DREPO_CHECK=<mg_repo_check> -DWORK=<build dir> [-DLOG=<parity log>] -P repin_cause_driver.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/driver_common.cmake")
set(NAME governance.r6_repin_cause)
set(FRONT "${SRC}/cmake/repin_cause.cmake")
string(REPEAT "0123456789abcdef" 4 H1)
string(REPEAT "fedcba9876543210" 4 H2)

r284_tmp(repin tmp)
set(repo "${tmp}/repo")
init_repo("${repo}")
set(fx "${repo}/tests/fixtures/x")
file(WRITE "${fx}/pins.json" "{\"midi_sha256\": \"${H1}\"}\n")
file(WRITE "${repo}/src/a.cpp" "int a() { return 1; }\n")
file(WRITE "${repo}/tests/check.cpp" "const char* kPin = \"${H1}\";\n")
commit_all("${repo}" "base" sha)

function(pin value)
    set(extra "")
    if(ARGC GREATER 1)
        set(extra "${ARGV1}")
    endif()
    file(WRITE "${fx}/pins.json" "{\"midi_sha256\": \"${value}\"${extra}}\n")
endfunction()

macro(check_one label sha)
    run("${label}" "${CMAKE_COMMAND}" "-DREPO=${repo}" "-DRANGE=${sha}~1..${sha}" "-DREPO_CHECK=${REPO_CHECK}"
        "-DWORK=${tmp}" -P "${FRONT}")
endmacro()

# 1. no cause
pin("${H2}")
commit_all("${repo}" "refresh goldens" bad)
check_one(no-cause "${bad}")
expect_rc(1 "cause-less re-pin must exit 1")
string(SUBSTRING "${bad}" 0 12 bad12)
expect_out("${bad12}" "violation must name the commit")
expect_out("tests/fixtures/x/pins.json" "violation must name the file")
# 2. product change in the same commit
pin("${H1}")
file(WRITE "${repo}/src/a.cpp" "int a() { return 2; }\n")
commit_all("${repo}" "change engine output" sha)
check_one(product "${sha}")
expect_rc(0 "fixture + product change must be accepted")
# 3. trailer forms
pin("${H2}")
commit_all("${repo}" "re-pin pins\n\nRe-pin-cause: MG-651" sha)
check_one(trailer-mg "${sha}")
expect_rc(0 "Re-pin-cause: MG-651 must be accepted")
pin("${H1}")
string(SUBSTRING "${bad}" 0 10 bad10)
commit_all("${repo}" "re-pin pins\n\nRe-pin-cause: ${bad10}" sha)
check_one(trailer-sha "${sha}")
expect_rc(0 "Re-pin-cause: <sha> must be accepted")
pin("${H2}")
commit_all("${repo}" "re-pin pins\n\nRe-pin-cause:" sha)
check_one(trailer-empty "${sha}")
expect_rc(1 "an empty Re-pin-cause must be rejected")
expect_out("malformed" "an empty Re-pin-cause is malformed")
pin("${H1}")
commit_all("${repo}" "Re-pin-cause: MG-651 plus other words" sha)
check_one(trailer-extra-words "${sha}")
expect_rc(1 "a cause value with extra words is malformed")
pin("${H2}")
commit_all("${repo}" "subject mentions Re-pin-cause: MG-651 mid-line" sha)
check_one(trailer-mid-line "${sha}")
expect_rc(1 "a cause mentioned mid-line must not count")
# 4. reason entry added to the fixture
pin("${H1}" ", \"previous_midi_sha256\": \"${H2}\", \"reason\": \"planted engine change\"")
commit_all("${repo}" "re-pin with a reason entry" sha)
check_one(reason-entry "${sha}")
expect_rc(0 "an added reason entry must be accepted")
pin("${H2}" ", \"note\": \"the reason is unknown\"")
commit_all("${repo}" "re-pin with prose only" sha)
check_one(reason-prose "${sha}")
expect_rc(1 "prose mentioning the word reason is not a reason entry")
# 5. non-events: added file, deleted file, merge commit
file(WRITE "${fx}/new.json" "{\"sha\": \"${H2}\"}\n")
commit_all("${repo}" "add a fixture" sha)
check_one(added-file "${sha}")
expect_rc(0 "an added fixture is not an event")
expect_out("0 re-pin event" "an added fixture is not an event")
file(REMOVE "${fx}/new.json")
commit_all("${repo}" "delete a fixture" sha)
check_one(deleted-file "${sha}")
expect_rc(0 "a deleted fixture is not an event")
expect_out("0 re-pin event" "a deleted fixture is not an event")
git_ok("${repo}" rev-parse HEAD)
set(base "${git_out}")
git_ok("${repo}" checkout -q -b side)
pin("${H2}" ", \"reason\": \"side branch\"")
commit_all("${repo}" "side re-pin with reason" sha)
git_ok("${repo}" checkout -q main)
file(WRITE "${repo}/README" "x\n")
commit_all("${repo}" "main work" sha)
git_ok("${repo}" merge -q --no-ff -m "merge side" side)
run(merge-range "${CMAKE_COMMAND}" "-DREPO=${repo}" "-DRANGE=${base}..HEAD" -DJSON=ON "-DREPO_CHECK=${REPO_CHECK}"
    "-DWORK=${tmp}" -P "${FRONT}")
expect_rc(0 "merge commits are not events")
expect_out("\"violations\": 0" "merge commits are not events")
# hex-only test-source change is an event
file(WRITE "${repo}/tests/check.cpp" "const char* kPin = \"${H2}\";\n")
commit_all("${repo}" "move pin" sha)
check_one(hex-only-test-source "${sha}")
expect_rc(1 "a hex-only test source change needs a cause")
expect_out("tests/check.cpp" "a hex-only test source change needs a cause")
# usage errors
run(bad-range "${CMAKE_COMMAND}" "-DREPO=${repo}" "-DRANGE=nosuch..HEAD" "-DREPO_CHECK=${REPO_CHECK}" "-DWORK=${tmp}"
    -P "${FRONT}")
expect_rc(2 "a bad range is a usage error (2)")
run(no-range "${CMAKE_COMMAND}" "-DREPO=${repo}" "-DREPO_CHECK=${REPO_CHECK}" "-DWORK=${tmp}" -P "${FRONT}")
expect_rc(2 "a missing range is a usage error (2)")
file(REMOVE_RECURSE "${tmp}")
finish(${NAME})
