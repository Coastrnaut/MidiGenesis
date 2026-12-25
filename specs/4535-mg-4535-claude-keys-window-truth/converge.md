# Converge (first look, the builder's own): MG-4535

Date 2026-12-24. Commit: feat/t1-parts-b 755f93ebdc (built and run in slot-4). Outcome: every FR and SC has code and a test;
`docs.mg_4535_keys_text` passes only after the generated command catalogue is renewed (last commit of the branch). Planted faults
C:/GIT/MidiGenesis-tmp/spec-handover/planted-4535-*.patch, red logs in spec-handover/4535-plants-run-2026-12-24/.

| Item | Entry point | Test (exact ctest name) | State |
|---|---|---|---|
| FR-001 | src/gui/keys_panel.cpp:133-146 (summary), src/ai/keys/key_ring.cpp:404 (`keyRingGovernanceFacts`) | `backlog.mg_4535.ac01`, `core.r6_multikey_hard_stop` | passes; red with planted-4535-old-text |
| FR-002 | keys_panel.cpp:142-143 ("stopped since" / "stops at") | `backlog.mg_4535.ac01` (past and coming stop through the window's clock) | passes; red with old-text |
| FR-003 | keys_panel.cpp:137 (empty ring governs no sends) | `backlog.mg_4535.ac01` (empty ledger) | passes |
| FR-004 / FR-005 / FR-007 | src/cli/studio/studio_keys.cpp:384 (no `masked`), schema :525 (additionalProperties false) | `backlog.mg_4535.ac02` (0 four-character windows in import, dry-run, list output, ledger and log) | passes; red with planted-4535-last4 |
| FR-006 | no change to keys, caps or sends | `cli.r6_studio_keys`, `backlog.mg_4060.*` | pass |
| FR-008 | docs/cli/README.md keys row; generated docs/cli/command-catalog.md | `docs.mg_4535_keys_text` | passes after the catalogue renewal |
| SC-001 / SC-002 | as FR-004 / FR-001 | `backlog.mg_4535.ac02` / `backlog.mg_4535.ac01` | pass |

User path (B13.6), as built:
```
PATH      studio (offscreen) > Provider studio > Claude keys...; and midigenesis_ws studio keys import --file KEYS.txt (--dry-run)
INPUT     a ring ledger with two keys and the stop date in the past; two fixture keys, an isolated credential prefix
SEES      "Key ring (for the lanes that use it) ... stopped since D." and "The studio's own sends use the Claude account key and the budget in Provider studio > Cost and budget."; import lines by number, label and cap
STORED    no key characters in the output, the ledger or the log
KILL      close and reopen: the same text
NOT       an empty ledger: "The key ring is empty and governs no sends."
TEST      backlog.mg_4535.ac01, backlog.mg_4535.ac02
```
