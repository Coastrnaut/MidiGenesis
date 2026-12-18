# Quickstart: MG-3530

1. Configure (new test file): `cmake --preset windows-msvc-ninja`, then build Release through the build token.
2. Run through the test token: `ctest --preset agent-ninja-release -R "^docs\.(soundfont_limits|jargon_check|guide_audit_facts)$"`.
3. Expected: all pass; `docs.soundfont_limits` prints `soundfont_limits: OK guide says over 1 GiB and older than 2.0;
   5 planted cases rejected`.
4. Read `docs/guides/troubleshooting.md`, both "Build and test problems" items: Python is asked only of people who build
   from source.


## Result (2026-12-18, slot-2, base proto/1217 73240b667)

Release build rc=0. Targeted run through the test token (build/docs3529.log): 40/40 passed, among them
docs.guide_ai_composer, docs.guide_privacy_security, docs.guide_facts_negative, docs.online_offer_policy,
docs.jargon_check (+ negative, selftest), docs.guide_audit_facts (+ negative), docs.soundfont_limits, build.tiers,
core.online_offer and test_transcript_controls (7/7 cases, deletedTextIsInNoWorkspaceFile included). Product guards
(agent-ninja-product, build/docs3529-product.log): 2374/2375 passed, 7 skipped; the one failure,
core.r7_linux_build_part1, is a missing <system_error> include in src/export/production_midi.cpp already on proto/1217
(commit 8069afc23), outside this branch; the lead fixes it on proto. No tracked docs file added.
