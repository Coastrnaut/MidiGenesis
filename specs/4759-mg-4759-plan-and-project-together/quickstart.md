# Quickstart: MG-4759

Build `midigenesis` and `mg_core_tests`, then through the test pool:
`ctest --preset agent-ninja-release -R "^(cli\.mgl_pair_together|core\.output_files)" -j 8 --timeout 900`

Expected: all pass. By hand: patch a plan in place with `--out-project` naming a folder; the command exits 3 and the plan keeps its
bytes. The cases are in [the contract](contracts/pair-writing.md).
