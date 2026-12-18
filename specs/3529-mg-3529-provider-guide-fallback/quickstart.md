# Quickstart: MG-3529 (documentation only)

1. Build Release through the build token (the docs checks use `mg_repo_check`).
2. Run through the test token:
   `ctest --preset agent-ninja-release -R "^docs\.(guide_ai_composer|guide_facts_negative|online_offer_policy|jargon_check)$"`
3. Expected: all pass. The guide's Source facts table has the rows "The studio never switches provider by itself" and
   "The offline fallback is always announced with its reason", each naming `include/midigenesis/ai/online_offer.h` and
   its test in `tests/core_standalone/online_offer_check.cpp`.
4. Manual read: `docs/guides/ai-composer.md`, provider operations, paragraph "What is the same for all of them".


## Result (2026-12-18, slot-2, base proto/1217 73240b667)

Release build rc=0. Targeted run through the test token (build/docs3529.log): 40/40 passed, among them
docs.guide_ai_composer, docs.guide_privacy_security, docs.guide_facts_negative, docs.online_offer_policy,
docs.jargon_check (+ negative, selftest), docs.guide_audit_facts (+ negative), docs.soundfont_limits, build.tiers,
core.online_offer and test_transcript_controls (7/7 cases, deletedTextIsInNoWorkspaceFile included). Product guards
(agent-ninja-product, build/docs3529-product.log): 2374/2375 passed, 7 skipped; the one failure,
core.r7_linux_build_part1, is a missing <system_error> include in src/export/production_midi.cpp already on proto/1217
(commit 8069afc23), outside this branch; the lead fixes it on proto. No tracked docs file added.
