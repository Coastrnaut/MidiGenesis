# MG-810 (R6-187) governance.r6_operator_skills_lint: every .claude/skills/r6-*/SKILL.md has frontmatter with exactly
# `name` (= its folder) and `description`; the families table of r6-run-experiment/SKILL.md lists every
# families/*.md with the sha256 of its LF bytes, so the SKILL.md sha256 that each operator transcript header records
# also fixes the runbooks; with midigenesis_ws built, the header `skills` of a recorded `op studio info` session equal
# the on-disk r6-*/SKILL.md sha256. Planted copies: a stale family hash and an extra frontmatter key are reported.
# `cmake -P` with -DPYTHON -DREPO -DWORK [-DWS].
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/skills_common.cmake")
set(tr "-")
if(MG_SK_HAVE_WS)
    file(GLOB songs "${REPO}/tests/fixtures/r6/main/songs/*.mgl")
    list(SORT songs)
    list(GET songs 0 song)
    mg_op(h studio info --input "${song}" --clock 2026-01-01T00:00:00Z --seed 7 --session skills-h
          --sessions "${WORK}/sessions" --root "${WORK}" --bin "${BIN}")
    mg_op_expect(h 0 completed "op studio info")
    set(tr "${WORK}/sessions/skills-h/transcript.jsonl")
else()
    message(STATUS "skip: midigenesis_ws not built (transcript header not checked)")
endif()
mg_sk_clean(lint - "${tr}")
set(fam "r6-run-experiment/families")
mg_sk_plant(hash d)
file(APPEND "${d}/${fam}/metric-validity.md" "\nA line added after the table was written.\n")
mg_sk_expect(lint "${d}" family_hash "metric-validity.md edited")
mg_sk_plant(key d)
mg_sk_edit("${d}/r6-replay-verify/SKILL.md" "---\n\n" "allowed-tools: Bash\n---\n\n")
mg_sk_expect(lint "${d}" frontmatter "extra allowed-tools key")
mg_op_report(r6_operator_skills_lint "${MG_SK_SUMMARY}; 2/2 planted defects reported")
