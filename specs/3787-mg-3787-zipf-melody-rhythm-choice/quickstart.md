# Quickstart: MG-3787

Build `mg_core_tests`, then run
`ctest --preset agent-ninja-release -R "^(backlog\.cap_0504\.ac03_zipf_melody_rhythm_choice|catalog\.(f10_metadata|f08_params|f09_matrix|integration))$"`.
Expected: `zipf_rhythm_check: OK` and the catalogue snapshot checks fresh.
`midigenesis catalog zipf_melody` lists the `rhythm` parameter.
