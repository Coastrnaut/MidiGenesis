# Quickstart: MG-3589 (no real calls)

1. Build Release via the build token.
2. `ctest --preset agent-ninja-release -R "core.ai_verbs|gui.ai_verbs"` (offscreen).
3. Expected: every contract row passes on the stored replies in tests/fixtures/ai_verbs; request bytes equal the stored
   expected texts; Undo restores the base hash; sibling occurrences unchanged.
