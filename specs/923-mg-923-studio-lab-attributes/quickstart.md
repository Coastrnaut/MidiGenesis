# Quickstart: MG-923

```
studio snapshot --input tests/fixtures/mgl/genres/pop.mgl --seed 1 --out pop.mid --json
studio lab attributes --brief tests/fixtures/r7/lab_attributes/sidecar.json --prompt-id S01 --score pop.mid --mode e57 --json
studio lab attributes --brief tests/fixtures/r7/lab_attributes/sidecar.json --prompt-id S01 --score pop.mid --mode e56 --plan tests/fixtures/mgl/genres/pop.mgl --json
ctest --preset agent-ninja-release -R "^(core\.r7_lab_attributes|cli\.r7_lab_attributes)$"
```

Expected: exit 0, `met` per attribute equal to the oracle (tests/fixtures/r7/lab_attributes/oracle.json); refusals as
contracts/lab-attributes-cli.md.
