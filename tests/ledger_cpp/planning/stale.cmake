# governance.r8_ledger_stale (MG-1001, R8F01-AC05): two writers plan from the same ledger hash; the first lands, the
# second (naming the old hash in MG_LEDGER_EXPECT_SHA256) is refused with `stale ledger` and the file is unchanged;
# the retry with the current hash succeeds and keeps the first writer's note. A malformed hash and a change between
# the tool's own load and save (MG_LEDGER_TEST_RACE_FROM, tests only) are refused; a read-only command ignores a
# wrong hash. MG-4880: a writer that puts its ledger in place right after the last check (MG_LEDGER_TEST_FAULT=
# after-check-race) is never overwritten; the set-aside old ledger stays and blocks the next save until removed. All on a
# copy of this checkout's ledger.
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir>
# Lead correction (batch-gate records of 2026-12-11): MG-1000/1001/1002 are now recorded pass in the live ledger, so the copy
# reopens them (reopen_on_copy, state pending on the copy only) before the planted writes; every assertion is unchanged.
cmake_minimum_required(VERSION 3.28)
set(DRIVER stale.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/common.cmake")

set(L "${SCRATCH}/ledger.json")
_lg_copy_live("${L}")
reopen_on_copy("${L}" MG-1000 MG-1001 MG-1002)
file(SHA256 "${L}" H0)

# writer 1 lands with the planned hash
_lg_run("${L}" "MG_LEDGER_EXPECT_SHA256=${H0}" -- set MG-1000 in_progress --note "writer one")
_lg_check("writer 1 with the current hash succeeds" "rc EQUAL 0")
file(SHA256 "${L}" H1)
_lg_check("writer 1 changed the ledger" "NOT \"${H1}\" STREQUAL \"${H0}\"")

# writer 2 planned from H0: refused, file unchanged
_lg_run("${L}" "MG_LEDGER_EXPECT_SHA256=${H0}" -- set MG-1001 in_progress --note "writer two")
_lg_check("writer 2 with the old hash exit 1" "NOT rc EQUAL 0")
_lg_has("writer 2 stale message" "stale ledger: expected ${H0}, found ${H1}; reload and retry")
file(SHA256 "${L}" H2)
_lg_check("writer 2 left the file unchanged" "\"${H2}\" STREQUAL \"${H1}\"")

# upper-case hash is the same hash
string(TOUPPER "${H1}" H1U)
# retry with the current hash: succeeds, writer 1's note kept, no id duplicated
_lg_run("${L}" "MG_LEDGER_EXPECT_SHA256=${H1U}" -- set MG-1001 in_progress --note "writer two")
_lg_check("retry with the current (upper-case) hash succeeds" "rc EQUAL 0")
file(READ "${L}" J)
_lg_feature_index("${J}" MG-1000 I0)
_lg_feature_index("${J}" MG-1001 I1)
string(JSON N0 GET "${J}" features ${I0} notes)
string(JSON N1 GET "${J}" features ${I1} notes)
string(FIND "${N0}" "writer one" P0)
string(FIND "${N1}" "writer two" P1)
_lg_check("both writers' notes present" "NOT P0 EQUAL -1 AND NOT P1 EQUAL -1")
string(REGEX MATCHALL "\"id\": \"MG-1001\"" M "${J}")
list(LENGTH M NM)
_lg_check("MG-1001 appears once" "NM EQUAL 1")

# malformed expected hash: refused, unchanged
file(SHA256 "${L}" H3)
_lg_run("${L}" "MG_LEDGER_EXPECT_SHA256=abc" -- set MG-1002 in_progress)
_lg_check("malformed hash exit 1" "NOT rc EQUAL 0")
_lg_has("malformed hash message" "stale ledger: MG_LEDGER_EXPECT_SHA256 is not a SHA-256")
file(SHA256 "${L}" H4)
_lg_check("malformed hash left the file unchanged" "\"${H4}\" STREQUAL \"${H3}\"")

# a write landing between the tool's own load and save, without a named hash
set(OTHER "${SCRATCH}/other.json")
string(JSON _cur GET "${J}" current)
string(JSON J2 SET "${J}" updated_utc "\"2026-12-09T00:00:00Z\"")
file(WRITE "${OTHER}" "${J2}")
file(SHA256 "${OTHER}" HO)
_lg_run("${L}" "MG_LEDGER_TEST_RACE_FROM=${OTHER}" -- set MG-1002 in_progress)
_lg_check("race between load and save exit 1" "NOT rc EQUAL 0")
_lg_has("race message" "stale ledger: expected ${H4}, found ${HO}; reload and retry")
file(SHA256 "${L}" H5)
_lg_check("race: only the other writer's bytes are on disk" "\"${H5}\" STREQUAL \"${HO}\"")

# read-only command ignores a wrong hash and writes nothing
_lg_run("${L}" "MG_LEDGER_EXPECT_SHA256=${H0}" -- summary)
_lg_check("read-only command with a wrong hash exit 0" "rc EQUAL 0")
file(SHA256 "${L}" H6)
_lg_check("read-only command wrote nothing" "\"${H6}\" STREQUAL \"${H5}\"")

# MG-4880: a writer that ignores the lock puts its ledger in place right after the last check: the save is refused, the
# other writer's bytes stay under the ledger's name, the checked old ledger stays beside it and no temporary file is left
set(OTHER2 "${SCRATCH}/other2.json")
string(JSON J3 SET "${J2}" updated_utc "\"2026-12-10T00:00:00Z\"")
file(WRITE "${OTHER2}" "${J3}")
file(SHA256 "${OTHER2}" HO2)
_lg_run("${L}" "MG_LEDGER_TEST_RACE_FROM=${OTHER2}" MG_LEDGER_TEST_FAULT=after-check-race -- set MG-1002 in_progress)
_lg_check("after-check race exit 1" "NOT rc EQUAL 0")
_lg_has("after-check race message" "stale ledger: the ledger changed during the save")
file(SHA256 "${L}" H7)
_lg_check("after-check race: the other writer's bytes are on disk" "\"${H7}\" STREQUAL \"${HO2}\"")
file(GLOB _old "${SCRATCH}/ledger.json.*.old")
file(GLOB _tmp "${SCRATCH}/ledger.json.*.tmp")
list(LENGTH _old _nold)
_lg_check("after-check race: one set-aside old ledger, no temporary file" "_nold EQUAL 1 AND \"${_tmp}\" STREQUAL \"\"")
if(_nold EQUAL 1)
    file(SHA256 "${_old}" H8)
    _lg_check("after-check race: the set-aside file is the checked old ledger" "\"${H8}\" STREQUAL \"${H6}\"")
endif()
# the next save refuses while the set-aside file lies there, and names it
_lg_run("${L}" -- set MG-1002 in_progress)
_lg_check("leftover set-aside file exit 1" "NOT rc EQUAL 0")
_lg_has("leftover set-aside file message" "a stopped save left the old ledger as ")
file(SHA256 "${L}" H9)
_lg_check("leftover set-aside file: nothing written" "\"${H9}\" STREQUAL \"${HO2}\"")
# once it is removed, a save with no other writer leaves no extra file
file(REMOVE ${_old})
_lg_run("${L}" -- set MG-1002 in_progress --note "after the race")
_lg_check("clean save after the race exit 0" "rc EQUAL 0")
file(GLOB _left "${SCRATCH}/ledger.json.*.old" "${SCRATCH}/ledger.json.*.tmp")
_lg_check("clean save leaves no set-aside or temporary file" "\"${_left}\" STREQUAL \"\"")

# MG-4880: a save killed between its two steps (old ledger set aside, new one not yet placed): the whole old ledger is
# under the set-aside name; a reader says the save was stopped and names the step that puts it back (never an empty or
# new ledger); after that step the ledger reads as before
file(SHA256 "${L}" H10)
_lg_run("${L}" MG_LEDGER_TEST_FAULT=stop-after-set-aside -- set MG-1002 in_progress --note "killed save")
_lg_check("killed save exit 3" "rc EQUAL 3")
file(GLOB _old "${SCRATCH}/ledger.json.*.old")
list(LENGTH _old _nold)
_lg_check("killed save: no ledger under its name, one set-aside file" "NOT EXISTS \"${L}\" AND _nold EQUAL 1")
if(_nold EQUAL 1)
    file(SHA256 "${_old}" H11)
    _lg_check("killed save: the set-aside file is the whole old ledger" "\"${H11}\" STREQUAL \"${H10}\"")
    _lg_run("${L}" -- summary)
    _lg_check("reader after the killed save exit 1" "NOT rc EQUAL 0")
    _lg_has("reader names the stopped save" "a save was stopped; the ledger is kept as ")
    _lg_has("reader names the step that puts it back" "to put it back, rename that file to ")
    _lg_lacks("reader never takes it for a missing ledger" "FileNotFoundError")
    file(RENAME "${_old}" "${L}")
    _lg_run("${L}" -- summary)
    _lg_check("after the named step the reader works" "rc EQUAL 0")
    file(SHA256 "${L}" H12)
    _lg_check("after the named step the ledger is the old one" "\"${H12}\" STREQUAL \"${H10}\"")
endif()
file(GLOB _tmp "${SCRATCH}/ledger.json.*.tmp")
file(REMOVE ${_tmp})

_lg_finish()
