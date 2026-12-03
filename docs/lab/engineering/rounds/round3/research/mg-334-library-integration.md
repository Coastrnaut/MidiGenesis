# MG-334 Library integration: research note

Feature: rebuildable workspace library index with identity-based resolution. Spec:
specs/334-mg-334-library-integration/. Decision context: ADR R3-0001 (library is a rebuildable index, never
authoritative); MG-318 identities (S367).

| Source | Claim used (paraphrase) | Decision | Test |
|---|---|---|---|
| S593 Microsoft Learn, Distributed Link Tracking and Object Identifiers | Path references break when files or folders are renamed or moved; the link tracking service resolves a moved file by an object identifier that rename and backup keep but copies do not; its heuristic search looks four directory levels down and may fail or take time | Library entries are keyed by the workspace identity; a moved workspace is found by identity under the indexed folders (default depth 4); since a copied workspace keeps its identity, several locations are reported as ambiguous instead of choosing one; a location that now holds another identity is rejected | tests/core_standalone/workspace_library_check.cpp checkResolve; tests/workspace_qt/test_ws_cli.cpp libraryRebuildResolveAndInterrupted |
| S367 RFC 9562 (registered for MG-318) | UUIDs are identifiers, not derived from names | Identity never derived from paths or titles | same |

Limits: the scan only sees the folders the musician lists; a workspace moved outside them is reported missing, not
searched for across drives (unlike the operating system's link tracking). No timing claim is made.

Untested (converge note): skipping symbolic links and junctions during a scan has no automated test (creating them
needs extra privileges on the test host); the scan checks the entry type before descending.
