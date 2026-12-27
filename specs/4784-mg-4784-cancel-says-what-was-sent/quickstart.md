# Quickstart: check the words after a Cancel

All checks use stand-in connections; nothing is sent. After a Release build of `mg_studio_tests` and `mg_core_tests`:

```text
ctest --preset agent-ninja-release -R "mg_4784|mg_4805|test_proof_e_gui|test_ai_song_flow|test_verb_reply_kept|api_verb_route" -j 8
```

Expected: all pass. The texts are in [contracts/texts.md](contracts/texts.md).

| Scenario | Test |
|---|---|
| Verb page: Claude API and Claude Code, before and after the request left | `backlog.mg_4784.verb_page` |
| Sentence window: brief, Write and repair; closing, also after opening again | `backlog.mg_4784.sentence_window` |
| AI song flow: while the request is under way, while it waits, after an unusable first answer | `backlog.mg_4784.plan_request` |

Planted faults: `C:/GIT/MidiGenesis-tmp/w-4802/plants/*-4784-*.patch`; each turns its test red and is taken back afterwards.
