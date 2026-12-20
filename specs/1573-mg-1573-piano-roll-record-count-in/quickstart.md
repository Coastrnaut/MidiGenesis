# Quickstart: Record with a count-in

1. Build `mg_core_tests` (and `mg_studio_tests` for the recorder) through the build token.
2. `ctest --preset agent-ninja-release -R "backlog.cap_0204.ac01|recorder"`.
3. Expected: count-in notes dropped; take notes within a sixteenth of their beats; the exported file has only the
   song's notes. See [contracts/count-in.md](contracts/count-in.md).
