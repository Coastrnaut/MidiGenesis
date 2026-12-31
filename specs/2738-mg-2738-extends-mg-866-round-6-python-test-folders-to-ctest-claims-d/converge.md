# Converge (first look by the building agent): MG-2738

- date 2026-12-24, branch feat/group-9-build-tests-docs; outcome: part, not done (known condition from the ledger note:
  coverage of every retired negative harness and its right failure reason is unresolved; the residual has a new id)

Entry point: `mg_repo_check batch-parity` (tools/repo_check/checks/batch_parity.cpp:281). Its planted cases run in the
helper shards `governance.r6_repo_check_helpers` (tests/repo_check/CMakeLists.txt:10) and shards 2-3 (labels
`full,tier_fast,tier_gate`). By hand on 2026-12-24: "batch-parity self-test: OK (15 cases)"
(C:/GIT/MidiGenesis-tmp/group-logs/g9/selftest-batch-parity.log).

| Item | (a) path | (b) gate test | Gap |
|---|---|---|---|
| FR-001, FR-002 negatives for MG-866 records | batch_parity.cpp | r6_repo_check_helpers shards (FR-003 planted) | no |
| FR-003 planted records, SC-002 | batch_parity.cpp selfTest | helper shards | no |
| FR-004 trace, FR-005 no record change | trace.md; no parity file touched | none | no |
| SC-001 real tree: 7 of 7 MG-866 checks covered | 2026-12-24: the live `batch-parity` run (retired since cf1b87619f). Since 6227c9f348: `batch-parity --negatives` on the committed records | `backlog.mg_2738.sc001_real_records_covered` (gate tier) | closed: Passed in gate 38 (run 20261231T112840Z, 61ca852466), no. 3613 |

```
PATH      command: mg_repo_check batch-parity --self-test   (in the gate through mg_repo_check self-test --shard i/3)
INPUT     planted parity records
SEES      "batch-parity self-test: OK (15 cases)"
STORED    nothing
KILL      n/a
NOT       an MG-866 record whose negative has no reason is refused
TEST      governance.r6_repo_check_helpers, governance.repo_check_helpers_shard2, _shard3 (gate tier)
```

Plant: spec-handover/planted-MG-2738-negative-without-reason-accepted.patch; red log in spec-handover/MG-2738-plants-run-2026-12-24/.
T004 stays open (it names the retired `governance.r6_repo_check_batch_parity` and a `^(governance|docs)\.` run).
