# Quickstart: MG-1980

1. Build Release (agent build through the build token).
2. `ctest --preset agent-ninja-release -R "^(ai\.repair_turn_record|core\.refused_plan|test_refused_plan_archive|core\.r6_studio_song_flow|core\.llm_song_plan_divergence)$"`
3. Expected: `repair_turn_record_check: OK` with the repaired (1 turn), refused (2 turns), reopen, old-event and
   no-plan cases; the archive test shows the rejected text left out and the codes kept.
