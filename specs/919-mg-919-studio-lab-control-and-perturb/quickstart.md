# Quickstart (MG-919)

```text
midigenesis_studio_core studio lab control --kind arpeggio --like tests/fixtures/r7/smf/reference.mid --seed 20261203 --out c.mid --json
midigenesis_studio_core studio lab perturb --input tests/fixtures/r7/smf/reference.mid --kind jitter --strength 2 --seed 20261204 --out p.mid --json
ctest --preset agent-ninja-release -R "^(core\.r7_lab_control|core\.r7_lab_perturb|cli\.r7_lab_control)$"
```

Expected: the files' sha256 equal the pinned E59/E64 values in tests/fixtures/r7/lab/expected/oracle.json; the tests
pass. Contract: [contracts/lab-inputs-cli.md](contracts/lab-inputs-cli.md).
