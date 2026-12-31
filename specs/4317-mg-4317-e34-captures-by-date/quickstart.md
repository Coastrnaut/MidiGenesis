# Quickstart: MG-4317

1. Build Release and run `ctest --preset agent-ninja-tier-extended -R "^research\.r6_e34$"`: green (the usual presets leave this test out). The output names the checks E34-A05 to E34-A08 only when they fail.
2. In a core-only build, `ctest --test-dir <build folder> -C Release -R "^research\.r6_e34$"` passes and says that the comparison with the program was left out.
3. `ctest -R "^governance\.r6_pin_manifest$"`: green; the three new answers and MANIFEST.json have rows (the two
   other new files hold no checksum).
4. `git diff ede17c2281 -- tests/r6/e34/fixtures/recorded/real tools/evidence/entries/e34.cpp`: empty.
5. `ctest --preset agent-ninja-release -V -R "^core\.short_track_names$"`: green, with "12 texts, 6 goals".
