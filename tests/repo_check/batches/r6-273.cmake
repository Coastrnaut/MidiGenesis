# Batch R6-273 (MG-849): user-guide checks; parity record tests/repo_check/parity/r6-273.json. The two song and album
# guide tests read the live catalogues of the built tools and stay in tests/round5_song_album_guide.cmake (driver
# tests/repo_check/r6-273/song_album_driver.cmake).
# MG-575..MG-577: Round 3 guide facts (source facts, paths, links, ADRs, claims, wording; threat-model alignment and
# retention for privacy-security; dependency rules and ADR index for developer-architecture)
# (was scripts/guide_facts_check.py).
mg_add_repo_check(NAME docs.guide_ai_composer CHECK guide-facts ARGS --guide ai-composer
    PASS_REGULAR_EXPRESSION "guide facts ai-composer: OK \\([0-9]+ facts")
mg_add_repo_check(NAME docs.guide_privacy_security CHECK guide-facts ARGS --guide privacy-security
    PASS_REGULAR_EXPRESSION "guide facts privacy-security: OK \\([0-9]+ facts")
mg_add_repo_check(NAME docs.guide_developer_architecture CHECK guide-facts ARGS --guide developer-architecture
    PASS_REGULAR_EXPRESSION "guide facts developer-architecture: OK \\([0-9]+ facts")
# Negative self-test over every registered guide: each seeded defect class must be detected.
mg_add_repo_check(NAME docs.guide_facts_negative CHECK guide-facts ARGS --self-test
    PASS_REGULAR_EXPRESSION "guide facts selftest: all [0-9]+ defects detected")
# Fix after MG-180 (research mismatch item 4): the documented audit/wire-log field lists equal the code's lists
# (was scripts/audit_fields_doc_check.py).
mg_add_repo_check(NAME docs.audit_fields CHECK audit-fields PASS_REGULAR_EXPRESSION "audit_fields_doc_check: OK")
mg_add_repo_check(NAME docs.audit_fields_selftest CHECK audit-fields ARGS --self-test
    PASS_REGULAR_EXPRESSION "audit_fields_doc_check: self-test OK")
# RP-178 bug audit F8-02/F8-03: the song budget cites the recorded real song run and is not below its cost; the
# troubleshooting page describes the real crash recovery (workspace prompt, journal prompt) cited to code and tests
# (was scripts/guide_audit_facts_check.py).
mg_add_repo_check(NAME docs.guide_audit_facts CHECK guide-audit-facts
    PASS_REGULAR_EXPRESSION "guide audit facts: [0-9]+ checks, 0 defects")
mg_add_repo_check(NAME docs.guide_audit_facts_negative CHECK guide-audit-facts ARGS --self-test
    PASS_REGULAR_EXPRESSION "guide audit facts selftest: all [0-9]+ defects detected")
