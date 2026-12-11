# governance.r8_integration_allowed_paths (MG-1002, R8F04-AC05): a feature branch that changes a file outside its
# allowed paths is blocked with the file named; allowed-only changes pass; renames, folder prefixes, a no-change
# candidate and invalid review files are covered. Disposable repositories only; the review changes nothing.
#   -DREPO=<this checkout> -DSCRATCH=<dir>
cmake_minimum_required(VERSION 3.28)
set(DRIVER integration_allowed_paths.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/integration_common.cmake")

set(R "${SCRATCH}/repo")
_ir_init("${R}")
_ir_commit("${R}" "base files" tools/a.txt "a" docs/keep.md "keep" other/x.txt "x")
_ir_git("${R}" branch feature)
_ir_git("${R}" branch stray)
_ir_git("${R}" branch renamed)
_ir_git("${R}" branch same)
set(RF "${SCRATCH}/review.json")
_ir_review_file("${RF}" ALLOWED "tools/" "docs/keep.md")

# allowed-only change: folder prefix and exact file
_ir_git("${R}" checkout -q feature)
_ir_commit("${R}" "feature work" tools/sub/new.txt "new" docs/keep.md "keep 2")
_ir_run("${R}" main feature "${RF}")
_ir_check("allowed-only exit 0" "rc EQUAL 0")
_ir_has("allowed-only summary" "allowed paths: OK (2 files)")
_ir_has("allowed-only review OK" "integration review: OK")

# a stray file outside the allowed paths blocks
_ir_git("${R}" checkout -q stray)
_ir_commit("${R}" "feature plus stray" tools/a.txt "a2" other/x.txt "x2")
_ir_run("${R}" main stray "${RF}")
_ir_check("stray exit 1" "rc EQUAL 1")
_ir_has("stray file named" "OUTSIDE other/x.txt")
_ir_lacks("allowed file not reported" "OUTSIDE tools/a.txt")
_ir_has("stray blocks" "integration review: BLOCKED")

# a rename from an allowed path into a disallowed path counts the new path
_ir_git("${R}" checkout -q renamed)
_ir_git("${R}" mv tools/a.txt other/a.txt)
_ir_git("${R}" commit -q -m "move out")
_ir_run("${R}" main renamed "${RF}")
_ir_check("rename out exit 1" "rc EQUAL 1")
_ir_has("rename target named" "OUTSIDE other/a.txt")

# a candidate equal to its base
_ir_git("${R}" checkout -q main)
_ir_run("${R}" main same "${RF}")
_ir_check("no-change exit 0" "rc EQUAL 0")
_ir_has("no-change summary" "allowed paths: OK (0 files)")
_ir_has("no-change base preserved" "base preserved")

# MG-1192: a review file with the older schema string (read from the one file that keeps it) is still accepted
file(STRINGS "${REPO}/cmake/integration_review_legacy_schema.txt" _legacy_schema LIMIT_COUNT 1)
_ir_review_file("${SCRATCH}/legacy.json" ALLOWED "tools/" "docs/keep.md" SCHEMA "${_legacy_schema}")
_ir_run("${R}" main feature "${SCRATCH}/legacy.json")
_ir_check("older schema exit 0" "rc EQUAL 0")
_ir_has("older schema review OK" "integration review: OK")

# usage errors: exit 2
_ir_run("${R}" main feature "${SCRATCH}/missing.json")
_ir_check("missing review file exit 2" "rc EQUAL 2")
_ir_has("missing review file message" "integration review: usage:")
_ir_review_file("${SCRATCH}/bad-schema.json" ALLOWED "tools/" SCHEMA "mg.other/1")
_ir_run("${R}" main feature "${SCRATCH}/bad-schema.json")
_ir_check("wrong schema exit 2" "rc EQUAL 2")
_ir_review_file("${SCRATCH}/empty.json")
_ir_run("${R}" main feature "${SCRATCH}/empty.json")
_ir_check("empty allowed_paths exit 2" "rc EQUAL 2")
file(WRITE "${SCRATCH}/nonote.json" "{\"schema\":\"mg.integration/2\",\"allowed_paths\":[\"tools/\"],\"restricted_ref\":\"main\",\"authorized_picks\":[{\"sha\":\"HEAD\"}]}")
_ir_run("${R}" main feature "${SCRATCH}/nonote.json")
_ir_check("pick without note exit 2" "rc EQUAL 2")
_ir_run("${R}" main no-such-branch "${RF}")
_ir_check("unknown candidate exit 2" "rc EQUAL 2")

_ir_finish()
