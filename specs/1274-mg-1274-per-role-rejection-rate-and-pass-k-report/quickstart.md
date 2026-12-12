# Quickstart: MG-1274

Check QUIET; build through the build token; then through `-DPOOL=test`:
`ctest --preset agent-ninja-release -R "^evidence\.r8_role_passk" --timeout 900` -> both tests pass
(`r8_role_passk: OK`, `r8_role_passk_refusals: OK`).
Manual: `mg_evidence role-passk --records tests/evidence/role_passk/fixtures/three-roles.jsonl --k 3 --json`.
