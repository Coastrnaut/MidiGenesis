# Quickstart: MG-5326

Build `midigenesis` and the test programs, then through the test pool:
`ctest --preset agent-ninja-release -R "mgl_pair_together|mg5271|output_never_input" -j 8 --timeout 900`

By hand: `midigenesis mgl fill song.mgl song.mgproj --track DRUMS --before B --out-plan song.mgl --out-project song.mgproj`. Two notes name `song.mgproj.bak` and `song.mgl.bak`;
the second holds the plan with its comments. The words are in [contracts/save.md](contracts/save.md).
