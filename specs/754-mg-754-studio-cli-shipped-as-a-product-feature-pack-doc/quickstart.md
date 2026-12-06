# Quickstart: Studio CLI pack reference (MG-754)

1. Build the Release `midigenesis_ws` (slot: `agent-ninja-release`).
2. Regenerate: `python -I scripts/experiments/evidence.py cli-reference write --program build/windows-msvc-ninja/Release/midigenesis_ws.exe`
3. Check: `ctest --preset agent-ninja-release -R "^(governance\.r6_cli_reference_complete|governance\.r6_cli_reference_deterministic)"`
   gives 2 passed.
4. Negative: add a registry entry studio step `studio no such command` in a scratch root, or delete one `### studio`
   section from the reference: `check` fails naming it. Change one byte of cli.md: `deterministic` fails with `stale`.
