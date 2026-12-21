# Quickstart: MG-3780

Build `mg_core_tests`, `mg_studio_tests` and `midigenesis`; run
`ctest --preset agent-ninja-release -R "backlog\.cap_0247\.ac0[24]|shell_simple" -j 8 --timeout 900`.
Expected: each failure kind shows its class; an unknown code shows "Generation failed"; the card's unmet items equal the
CLI's for the saved song.
