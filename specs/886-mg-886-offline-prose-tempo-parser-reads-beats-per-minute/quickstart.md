# Quickstart: MG-886

```
ctest --preset agent-ninja-release -R "^(cli\.r6_brief_robustness|governance\.r6_brief_robustness_selftest|core\.r6_prose_tempo_units|core\.composer_brief|core\.prompt_tempo)$"
```
Expected: 5 tests pass; the robustness report has 0 silent tempo defaults.
