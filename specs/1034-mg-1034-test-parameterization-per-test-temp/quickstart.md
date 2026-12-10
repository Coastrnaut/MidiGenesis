# Quickstart: MG-1034
1. Configure and build (build token); `<build>/test-families.tsv` lists 6 families, 17 cases.
2. `ctest --preset agent-ninja-release -R "^governance\.r8_test_(families|temp_reset)"` (test token): all pass.
3. Run the 17 cases (names in data-model.md): all pass, each with its own TEMP folder.
4. Negative: configure a scratch copy with a wrong pass pattern on core.r6_album_palette: only that case fails.
