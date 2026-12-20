# Quickstart: MG-1964

Build `mg_core_tests` (agent preset) and run:

```
ctest --preset agent-ninja-release -R "^(ai\.repair_turn_payload|core\.prompt_kit|core\.songwriter_guide|core\.llm_song_plan)$"
```

Expected: all pass. `ai.repair_turn_payload` fails if the repair turn carries only codes (no message, hint, rejected
plan or hard/soft conflict lines).
