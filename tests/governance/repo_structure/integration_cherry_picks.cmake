# governance.r8_integration_cherry_picks (MG-1002, R8F04-AC03): only authorized fixes of a restricted (old platform)
# branch enter by cherry-pick; restricted history never becomes an ancestor; an unauthorized pick is refused and an
# authorized fix not yet picked is reported for the PM. Disposable repositories only.
#   -DREPO=<this checkout> -DSCRATCH=<dir>
cmake_minimum_required(VERSION 3.28)
set(DRIVER integration_cherry_picks.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/integration_common.cmake")

set(R "${SCRATCH}/repo")
_ir_init("${R}")
_ir_commit("${R}" "base" src/a.txt "a" src/b.txt "b" src/c.txt "c")
_ir_git("${R}" branch platform-old)
_ir_git("${R}" branch target)
_ir_git("${R}" checkout -q platform-old)
_ir_commit("${R}" "fix 1" src/a.txt "a fixed")
set(R1 "${head}")
_ir_commit("${R}" "fix 2" src/b.txt "b fixed")
set(R2 "${head}")
_ir_commit("${R}" "experiment 3" src/c.txt "c experiment")
set(R3 "${head}")
string(SUBSTRING "${R2}" 0 12 R2S)
string(SUBSTRING "${R3}" 0 12 R3S)
set(RF "${SCRATCH}/review.json")
_ir_review_file("${RF}" ALLOWED "src/" RESTRICTED platform-old PICKS "${R1}" "${R2}")

# r1 picked with the recorded line only: r2 reported unpicked (informational)
_ir_git("${R}" checkout -q target)
_ir_git("${R}" cherry-pick -x "${R1}")
_ir_run("${R}" main target "${RF}")
_ir_check("partial picks exit 0" "rc EQUAL 0")
_ir_has("unpicked authorized fix reported" "UNPICKED ${R2S}")
_ir_lacks("experiment not reported unpicked" "UNPICKED ${R3S}")

# r2 picked without the recorded line: recognised by its identical change
_ir_git("${R}" cherry-pick "${R2}")
_ir_run("${R}" main target "${RF}")
_ir_check("authorized picks exit 0" "rc EQUAL 0")
_ir_has("authorized picks OK" "cherry-picks: OK (2 authorized)")
_ir_lacks("no unpicked left" "UNPICKED")

# an unauthorized pick is refused
_ir_git("${R}" branch target-ok)
_ir_git("${R}" cherry-pick "${R3}")
_ir_run("${R}" main target "${RF}")
_ir_check("unauthorized pick exit 1" "rc EQUAL 1")
_ir_has("unauthorized pick named" "UNAUTHORIZED ${R3S}")

# merging the restricted branch makes its history an ancestor: refused
_ir_git("${R}" checkout -q -b merged target-ok)
_ir_git("${R}" merge -q --no-edit -X theirs platform-old)
_ir_run("${R}" main merged "${RF}")
_ir_check("restricted merge exit 1" "rc EQUAL 1")
_ir_has("restricted ancestor named" "RESTRICTED ${R3S}")

# a recorded source that is not on the restricted ref
_ir_git("${R}" checkout -q -b forged2 target-ok)
file(WRITE "${R}/src/e.txt" "e\n")
_ir_git("${R}" add -A)
_ir_git("${R}" rev-parse main)
set(MAINSHA "${git_out}")
_ir_git("${R}" commit -q -m "fake pick" -m "(cherry picked from commit ${MAINSHA})")
string(SUBSTRING "${MAINSHA}" 0 12 MAINS)
_ir_run("${R}" main forged2 "${RF}")
_ir_check("recorded source off the restricted ref exit 1" "rc EQUAL 1")
_ir_has("recorded source off the restricted ref named" "UNAUTHORIZED ${MAINS}")

_ir_finish()
