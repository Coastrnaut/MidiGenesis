# Quickstart: MG-4965

Offscreen, made-up transcripts in a fresh temporary folder. Build `mg_studio_tests` (see CLAUDE.md, "Slot rules"), then:

1. `ctest --preset agent-ninja-release -R "^backlog\.mg_4965\."`: all pass. Each asks the real question box and answers with Enter, Escape, close, No and Yes.
2. `ctest --preset agent-ninja-release -R "^test_provider_studio$"`: the transcript rules of MG-4173 hold.
3. Plants, one at a time (patch files outside the repository, rebuilt, then taken back):

| Plant | Red |
|-------|-----|
| "all" deletes without asking | `backlog.mg_4965.all_asks_first` |
| "kept" deletes without asking | `backlog.mg_4965.kept_asks_first` |
| Yes is the preset answer | `all_asks_first`, `kept_asks_first` |
| no second look after Yes | `backlog.mg_4965.change_while_open_asks_again` |
| a refusal is not said in the note | `all_asks_first`, `kept_asks_first` |
| the kept count stays after "all" | `backlog.mg_4965.all_clears_the_kept_count` |

By hand: Provider studio > Transcripts and sharing, keep transcripts for some days, make one request with a mock, press "Delete all transcripts".
