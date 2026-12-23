# Quickstart: MG-4208

1. Build in the slot: `mg_core_tests` (through the build token, -j 5, --target only).
2. Run `ctest --test-dir build/windows-msvc-ninja -C Release -R "^core\.factory_(run|seam_damage)$"`; expected: passed,
   and the damage table's "wrong" counts no higher than MG-4182's (counts in the README of build-proto-1996e5c352).
3. Planted fault: take every repeated `BAR`; expected: core.factory_run fails on the case with notes under both lines.
4. Replay outside the repository (scratchpad r4182 tool) of the 87 songs plus w391:001 and w740:001: w2063:001 taken and
   marked, every other song's outcome and MIDI unchanged.
