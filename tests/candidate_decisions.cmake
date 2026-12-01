# Round 3 candidate decisions (MG-507..MG-511): keep as alternative, selective acceptance, reject and retain, candidate
# export. Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset including
# core-only; the studio panel test lives in tests/gui (globbed there).

# MG-507: candidate branch promotion - selection by record or version (verified against the expected content), a
# non-colliding suggested name, keep as alternative with main's token, history and undo state and every other branch
# record unchanged (receipt and world oracle), durable verified origin (also after reopening and read-only), no origin
# for other branches, double promotion reported, nine refusals store nothing.
add_executable(candidate_branch_promotion_core_check core_standalone/candidate_branch_promotion_check.cpp)
target_link_libraries(candidate_branch_promotion_core_check PRIVATE mg_core)
mg_apply_flags(candidate_branch_promotion_core_check)
add_test(NAME core.candidate_branch_promotion_standalone COMMAND candidate_branch_promotion_core_check)
set_tests_properties(core.candidate_branch_promotion_standalone PROPERTIES PASS_REGULAR_EXPRESSION "candidate_branch_promotion_check: OK")
