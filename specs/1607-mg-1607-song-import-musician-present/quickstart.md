# Quickstart: MG-1607

1. Build Release (slot). Run `ctest --preset agent-ninja-release -R "^backlog\.cap_0222\.ac0[1235-7]_"`: six tests pass.
2. Run the area: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0220|backlog\.cap_0593|backlog\.mg_3525|core\.musicxml|core\.audio|core\.file_io|core\.validate|cli\.smf_plausibility)"`
   (names of the touched areas; adjust to the registered names found by `ctest -N`): all pass.
