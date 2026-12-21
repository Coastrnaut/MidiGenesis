# Quickstart: MG-2582

1. Build `mg_studio_tests` and `mg_core_tests` (Release).
2. `ctest -R "^(backlog\.r8_309\.|core\.contextual_actions|gui\.context_ai)"`: all pass.
3. By hand: select bars in the roll, Regenerate selection, choose Density "denser" and Contour "same": the preview names both and the measured result.
