# Quickstart: MG-4765

Prerequisites: a Release build of `mg_studio_tests` (Ninja agent preset), offscreen Qt. No network, no real model, no credential.

```text
ctest --preset agent-ninja-release -R "^backlog\.mg_4765\." -j 8 --timeout 900
ctest --preset agent-ninja-release -R "composer|resume|mg_4783|mg4749|role_model|ai_song_flow" -j 8 --timeout 900
```

| Test | Shows | Plant that turns it red |
|---|---|---|
| `anotherModelIsAsked` | US1: both names, 0 requests before the answer, No changes nothing, Yes goes on without repeating a turn, both names in the record, the next Resume | 1 no comparison, 2 the record keeps the first model |
| `sameModelIsNotAsked` | US2: Session tab and flow, no question | 3 the flow's name isn't handed over |
| `noAiIsNotResumed` | US3: none set up, consent refused: not resumed, still resumable | 4 goes on offline |
| `olderRecordIsAsked` | US3: a record without the field | 5 an unnamed model counts as the same |
| `localModelHasItsName` | FR-009 through the studio's window, with the text and the default button of the real question | 6 the window hands over no name |

Plants: `C:/GIT/MidiGenesis-tmp/w-4803/4765-*.patch` (outside the repository).
