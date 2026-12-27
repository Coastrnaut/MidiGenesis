# Outside converge: MG-2357

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome converged (0 gaps)

Note: every box in tasks.md is `[ ]`, but T001-T011 and T013 are present at fc642405e1 (RunSetup and kRunSetupFields
include/midigenesis/ai/audit.h:57-61,181-237,299; stamping src/ai/consent/audit.cpp:622; CLI row
src/cli/studio/studio_audit.cpp:258; check tests/core_standalone/run_setup_compare_check.cpp; host test
tests/cli/CMakeLists.txt:1807; tests/qt/test_provider_factory.cpp:116). `core.provider_ops` named in the regex is not a
registered test (T012 was conditional).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 run-setup record with all fields | studio window provider route (e.g. "Plan with local LLM and compose" gui/mainwindow.cpp:2322) -> qt ProviderChain built in provider_factory.cpp:367, caps declared :488, temperature :499 -> RecordingProvider::send src/ai/consent/audit.cpp:549 -> noteRunSetup :622-645 | backlog.r8_084.ac01; tier_gate; Passed (:210-220 every field, unknown prompt format / absent temperature) | - | no |
| FR-002 no text, credentials, paths; redaction | studio window provider route (e.g. "Plan with local LLM and compose" gui/mainwindow.cpp:2322) -> qt ProviderChain built in provider_factory.cpp:367, caps declared :488, temperature :499 -> RecordingProvider::send src/ai/consent/audit.cpp:549 -> noteRunSetup :622-645 (redactTelemetryValue :636-643) | backlog.r8_084.ac01; tier_gate; Passed (planted S4 brief marker :285) | - | no |
| FR-003 contract subset + stable fingerprint | contractFields audit.cpp:109, contractFingerprint | backlog.r8_084.ac01; tier_gate; Passed (fingerprint mismatch refused :227) | - | no |
| FR-004 comparable only on equal fingerprints, name fields | `studio audit compare A B` row studio_audit.cpp:258 -> cmdAuditCompare :125 -> ai::compareAudits :134 | backlog.r8_084.ac01; tier_gate; Passed (one case per field, S2 budget :266-275); backlog.r8_084.ac01_host; tier_gate; Passed (caps pair names budget) | reason names prompt_format/system_hash/brief_hash/tool_schema_hash/output_schema_hash/budget/setup_unknown/contract_changed; checked | no |
| FR-005 per-run facts only when comparable | `studio audit compare A B` row studio_audit.cpp:258 -> cmdAuditCompare :125 -> ai::compareAudits :134 | backlog.r8_084.ac01; tier_gate; Passed (:256), backlog.r8_084.ac01_host; tier_gate; Passed (runs 2, mock) | - | no |
| FR-006 old audits read unchanged | auditFromJson audit.cpp:159 (absent = unknown) | backlog.r8_084.ac01; tier_gate; Passed (:232-236 bytes unchanged, setup_unknown) | - | no |
| FR-007 read-only CLI, JSON, sends nothing | `studio audit compare A B` row studio_audit.cpp:258 -> cmdAuditCompare :125 -> ai::compareAudits :134 | backlog.r8_084.ac01_host; tier_gate; Passed (file only read :364; missing argument exit 2) | "name two audit files: studio audit compare <audit A> <audit B>" (studio_audit.cpp:129); code checked, text not | no |
| FR-008 test fails without setup / with different contracts | n/a (test) | backlog.r8_084.ac01; tier_gate; Passed (S1 :265, S2 :266) | - | no |
| FR-009 mocks only, labelled mock | n/a (test constraint) | backlog.r8_084.ac01; tier_gate; Passed (:218), backlog.r8_084.ac01_host; tier_gate; Passed (mock warning :361) | "mock" warning; checked | no |
| FR-010 stamped from first send, contract_changed | studio window provider route (e.g. "Plan with local LLM and compose" gui/mainwindow.cpp:2322) -> qt ProviderChain built in provider_factory.cpp:367, caps declared :488, temperature :499 -> RecordingProvider::send src/ai/consent/audit.cpp:549 -> noteRunSetup :622-645 (:630 contractChanged) | backlog.r8_084.ac01; tier_gate; Passed (S3 later system prompt) | - | no |
| FR-011 no transcript text, no ranking | `studio audit compare A B` row studio_audit.cpp:258 -> cmdAuditCompare :125 -> ai::compareAudits :134 | backlog.r8_084.ac01; tier_gate; Passed (:261 no text/ranking marks) | - | no |
| FR-012 caps declared by the pipeline | provider_factory.cpp:488 declaredBudget = limits | test_provider_factory (runSetupRecordsTheEnforcedCaps :116); tier_gate; Passed | - | no |
| FR-013 tool hash covers name, description, schema | noteRunSetup tool hash | backlog.r8_084.ac01; tier_gate; Passed (tool_schema_hash case) | - | no |
| SC-001 100% runs carry every field | as FR-001 | backlog.r8_084.ac01; tier_gate; Passed; docs.audit_fields; tier_fast,tier_gate; Passed (guide lists kRunSetupFields) | - | no |
| SC-002 one case per contract field | as FR-004 | backlog.r8_084.ac01; tier_gate; Passed | - | no |
| SC-003 0 prompt/brief chars in setup | as FR-002 | backlog.r8_084.ac01; tier_gate; Passed | - | no |

## Gaps

None. Notes: tasks.md boxes unticked; the CLI usage message text is not checked (only its code and exit).
