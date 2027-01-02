# Quickstart: check it

Prerequisite: a Release build of `mg_core_tests` and `mg_studio_tests`.

```text
ctest --preset agent-ninja-release -R "core.workspace_plan_bridge_standalone|test_mg5018_drafts_stay_readable|test_composer_save_status|test_mgl_workspace"
```

Expected: all pass, offscreen; no network, no change outside each test's temporary folder.

Cases: [data-model.md](data-model.md). Wording: [contracts/draft-limit.md](contracts/draft-limit.md).
