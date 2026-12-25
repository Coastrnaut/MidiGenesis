# Converge: MG-1301 (group 19, 2026-12-24)

- Date: 2026-12-24 (EST). No commit of product code for this id in the group run.
- Outcome: LEFT OUT in this group run; the feature stays pending. Nothing of FR-001..FR-010 is built.
- Why: time and size (five stories over the local detection, the key ring, its file location, the command line and the
  routing table); the group built MG-4287, 1620, 1294, 1315, 1310, 1365, 1367 (AC-2, AC-5), 1316 and 1320 first.
- Read for the next run: the key source today comes from the saved key only in the studio's connection
  (src/gui/ai_connection.cpp), the ring ledger path rule lives in src/qt/key_ring_vault.cpp (defaultKeyRingLedgerPath) and
  src/cli_ws/studio_host.cpp (openKeyRing). Tests must use an in-memory credential store and scratch ledgers only; no real
  stored key is read (FR-010).
- No owner text is involved, except that any change to the wording shown before a key is sent (consent) needs the owner's
  yes; the plan adds none.

| FR | Status | Entry point (file:line) | Test |
|---|---|---|---|
| FR-001, FR-002 choose among loaded local models | not built | src/qt/local_detect.cpp | backlog.cap_0015.ac01 (planned) |
| FR-003, FR-004, FR-005 key ring as the Claude key source | not built | src/gui/ai_connection.cpp | backlog.cap_0015.ac02 (planned) |
| FR-006 ring file location | not built | src/qt/key_ring_vault.cpp, src/cli_ws/studio_host.cpp | backlog.cap_0015.ac03 (planned) |
| FR-007, FR-008 saved key in keys list | not built | src/cli/studio/studio_keys.cpp cmdKeysList | backlog.cap_0015.ac04 (planned) |
| FR-009 routing table save | not built | src/qt (RoutingTableStore, planned) | backlog.cap_0015.ac05 (planned) |
| FR-010 no key text | not built | - | - |

Acceptance (research template): no PATH exists yet for any point; none is counted as met (rule 4).
