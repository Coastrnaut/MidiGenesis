# Quickstart: validate MG-861

```bash
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 8
ctest --preset windows-msvc-release -N -R "^(governance\.oracle_independence|governance\.r6_oracle_smf_parity)"   # the 2 named tests (plus the 4 fixture-setup tests ctest lists for FIXTURES_REQUIRED; add -FA ".*" to list only the 2)
ctest --preset windows-msvc-release -R "^(governance\.oracle_independence|governance\.r6_oracle_smf_parity)$" -j 8
ctest --preset windows-msvc-release -R "^oracle\.(production_midi|smf_reader_selftest|tempo_map|visual_|export_bundle|cli_bundle)" -j 8
```

Expected: all pass; `governance.r6_oracle_smf_parity` prints `oracle smf parity: N/N cases`;
`git ls-files tests/oracles/*.py tests/scripts/test_smf_reader_independent.py tests/scripts/test_production_oracle_negative.py`
no longer lists the four ported oracles or the two harnesses. Parity record: `.autonomy/evidence/MG-861/parity.md`.
