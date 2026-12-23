# Quickstart: MG-3331

1. Build Release with the agent preset.
2. Run `ctest --preset agent-ninja-release -R "^(backlog\.mg3331\.|cli\.studio_plan_response$)"`.

The fixture plan text is written by the check program itself (tasks T003). The cases name their source ask (see the spec's AC table).
