# MG-1357 converge

Date: 2026-12-24. Code commit: efaa2689de (branch feat/group-22-ai-routes, merged with integ/rolling 635d5b5629).
Outcome: DONE. Targeted run green after the older-audit test compared pass against pass (the fixture already gained earlier defaults on its first rewrite).

| Id | Entry point | Registered test |
|----|-------------|-----------------|
| FR-001 | src/qt/llm.cpp:276,280 (plain HTTP connect and first byte), :463, :468, :494 (guarded path) | backlog.cap_0071.ac01_record_time_first_byte_separately |
| FR-002 | src/qt/llm.cpp:681, :752 (compatible provider), src/qt/claude.cpp (Claude adapter), into StructuredResponse | same |
| FR-003 | src/ai/consent/audit.cpp:253 (optional connect_ms, first_byte_ms), :402 (read back) | same |
| FR-004 | fields written only when set (audit.cpp:253) | same (no-network and old-record cases) |
| FR-005 | src/qt/llm.cpp:234 clamp; audit.cpp clamps to [0, latency] | same |
| FR-006 | docs/guides/privacy-security.md optional-field row | same; docs.audit_fields* unchanged |
| FR-007 | MockHttpServer firstByteDelayMs on 127.0.0.1, MG_NO_LIVE_CALLS=1 | same |
| FR-008 | registered name | same |
| FR-009 | the fields are outside requestHash, responseHash and the schema hash | same |
| SC-001..SC-003 | 400 ms first-byte delay; fast first byte; old records byte-identical | same |
| SC-004 | planted-1357-total-only.patch | total-only turned the check red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants1-red.log) |

Acceptance (seven fields):
```
PATH   the compatible provider over the guarded transport to a loopback server (the studio's local route), offline
INPUT  a fake server on 127.0.0.1 that waits 400 ms before the first byte
SEES   the audit record: first_byte_ms >= 400, connect_ms <= first_byte_ms <= latency_ms
STORED the two optional fields in the audit JSON; absent for calls without a network attempt and for old records
KILL   not applicable: the record is written by the existing audit path, nothing is booked
NOT    no network attempt: the record keeps its old bytes
TEST   backlog.cap_0071.ac01_record_time_first_byte_separately (gate tier), provider and audit wrapper
```
Notes: no person-facing text added; the guide row lists the new optional fields. Checklist boxes are left to the outside reader.
