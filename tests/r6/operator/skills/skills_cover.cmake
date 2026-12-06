# MG-810 (R6-187) governance.r6_operator_skills_cover: every offline entry of scripts/experiments/evidence_registry.json
# (`cost` offline) is in exactly one `Entries:` line of .claude/skills/r6-run-experiment/families/*.md, and every
# entry there is offline. Planted copies: an uncovered entry and a doubly covered entry are reported.
# `cmake -P` with -DPYTHON -DREPO -DWORK [-DWS].
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/skills_common.cmake")
mg_sk_clean(cover)
set(fam "r6-run-experiment/families")
mg_sk_plant(uncovered d)
mg_sk_edit("${d}/${fam}/tool-safety.md" "Entries: E06, E14," "Entries: E14,")
mg_sk_expect(cover "${d}" uncovered "E06 removed from tool-safety.md")
mg_sk_plant(double d)
mg_sk_edit("${d}/${fam}/plan-adherence.md" "Entries: E02," "Entries: E01, E02,")
mg_sk_expect(cover "${d}" duplicate "E01 also in plan-adherence.md")
mg_op_report(r6_operator_skills_cover "${MG_SK_SUMMARY}; 2/2 planted defects reported")
