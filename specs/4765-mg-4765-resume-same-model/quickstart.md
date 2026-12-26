# Quickstart: MG-4765

Prerequisites: a Release build of `mg_studio_tests` (Ninja agent preset), offscreen Qt. No network, no real model, no credential.

```text
ctest --preset agent-ninja-release -R "^backlog\.mg_4765\." -j 8 --timeout 900
ctest --preset agent-ninja-release -R "composer|resume|mg_4783|mg4749|role_model|ai_song_flow" -j 8 --timeout 900
```

| Test | Shows | Plant that turns it red |
|---|---|---|
| `another_model_is_asked` | US1: both names, 0 requests before the answer, No (Cancel, Enter, Escape) changes nothing, Yes goes on without repeating a turn, both names in the record, the next Resume | 1 no comparison, 2 the record forgets the first model |
| `same_name_other_kind`, `window_that_cannot_ask` | the edge cases of US1 | 1 |
| `same_model_is_not_asked` | US2: Claude and local AI, no question | 6 the window hands over no name (row "local AI") |
| `flow_names_its_model` | US2: "Compose with AI", plan, approval, generation, Resume | 3 the flow's name isn't handed over |
| `local_model_has_its_name` | FR-009, with the text of the real question | 6 |
| `no_ai_is_not_resumed` | US3: none chosen: not resumed, still resumable | 4 no refusal before the questions |
| `consent_refused` | US3: Yes, then no consent: not finished offline | 7 no refusal at the start |
| `older_record_is_asked` | US3: a record without the field | 5 an unnamed model counts as the same |

Plants: `C:/GIT/MidiGenesis-tmp/w-4803/4765-*.patch` (outside the repository).
