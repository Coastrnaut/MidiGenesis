# Quickstart: MG-738

1. Build Release (`cmake --build --preset agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "^(governance\.r6_cli_docs|docs\.r6_cli_cookbook_runs)$"`: both pass.
3. Evidence: `build/windows-msvc-ninja/tests/r6_cli_cookbook_transcript.txt` lists every recipe line with its exit.
4. Negative check: change one `# exit 0` in the cookbook to `# exit 3` and rerun docs.r6_cli_cookbook_runs: it fails
   naming the recipe and line; remove one row from the guide index and rerun governance.r6_cli_docs: it fails naming
   the command. Revert both.
