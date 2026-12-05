# Research: RP-169

- Decision: probe the pinned binaries directly (no build). Rationale: the lead names build f30c9b8d as the pin; building would change it. Alternatives: build main (rejected: build-heavy, not needed for a source-read inventory).
- Decision: main-only status from `git show origin/main:src/cli/main.cpp`, `src/cli_ws/ws_cli.cpp`, `src/workspace/commands.cpp` usage tables. Rationale: these are the only CLI entry points; the usage text lists every verb. Alternatives: grep all of src (used as a cross-check for `studio`; no `studio` verb exists on main).
- Decision: Qt runtime from C:/Qt/6.11.1/msvc2022_64/bin on PATH for midigenesis_ws.exe. Rationale: the build tree has no deployed DLLs (exit 127 without it).
- Decision: feature ownership of a command = prompts.md feature blocks that name it (scan of `studio <verb> [sub]` in each `## R6-xxx` block). Rationale: prompts.md is the Round 6 contract; the scan is mechanical and repeatable.
- Decision: step vocabulary load, generate, mgl, replay, metrics, instrument, export, compare, record. Rationale: the lead's eight steps, with "instrument" split out of "metrics" for experiment-specific checkers (adherence, theory, critique, toolsafety, bench, guards) so the gap list names them.
- Decision: legacy exit codes counted as documented via docs/guides/troubleshooting.md (0,2..6), workspace codes via `midigenesis_ws --help` and docs/guides/workspace-cli.md (0,2..7). Neither binary has `--version --json` (the R6-002 runner needs it).
