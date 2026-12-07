# Quickstart: MG-877

From the slot root (agent build through the build token, see CLAUDE.md):

1. Re-configure (new source files): `cmake --preset windows-msvc-ninja`.
2. Build Release: `cmake --build --preset agent-ninja-release`.
3. Run: `ctest --preset agent-ninja-release -R "^(core\.r6_theory_voice_checkers|core\.r6_theory_cadence_checker|core\.r6_theory_v2_checkers|governance\.r6_theory_reference|governance\.r6_theory_definitions_v2|governance\.r6_seam_contract_frozen)$"`.

Expected: all pass; `core.r6_theory_v2_checkers` prints `OK` with `acceptance=12/12`, `oracle=ran`, `mismatches=0`.
Seam check: `git diff main -- src/theory/checkers_harmony.cpp include/midigenesis/theory/checkers_harmony.h` is empty.
