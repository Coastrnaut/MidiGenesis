# Quickstart: MG-1117 validation (own build tree)

1. `ctest -R "^governance\.r6_style_band_sources$"` -> pass; output equals base-output.txt (self-test first, no `SELF-TEST FAIL`).
2. `ctest -R "^governance\.r8_style_band_pinned$"` -> pass: same result on a root without the literature folder; planted mismatched copy exits 2 naming the file and pin commit.
