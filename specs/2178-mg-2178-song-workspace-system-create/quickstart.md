# Quickstart: MG-2178

1. `ctest --preset agent-ninja-release -R "^backlog\.cap_0542a\.ac01_verify_revision_and_provenance_hashes$"` - planted
   chains in the memory store: untouched intact; each of 8 field edits on the first, a middle and the newest version
   reported at that version (24/24); delete and swap broken; pre-migration versions unchained, no problem.
2. `ctest -R "^backlog\.cap_0542a\.ac01_validate_folder$"` - a real song folder: an SQL edit of one version's author is
   reported by `midigenesis_ws validate --json`; a restored copy keeps the chain.
3. Regression: `^(backlog\.cap_0262\.ac01_audit_chain_detects_edit|workspace\.rescue_procedure|core\.workspace_service_standalone)$`.
No step contacts a provider.
