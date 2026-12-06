# Quickstart: MG-748

1. Build: `cmake --build --preset agent-ninja-release` (agents through the build token).
2. Core check: `ctest --preset agent-ninja-release -R "^core\.r6_critique_counterfactual$"` scores the hand-built
   answer key exactly, refuses a changed mapping, plants every class twice byte-identically.
3. CLI: `midigenesis_ws studio critique counterfactual --input tests/fixtures/r6/main/songs/main-01.mgl --classes
   leap_insertion --sizes 2 --seed 1 --json` gives exit 0, outcome `scored`, mapping_sha256 and one pair; repeat gives
   identical stdout.
4. Full: `ctest --preset agent-ninja-release -R "^(core\.r6_critique_counterfactual|cli\.r6_critique_counterfactual)$"`
   (2 tests).
