# Quickstart: MG-4317

1. Build Release and run `ctest -R "^research\.r6_e34$"`: green. The output names E34-A05, A05P, A06, A06P and A07 only when they fail.
2. Without a build tree of the studio (the core alone) the same test passes and says that the comparison with the program was left out.
3. `ctest -R "^governance\.r6_pin_manifest$"`: green, the new files are listed.
4. `git diff check/gate-35-all -- tests/r6/e34/fixtures/recorded/real tools/evidence/entries/e34.cpp`: empty.
