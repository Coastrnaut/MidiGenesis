# Quickstart: Build guide commands checked (MG-3784)

1. Build the tool: `cmake --build --preset agent-ninja-release --target mg_repo_check`.
2. Run the check: `ctest --preset agent-ninja-release -R "^docs\.build_guide_commands_exist$"`. Expected: passed, with
   `build guide commands: ... 0 defects`.
3. Run the self-test: `mg_repo_check build-guide-commands --self-test`. Expected: every planted case reported (an
   unknown preset gives `PRESET`).
4. Plant a wrong preset by hand in a copy of the guide (`cmake --preset no-such-preset` in a `host=windows` block) and
   run with `--guide`: exit 1 and a `PRESET` line.
