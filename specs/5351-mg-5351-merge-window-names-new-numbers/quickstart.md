# Quickstart: MG-5351

Build `workspace_selective_merge_check` and `test_studio_merge` (Release), then:

```text
ctest --preset agent-ninja-release -R "workspace_selective_merge_standalone|workspace_merge_conflicts_standalone|test_studio_merge|test_studio_branch_switch"
```

Expected: all pass. At the commit of the test neither program compiles against the old code (`newNumbersText` is missing). In the studio: add a track on two branches,
**Edit > Merge from branch...**, Prepare merge, Merge; the text names the track with both numbers. See [contracts/new-numbers-text.md](contracts/new-numbers-text.md).
