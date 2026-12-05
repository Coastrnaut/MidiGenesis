# Batch R6-271 (MG-847): accessibility review, owner walkthrough and screenshot inventory checks; parity record
# tests/repo_check/parity/r6-271.json.
# MG-540: owner Narrator and high-contrast walkthrough (scripts, records, limitations; results only when recorded)
# (was scripts/accessibility_review_check.py).
mg_add_repo_check(NAME governance.accessibility_review CHECK accessibility-review
    PASS_REGULAR_EXPRESSION "accessibility review: OK")
mg_add_repo_check(NAME governance.accessibility_review_negative CHECK accessibility-review ARGS --self-test
    PASS_REGULAR_EXPRESSION "accessibility review selftest: all [0-9]+ defects detected")
# MG-569: owner walkthrough checklist (items pending, references exist, feedback dated and sourced, wording)
# (was scripts/owner_walkthrough_check.py).
mg_add_repo_check(NAME governance.owner_walkthrough CHECK owner-walkthrough
    PASS_REGULAR_EXPRESSION "owner_walkthrough_check: OK")
mg_add_repo_check(NAME governance.owner_walkthrough_negative CHECK owner-walkthrough ARGS --self-test
    PASS_REGULAR_EXPRESSION "self-test: OK")
