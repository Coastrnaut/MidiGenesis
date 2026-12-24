# Outside converge: MG-3452 (real_validation connect uses the key ring)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (3)
`mg_real_run connect --share` takes the ring's active key, records only label, length and masked tail, refuses `--key-file` beside `--share`, and the gate test proves the main path. Not tested: the no-usable-key and ring-unavailable failures, the share's spend file staying unchanged, and the printed output holding no key.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | CLI `mg_real_run connect` (paid-run client, tests/tools/real_validation_main.cpp:12 -> mgrv::run tests/tools/real_validation.cpp:9863) -> resolveShare sets g_share.ring :9453, :9520 (called :9935) -> dispatch :9952 -> cmdConnect :6940 -> ring branch :6963, ensureRing :6967, mock key :6975 / makeKeyRingCredentialSource :6980 | test_real_validation_connect (tier_gate, windows_only; Passed): connectUsesKeyRing, source "key ring" and label k1, tests/qt/test_real_validation_connect.cpp:233-238 | result.json key.source "key ring", checked :237 | None |
| FR-002 | cmdConnect :6990-6997 (masked, length, label, source; registerSessionSecret), wipeString :7084 | same test: no mock key text in any file of the out and ring folders, :241-245 | key.masked / label in result.json, checked :237-238 | None (stdout see SC-002) |
| FR-003 | cmdConnect :6947-6950 (exit 2 before any read) | same test: exit 2, no result.json, :252-255 | "usage: connect takes its key from the key ring with --share; drop --key-file" (:6948), text not checked | None (text unchecked) |
| FR-004 | cmdConnect key-file branch :6999-7011 | same program: connectSelectsNewestOpusAndDeletesTestCredential :144-190, connectHonoursPinnedModel, connectBlockedWithoutKeyFile :213-220 (Passed) | "first account of --key-file" source, not checked | None |
| FR-005 | cmdConnect :6967-6970 (keyring.unavailable), :6986-6988 (keyring.no_usable_key), no send because key is empty :7012 | none: no connect test with an empty or unopenable ring | error codes in result.json, not checked | Failure paths not tested |
| FR-006 | cmdConnect makes no reserve or charge call (:6940-7085) | same test compares ledger keys before and after, :247-250; the share's spend file is not compared | n/a | Spend file not checked |
| SC-001 | as FR-001 | test_real_validation_connect (Passed), exit 0 and label k1, :233, :238 | as FR-001 | None |
| SC-002 | as FR-002 | same test checks files only (:241-245); stdout/stderr not captured | n/a | Printed output not checked |
| SC-003 | as FR-004 | test_real_validation_connect (Passed) incl. the key-file slots | n/a | None |

## Gaps
- FR-005: no test for the no-usable-key or ring-unavailable connect failures.
- FR-006: the share's spend file is not compared before and after.
- SC-002: the command's printed output is not checked for key text.
