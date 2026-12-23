# Quickstart: MG-4043

Build `mg_core_tests` and `mg_studio_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "ai_song_flow|llm_song_plan|llm_plan|composer_session"
```

The AI is a scripted stand-in; nothing is sent.

Expected: all pass. `lockedSongIsNotAsked` runs the five kinds of lock; `lockSetDuringTheRequest` locks while the answer is under way.

Planted fault, taken back afterwards: the check stands after the planning request. `lockedSongIsNotAsked` must fail on the number of requests.
Second: the check before the approval is left out. `lockSetDuringTheRequest` must fail on the stored session.

The results go to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4043-results.md`.
