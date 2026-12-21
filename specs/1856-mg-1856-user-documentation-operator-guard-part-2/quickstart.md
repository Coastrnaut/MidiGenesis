# Quickstart: MG-1856

After building `midigenesis`, `midigenesis_ws`, `midigenesis_mcp`, `mg_core_tests` and `mg_repo_check`:

1. `ctest --preset agent-ninja-release -R "^docs\.documented_commands_run$"`: passes; the summary names `windows`.
2. `ctest --preset agent-ninja-release -R "^docs\.check(_negative)?$"`: both pass; the self-test detects HOST,
   UNVERIFIED, USAGE and NETWORK.
3. Remove `host=...` from one block of docs/guides/quickstart.md and rerun step 1: it fails with `HOST`.
