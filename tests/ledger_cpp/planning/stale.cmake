# governance.r8_ledger_stale (MG-1001, R8F01-AC05): two writers plan from the same ledger hash; the first lands, the
# second (naming the old hash in MG_LEDGER_EXPECT_SHA256) is refused with `stale ledger` and the file is unchanged;
# the retry with the current hash succeeds and keeps the first writer's note. A malformed hash and a change between
# the tool's own load and save (MG_LEDGER_TEST_RACE_FROM, tests only) are refused; a read-only command ignores a
# wrong hash. All on a copy of this checkout's ledger.
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir>
# Lead correction (G-R8-7 records, 2026-12-11): MG-1000/1001/1002 are now recorded pass in the live ledger, so the copy reopens
# them (_r8_reopen_on_copy, state pending on the copy only) before the planted writes; every assertion is unchanged.
cmake_minimum_required(VERSION 3.28)
set(DRIVER stale.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/common.cmake")

set(L "${SCRATCH}/ledger.json")
_r8_copy_live("${L}")
_r8_reopen_on_copy("${L}" MG-1000 MG-1001 MG-1002)
file(SHA256 "${L}" H0)

# writer 1 lands with the planned hash
_r8_run("${L}" "MG_LEDGER_EXPECT_SHA256=${H0}" -- set MG-1000 in_progress --note "writer one")
_r8_check("writer 1 with the current hash succeeds" "rc EQUAL 0")
file(SHA256 "${L}" H1)
_r8_check("writer 1 changed the ledger" "NOT \"${H1}\" STREQUAL \"${H0}\"")

# writer 2 planned from H0: refused, file unchanged
_r8_run("${L}" "MG_LEDGER_EXPECT_SHA256=${H0}" -- set MG-1001 in_progress --note "writer two")
_r8_check("writer 2 with the old hash exit 1" "NOT rc EQUAL 0")
_r8_has("writer 2 stale message" "stale ledger: expected ${H0}, found ${H1}; reload and retry")
file(SHA256 "${L}" H2)
_r8_check("writer 2 left the file unchanged" "\"${H2}\" STREQUAL \"${H1}\"")

# upper-case hash is the same hash
string(TOUPPER "${H1}" H1U)
# retry with the current hash: succeeds, writer 1's note kept, no id duplicated
_r8_run("${L}" "MG_LEDGER_EXPECT_SHA256=${H1U}" -- set MG-1001 in_progress --note "writer two")
_r8_check("retry with the current (upper-case) hash succeeds" "rc EQUAL 0")
file(READ "${L}" J)
_r8_feature_index("${J}" MG-1000 I0)
_r8_feature_index("${J}" MG-1001 I1)
string(JSON N0 GET "${J}" features ${I0} notes)
string(JSON N1 GET "${J}" features ${I1} notes)
string(FIND "${N0}" "writer one" P0)
string(FIND "${N1}" "writer two" P1)
_r8_check("both writers' notes present" "NOT P0 EQUAL -1 AND NOT P1 EQUAL -1")
string(REGEX MATCHALL "\"id\": \"MG-1001\"" M "${J}")
list(LENGTH M NM)
_r8_check("MG-1001 appears once" "NM EQUAL 1")

# malformed expected hash: refused, unchanged
file(SHA256 "${L}" H3)
_r8_run("${L}" "MG_LEDGER_EXPECT_SHA256=abc" -- set MG-1002 in_progress)
_r8_check("malformed hash exit 1" "NOT rc EQUAL 0")
_r8_has("malformed hash message" "stale ledger: MG_LEDGER_EXPECT_SHA256 is not a SHA-256")
file(SHA256 "${L}" H4)
_r8_check("malformed hash left the file unchanged" "\"${H4}\" STREQUAL \"${H3}\"")

# a write landing between the tool's own load and save, without a named hash
set(OTHER "${SCRATCH}/other.json")
string(JSON _cur GET "${J}" current)
string(JSON J2 SET "${J}" updated_utc "\"2026-12-09T00:00:00Z\"")
file(WRITE "${OTHER}" "${J2}")
file(SHA256 "${OTHER}" HO)
_r8_run("${L}" "MG_LEDGER_TEST_RACE_FROM=${OTHER}" -- set MG-1002 in_progress)
_r8_check("race between load and save exit 1" "NOT rc EQUAL 0")
_r8_has("race message" "stale ledger: expected ${H4}, found ${HO}; reload and retry")
file(SHA256 "${L}" H5)
_r8_check("race: only the other writer's bytes are on disk" "\"${H5}\" STREQUAL \"${HO}\"")

# read-only command ignores a wrong hash and writes nothing
_r8_run("${L}" "MG_LEDGER_EXPECT_SHA256=${H0}" -- summary)
_r8_check("read-only command with a wrong hash exit 0" "rc EQUAL 0")
file(SHA256 "${L}" H6)
_r8_check("read-only command wrote nothing" "\"${H6}\" STREQUAL \"${H5}\"")

_r8_finish()
