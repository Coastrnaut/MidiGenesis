# Quickstart: MG-650 validation

Prerequisites: Python 3.10+, CMake configured with `cmake --preset windows-msvc` (configure only; no build needed).

```bash
python -I tests/r6/claims_docs/check_claims_docs.py readme-status
python -I tests/r6/claims_docs/check_claims_docs.py loopback
python -I tests/r6/claims_docs/check_claims_docs.py engines
python -I tests/r6/claims_docs/check_claims_docs.py spec215
ctest --preset windows-msvc-release -N -R "^(governance\.r6_readme_status|docs\.r6_readme_loopback_wording|docs\.r6_engines_determinism_scope|docs\.r6_spec215_soft_tempo)"   # Total Tests: 4
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8
python -I tests/r6/claims_docs/check_claims_docs.py evidence --out .autonomy/evidence/MG-650/claims-docs-check.json
```

Expected: each command prints its OK line (see [contracts/claims-docs-checks.md](contracts/claims-docs-checks.md))
and exits 0; a planted stale README (`--readme tests/r6/claims_docs/fixtures/readme_status_stale_count.txt`) exits 1
with `ERROR RS2`.
