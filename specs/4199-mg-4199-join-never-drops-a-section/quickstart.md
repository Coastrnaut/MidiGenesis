# Quickstart: MG-4199

1. Build `mg_core_tests` with the preset `agent-ninja-release`.
2. Run `ctest --preset agent-ninja-release -R "^core\.factory_(run|seam_damage)$"`. Both pass.
3. Planted fault: take the two lines with the `SECTION` question out of the search for repeated lines, build, and run `core.factory_run`. It
   fails with "sections that come again are held". Put the lines back.
4. The outcomes in one table: [contracts/join-outcomes.md](contracts/join-outcomes.md).
