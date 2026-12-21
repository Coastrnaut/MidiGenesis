# Quickstart: MG-1860

From the slot root, after building `midigenesis`, `midigenesis_ws` and `mg_repo_check` (Release, Ninja preset):

1. `ctest --preset agent-ninja-release -R "^(governance|docs)\.r6_studio_action_audit$"`: both pass; the summary shows
   no planned row naming MG-685 or MG-691.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0342\.ac01_"`: passes, printing `cap_0342 ac01: OK`.
3. `mg_repo_check self-test studio-action-audit` (or the repo_check self-test test): the new planned-passed cases pass.
4. Open `tests/resources/generated/reference/cli/studio-action-audit.md`: the IA, legacy and MCP sections list 8 planned
   rows, all MG-3783.
