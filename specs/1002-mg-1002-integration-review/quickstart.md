# Quickstart: MG-1002

1. Build tree configured (`cmake --preset windows-msvc-ninja`), then
   `ctest --preset agent-ninja-release -R "^governance\.r8_integration_" -j 4 --timeout 900`.
2. Expected: three tests pass, each log ending `<driver>.cmake: all N cases ok`.
3. Manual review of a branch (lead): write a review file (data-model.md) and run the command in contracts/cli.md;
   exit 1 lists the blocking findings.
