# Quickstart: MG-4051

Build mg_studio_tests; run `ctest --preset agent-ninja-release -R "^backlog\.mg4051\."`:
- `backlog.mg4051.ac01_claude_failure_announced` - Compose with Claude, the MOCK refuses as overloaded: 1 notice with the
  code, "offline" and "nothing was sent again"; the status bar says "made offline"; 1 adapter send.
- `backlog.mg4051.ac01_local_failure_announced` - the same through Compose with the local model.
Planted fault: `announcePlanFallback` returns nothing (only the status word): both fail.
