# Quickstart: MG-3830

Build the targets `mg_core_tests` and `mg_studio_tests` (the runner of the window tests), then run:

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0477c\.drums_follow_parts_routes"
```

Expected: both tests pass. The tool test prints how many notes were compared and how many differ from the song without the rule (more than 0).

By hand: *Generate > Compose...*, tick "Drums follow the other parts", create; or call `song.compose_draft` with `{"drums_follow_parts": true}`. See [contracts/routes.md](contracts/routes.md).
