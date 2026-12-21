# Quickstart: MG-2967

Build `mg_studio_tests` and `mg_repo_check` (Release, preset `agent-ninja-release`).

- `ctest -R "^gui\.arrangement_additions$"`: five checks pass.
- `mg_repo_check ux-capability --root .`: 0 orphans.
- By hand: Arrange workspace, View > Panels > Motif lane, choose an occurrence with the arrow keys; the timeline shows its
  range.
