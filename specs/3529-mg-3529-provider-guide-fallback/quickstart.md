# Quickstart: MG-3529 (documentation only)

1. Build Release through the build token (the docs checks use `mg_repo_check`).
2. Run through the test token:
   `ctest --preset agent-ninja-release -R "^docs\.(guide_ai_composer|guide_facts_negative|online_offer_policy|jargon_check)$"`
3. Expected: all pass. The guide's Source facts table has the rows "The studio never switches provider by itself" and
   "The offline fallback is always announced with its reason", each naming `include/midigenesis/ai/online_offer.h` and
   its test in `tests/core_standalone/online_offer_check.cpp`.
4. Manual read: `docs/guides/ai-composer.md`, provider operations, paragraph "What is the same for all of them".
