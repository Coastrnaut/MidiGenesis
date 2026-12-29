# Quickstart: MG-4755

Build `midigenesis` and `mg_core_tests`, then through the test pool:
`ctest --preset agent-ninja-release -R "^(cli\.output_never_input|core\.output_files)" -j 8 --timeout 900`

Expected: all pass, and the output names each spelling (short name, symbolic link) it could not make. By hand:
`midigenesis mgl compile song.mgl --out song.mgl` exits 2 and `song.mgl` keeps its bytes.
