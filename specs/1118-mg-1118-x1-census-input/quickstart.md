# Quickstart: MG-1118 validation (own build tree)

1. `ctest -R "^regression\.x1_census$"` -> `x1_census: OK 132 outputs`.
2. `ctest -R "^regression\.x1_census_negative$"` -> pass: the planted table defects, the root without `docs/lab/paper/exp/` passes, the changed briefs byte is refused with the sha256 message.
3. `cmake -E sha256sum tests/fixtures/x1_census/briefs.json` equals the `artifact-manifest.json` pin.
