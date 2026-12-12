# Quickstart: MG-1042 validation

Prerequisites: Release build of `mg_evidence` (agent-ninja-release), through the build token.

1. `mg_evidence kit validate --definition tests/evidence/kit/definitions/two-arm-dev.json --operations
   tests/evidence/kit/catalogs/operations-dev.json --brief-sets tests/evidence/kit/catalogs/brief-sets-dev.json`
   → exit 0, canonical JSON and `definition_sha256`; run twice, same bytes.
2. Each file in `tests/evidence/kit/definitions/invalid/` → exit 5 with the code and path in its file name.
3. `kit migrate --registry tests/evidence/kit/legacy/registry-planted.json --entry E01 --out <tmp>/e01.json` → equals
   `goldens/e01-draft.json`; `kit validate` on it → `evidence.kit.draft`.
4. `kit map ... --equivalence equivalent` without `--signoff` → `evidence.kit.equivalence_unsigned`.
5. Tests: `ctest --preset agent-ninja-release -R "^evidence\.r8_kit_def_"` through the test token.
