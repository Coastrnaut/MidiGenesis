# MG-3606 scope

- [x] Input formats, defaults and path resolution are stated (FR-1).
- [x] Verification and per-row failure rules are explicit; one bad title never stops the batch (FR-2, FR-3).
- [x] Every reported field and its unit is named (FR-4).
- [x] No duplicated scoring math; unknown rows carry no ceiling number (FR-5).
- [x] Determinism, single output file and no paths in the report (FR-6).
- [x] CLI/MCP parity decision recorded with its reason and a parity test (FR-7).
- [x] Each success criterion names its fixture and tolerance; private data stays out of the repository (SC-4).
