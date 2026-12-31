# Quickstart: check MG-4610

1. Release build of the branch in a build slot.
2. `ctest --preset agent-ninja-release -R "claude_cli_intent|cli_verb_intent|claude_cli_studio_route|reply_kept|shared_log" -j 8` with
   QT_QPA_PLATFORM=offscreen.
3. Expected: the stopped send is named at the next start, the stand-in's start count stays 1, and `intents.jsonl` holds no request text.
4. Plants: spec.md, "Planted faults of User Story 3"; patches and logs in C:/GIT/MidiGenesis-tmp/spec-uncertain/planted/.
