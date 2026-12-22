# Quickstart: MG-2327

Build `midigenesis` through the build token; run
`ctest --preset agent-ninja-release -R "^(backlog\.r8_054\.ac04_documented_exit_examples|cli\.exit_codes)$"`. Expected: pass.
Planted fault: make the batch failure exit 0 (or drop the example from the table): the test fails.
See [contracts/exit-examples.md](contracts/exit-examples.md).
