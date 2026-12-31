# Quickstart: MG-4842

Build `mg_core_tests` and `mg_studio_tests` (preset `agent-ninja-release`), then run

```text
ctest --preset agent-ninja-release -R "mg4842|api_verb_route|streaming_claude|audit|provider_budget|uncached|budget|ai_song_flow"
```

By hand, with a stand-in or without sending anything: enter prices for the chosen model in the Provider studio, open "AI song", write a brief and choose 24 layers. The line
under the number names the amount set aside. Take the price away: it says that there is no price for the model yet.

The amounts and the wording are in [contracts/true-costs.md](contracts/true-costs.md).
