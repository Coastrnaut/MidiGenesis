# governance.r8_spec_history_missing (MG-1003, R8F02-AC05): a feature whose spec_path never existed in history, or exists
# only untracked, blocks the pre-deletion audit with a remedial line; no commit is guessed; null spec_path is counted.
#   -DMG_LEDGER=<mg_ledger> -DSCRATCH=<dir>
cmake_minimum_required(VERSION 3.28)
set(DRIVER missing.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/common.cmake")

set(R "${SCRATCH}/repo")
_sh_ledger(L MG-720 null MG-721 "specs/721-mg-721-cited" MG-722 "specs/722-mg-722-stale-path"
    MG-723 "specs/723-mg-723-untracked")
_sh_init("${R}" LEDGER "${L}")
_sh_commit("${R}" "cited spec" "specs/721-mg-721-cited/spec.md" "spec\n")
file(MAKE_DIRECTORY "${R}/specs/723-mg-723-untracked")
file(WRITE "${R}/specs/723-mg-723-untracked/spec.md" "never committed\n")

_sh_run("${R}" audit)
_sh_check("audit exit 1" rc EQUAL 1)
_sh_has("stale path blocked" "SPEC_NO_HISTORY MG-722 specs/722-mg-722-stale-path")
_sh_has("stale path remedial" "remedial: MG-722 ")
_sh_has("untracked folder blocked" "SPEC_NO_HISTORY MG-723 specs/723-mg-723-untracked")
_sh_has("untracked remedial" "remedial: MG-723 ")
_sh_lacks("cited feature not blocked" "MG-721")
_sh_lacks("null spec_path not blocked" "MG-720")
_sh_has("audit summary" "spec history audit: 2 blocked (1 cited, 1 without spec_path)")

_sh_run("${R}" map --out "${SCRATCH}/cit.json")
_sh_has("map counts the uncitable" "mapped 1 citations (2 without history)")
file(READ "${SCRATCH}/cit.json" J)
string(FIND "${J}" "MG-722" _p722)
string(FIND "${J}" "MG-723" _p723)
_sh_check("no guessed citation for MG-722" _p722 EQUAL -1)
_sh_check("no guessed citation for MG-723" _p723 EQUAL -1)

# only good features: audit passes
set(R2 "${SCRATCH}/good")
_sh_ledger(L2 MG-720 null MG-721 "specs/721-mg-721-cited")
_sh_init("${R2}" LEDGER "${L2}")
_sh_commit("${R2}" "cited spec" "specs/721-mg-721-cited/spec.md" "spec\n")
_sh_run("${R2}" audit)
_sh_check("clean audit exit 0" rc EQUAL 0)
_sh_has("clean audit summary" "spec history audit: OK (1 cited, 1 without spec_path)")

# not a repository: usage error (the ceiling keeps Git from finding the checkout that holds the build tree)
set(ENV{GIT_CEILING_DIRECTORIES} "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}/plain/.autonomy")
file(WRITE "${SCRATCH}/plain/.autonomy/ledger.json" "${L2}")
execute_process(COMMAND "${MG_LEDGER}" --root "${SCRATCH}/plain" spec-history audit RESULT_VARIABLE rc
    OUTPUT_VARIABLE out ERROR_VARIABLE err)
_sh_check("no Git repository exit 2" rc EQUAL 2)

_sh_finish()
