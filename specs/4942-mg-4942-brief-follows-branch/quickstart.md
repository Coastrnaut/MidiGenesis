# Quickstart: check it

Prerequisite: a Release build of the studio tests (`mg_studio_tests`).

```text
ctest --preset agent-ninja-release -R "test_mg4942_brief_follows_branch|test_mg4767_edit_here|test_brief_panel|test_g18_window_notes|test_mg4350_recovery_every_door"
```

Expected: all pass, offscreen; no network, no change outside each test's temporary folder.

By hand: open a song, write a brief, Edit > Switch branch to another branch. The panel shows that branch's brief or is empty. Type a word, switch back:
the first brief is there.

Wording: [contracts/kept-texts.md](contracts/kept-texts.md). Cases: [data-model.md](data-model.md).
