# Quickstart: check it

Prerequisite: a Release build of `mg_studio_tests`.

```text
ctest --preset agent-ninja-release -R "test_mg5019_text_without_song|test_mg4942_brief_follows_branch|test_mg4370_unsaved_edit_survives|test_studio$"
```

Expected: all pass, offscreen; no network, no change outside each test's temporary folder.

By hand: start the studio without a song, type into the plan editor, close. The message names the file.

Wording: [contracts/messages.md](contracts/messages.md). Cases: [data-model.md](data-model.md).
