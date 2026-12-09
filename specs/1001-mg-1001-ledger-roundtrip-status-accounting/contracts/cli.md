# Contract: MG-1001 behaviour of mg_ledger

- Any writing command: stderr `mg_ledger: stale ledger: expected <h>, found <h>; reload and retry (internal error)`,
  exit 1, ledger unchanged, when MG_LEDGER_EXPECT_SHA256 differs from the on-disk SHA-256 or the file changed since
  load. MG_LEDGER_TEST_RACE_FROM=<file> (tests only): copied over the ledger right before the save-time check.
- validate: `ERROR <id>: successor <s> is unknown|is the feature itself`, `ERROR <id>: retired needs a reason`,
  `ERROR <id>: later-id ordering predecessor <p> unknown|is the feature itself`,
  `ERROR <id>: later-id ordering cycle through <p>` (enforced edges only; a soft edge that would close a cycle is
  not enforced and prints nothing, FR-016),
  `ERROR <id>: pass before later-id ordering predecessor <p> passed`.
- set ID pass: `REFUSED <id>: retired features are never newly passed (<reason>)`, exit 1; ordering refusals come
  through the validator as `REFUSED <id>: pass before later-id ordering predecessor <p> passed`.
- premerge check: `ORDER <id> <p> (later-id ordering predecessor not passed)` per --feature id, exit 1.
- evidence: status accounting section and the Round 6 row note (data-model.md).
- CTest: governance.r8_ledger_roundtrip, governance.r8_ledger_stale, governance.r8_status_accounting,
  governance.r8_later_id_ordering; governance.round6_migration (new self-test cases); governance.r8_mgid_unit.
