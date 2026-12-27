# Converge: MG-1323 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (not implemented).

The planned command `mg_evidence outage-explain` does not exist at 8d6b3e0d23: no `outage-explain` or `outage` command in
tools/evidence (grep), no tools/evidence/provider_outage.h (its MG-1351 dependency is not built either), no
tests/evidence/outage_explain/, and neither backlog.cap_0037.ac01_attribute_failures_to_status_feed nor
backlog.cap_0037.ac02_one_429_never_outage is registered (absent from ctest-8d6b-names.tsv). All 13 tasks are open.

| Item | Caller | Registered gate test | Gap |
|------|--------|----------------------|-----|
| FR-001..FR-009 | none (command missing) | none | **missing** |
| SC-001..SC-004 | none | none | **missing** |

Money/privacy/lost work: nothing is built, so nothing can pause, switch keys or resend; the risk is only that the
operator still has no per-failure explanation of an outage verdict.
