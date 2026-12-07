# Quickstart: MG-911

1. `ctest --preset agent-ninja-release -R "^(evidence\.r7_claims|evidence\.r7_tables)$" --timeout 900` from the slot
   root: both pass; logs under build/windows-msvc-ninja/Release/evidence/r7_claims and r7_tables list each planted
   case and the read-only hashes before and after.
2. Manual: on a planted root, `mg_evidence claims holm --root R --json`, then `claims table`, then `tables render`,
   then `tables drift --root R --manuscript M`; compare with the evidence.py commands on a copy.
