# Quickstart: MG-920

Prerequisites: Release build (agent-ninja-release), slot root as working directory.

1. `ctest --preset agent-ninja-release -R "^(core\.r7_form_score|cli\.r7_form_score)$"` -> both pass.
2. Manual: `midigenesis_ws studio snapshot --input tests/fixtures/mgl/genres/pop.mgl --seed 1 --out pop.mid` then
   `midigenesis_ws studio analyze form-score --input pop.mid --target AB --json` -> `result.boundaries`, `labels`,
   `score`; the same command on midigenesis_studio_core prints identical bytes.
3. Refusals: no `--input` -> exit 2; `--input x.mgl` -> exit 2; a text file named x.mid -> exit 5.
4. Equivalence: equivalence.md lists every input (classes D and S), its sha256 and the per-field verdicts against e02.
