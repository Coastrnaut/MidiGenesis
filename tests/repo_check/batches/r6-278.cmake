# MG-316: Round 3 research review gate (was scripts/research_review_check.py and tests/round3_research.cmake); the
# negative test is the former tests/scripts/test_research_review_check.py.
mg_add_repo_check(NAME research.review_gate CHECK research-review
    PASS_REGULAR_EXPRESSION "research review: [0-9]+ verified Round 3 sources .*13/13 plan sources, [0-9]+ decisions mapped, [0-9]+ review findings, 0 defects")
mg_add_repo_check(NAME research.review_gate_negative CHECK research-review ARGS --self-test
    PASS_REGULAR_EXPRESSION "research review negative: [0-9]+/[0-9]+ mutations rejected, 0 failures")
# MG-145: frozen preregistration, sealed holdout, reproducibility manifest and pending human evidence (was
