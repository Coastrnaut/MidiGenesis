# Quickstart: checking the feature

1. Build `mg_core_tests mg_studio_tests` with the agent Ninja preset (CLAUDE.md, slot rules).
2. `ctest --preset agent-ninja-release -R "api_verb_route|mg4803" --timeout 900` with `QT_QPA_PLATFORM=offscreen`.
3. Expected: every case passes; the scripted stand-in counts 0 requests at every opening.
4. Plants (patch files outside the repository, listed in the final report) each turn their named test red.

What the cases cover is in [contracts/answer-line-and-notice.md](contracts/answer-line-and-notice.md).
