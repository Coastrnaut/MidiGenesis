# Quickstart: MG-3782

Build `mg_core_tests` and `mg_studio_tests`; run
`ctest --preset agent-ninja-release -R "backlog\.cap_0247\.ac0[67]|shell_simple|cap_0243" -j 8 --timeout 900`.
Expected: a chords-only song shows no empty-song header; the matching song has no MISMATCH line, the transposed copy
has one on every sounding row, the empty section reads "estimated undefined".
