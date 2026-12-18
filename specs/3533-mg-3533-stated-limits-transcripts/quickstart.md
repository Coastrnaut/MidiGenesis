# Quickstart: MG-3533

1. Build Release through the build token.
2. Run through the test token: `ctest --preset agent-ninja-release -R "^(test_transcript_controls|docs\.(jargon_check|guide_privacy_security|guide_ai_composer))$"`.
3. Expected: all pass. A failure of `deletedTextIsInNoWorkspaceFile` naming a file is a product defect: report it to the
   lead with that file; do not fix it under MG-3533.
4. Read the four guide places named in research.md.


## Result (2026-12-18, slot-2, base proto/1217 73240b667)

Release build rc=0. Targeted run through the test token (build/docs3529.log): 40/40 passed, among them
docs.guide_ai_composer, docs.guide_privacy_security, docs.guide_facts_negative, docs.online_offer_policy,
docs.jargon_check (+ negative, selftest), docs.guide_audit_facts (+ negative), docs.soundfont_limits, build.tiers,
core.online_offer and test_transcript_controls (7/7 cases, deletedTextIsInNoWorkspaceFile included). Product guards
(agent-ninja-product, build/docs3529-product.log): 2374/2375 passed, 7 skipped; the one failure,
core.r7_linux_build_part1, is a missing <system_error> include in src/export/production_midi.cpp already on proto/1217
(commit 8069afc23), outside this branch; the lead fixes it on proto. No tracked docs file added.
