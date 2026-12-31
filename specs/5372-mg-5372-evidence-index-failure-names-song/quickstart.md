# Quickstart: MG-5372

Build the Release preset, then:

```text
ctest --preset agent-ninja-release -R "backlog\.mg_5372\."
ctest --preset agent-ninja-release -R "backlog\.mg_3154\.|evidence\.r7_run_entry|fullsong\.fsc_"
```

| Line | Test | Shows |
|---|---|---|
| 1 | backlog.mg_5372.ac01_evidence_names_song | US1: both ways to keep a song; exit 5, the reason, the song file, the count |
| 2 | backlog.mg_5372.ac02_real_names_song | US2: messages, exit 3, song files, nothing sent afterwards |
| 3 | backlog.mg_5372.ac03_same_second_folders | US3: 50 rounds with 8 starts, each with its own folder; 200 rounds with 2 starts and no folder above theirs |
| 4 | the second command | SC-004: the older checks, unchanged |

Red first: the same tests at the test commit, before the code.
