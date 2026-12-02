# Quickstart: validate MG-585

Prerequisites: Release build of the worktree (`cmake --preset windows-msvc`, `cmake --build --preset
windows-msvc-release -j 6`) and the core-only Release build.

1. Policy (Qt-free): `ctest --preset windows-msvc-core-release -R "core\.online_offer"` -> `online_offer_check: OK`.
2. Probe fixtures: `python -I tests/scripts/test_offline_probe.py` -> `test_offline_probe: OK`.
3. Launched studio, offer pending: `ctest --preset windows-msvc-release -R "release\.offline_pre_acceptance"` ->
   `pre-acceptance: NO OUTBOUND CONNECTION`; the JSON report lists 0 violations and 0 proxy attempts.
4. Documents: `python -I scripts/online_offer_docs_check.py` -> `online offer docs: OK`.
5. Regression: `ctest --preset windows-msvc-release -R "governance\.offline_probe|test_consent_policy|release\.offline_smoke"`.

See [contracts/online-offer-policy.md](contracts/online-offer-policy.md) and [data-model.md](data-model.md).
