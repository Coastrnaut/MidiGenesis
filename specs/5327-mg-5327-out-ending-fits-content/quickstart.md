# Quickstart: MG-5327

Build `midigenesis` and `mg_core_tests`, then through the test pool:
`ctest --preset agent-ninja-release -R "^(cli\.midi_over_song|cli\.output_never_input|core\.output_files)" -j 8 --timeout 900`

By hand: `midigenesis pipeline groove.json --out song.mgproj` exits 2, and `song.mgproj` keeps its bytes. The words are in [contracts/refusal.md](contracts/refusal.md).
