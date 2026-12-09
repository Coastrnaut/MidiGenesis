# governance.r8_integration_ref_drift (MG-1002, R8F04-AC01): the base moved since the pinned snapshot; the review
# reports the drift, refuses a candidate that has not merged the base, accepts an ordinary merge that preserves every
# base commit, lists files changed on both sides for semantic review, and refuses a rewritten pin.
#   -DREPO=<this checkout> -DSCRATCH=<dir>
cmake_minimum_required(VERSION 3.28)
set(DRIVER integration_ref_drift.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/integration_common.cmake")

set(R "${SCRATCH}/repo")
_ir_init("${R}")
_ir_commit("${R}" "pinned" tools/a.txt "a" shared/s.txt "s")
set(PIN "${head}")
_ir_git("${R}" branch feature)
_ir_commit("${R}" "base 1" base/b1.txt "b1")
_ir_commit("${R}" "base 2" shared/s.txt "s from base")
_ir_git("${R}" checkout -q feature)
_ir_commit("${R}" "feature" tools/a.txt "a2" shared/s2.txt "own")
set(RF "${SCRATCH}/review.json")
_ir_review_file("${RF}" ALLOWED "tools/" "shared/" PIN "${PIN}")

# not merged yet
_ir_run("${R}" main feature "${RF}")
_ir_has("drift count" "drift: base moved 2 commits since pin")
_ir_check("not merged exit 1" "rc EQUAL 1")
_ir_has("not merged reported" "base not merged")

# ordinary merge of the base: preserved
_ir_git("${R}" merge -q --no-edit main)
_ir_run("${R}" main feature "${RF}")
_ir_check("merged exit 0" "rc EQUAL 0")
_ir_has("base preserved" "base preserved")
_ir_lacks("merged base files are not outside" "OUTSIDE base/b1.txt")

# a file changed on both sides since the pin is listed for semantic review (informational)
_ir_commit("${R}" "feature edits shared" shared/s.txt "s from feature")
_ir_run("${R}" main feature "${RF}")
_ir_has("semantic review listed" "SEMANTIC shared/s.txt")
_ir_check("semantic is informational" "rc EQUAL 0")

# a rewritten pin (not an ancestor of the base)
_ir_git("${R}" checkout -q --orphan rewritten)
_ir_git("${R}" commit -q -m "unrelated root")
_ir_git("${R}" rev-parse HEAD)
set(ROOT2 "${git_out}")
_ir_git("${R}" checkout -q feature)
_ir_review_file("${SCRATCH}/rewritten.json" ALLOWED "tools/" "shared/" PIN "${ROOT2}")
_ir_run("${R}" main feature "${SCRATCH}/rewritten.json")
_ir_check("rewritten pin exit 1" "rc EQUAL 1")
_ir_has("rewritten pin reported" "REWRITTEN pin")

# no pin: drift not checked, base check still on
_ir_review_file("${SCRATCH}/nopin.json" ALLOWED "tools/" "shared/")
_ir_run("${R}" main feature "${SCRATCH}/nopin.json")
_ir_has("no pin" "drift: no pin given")
_ir_has("no pin base check still on" "base preserved")

_ir_finish()
