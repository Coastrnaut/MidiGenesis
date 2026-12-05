# Tasks: Audit telemetry fields and audit export (MG-677, R6-043)

**Input**: Design documents from `specs/677-mg-677-audit-telemetry-fields-and-audit-export/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/studio-audit-export.md
**Tests**: required (test-first). Named tests: `core.r6_audit_fields` (US1 and the core export), `cli.r6_audit_export`
(US2). Existing suites named as prefixes (`core.provider_ops`, `docs.audit_fields`, `core.r6_studio`, `cli.r6_studio`)
only stay green.

## Phase 1: Setup

- [X] T001 Configure the slot (`cmake --preset windows-msvc`) and confirm `ctest --preset windows-msvc-release -N -R "^(core\.r6_audit_fields|cli\.r6_audit_export)"` lists 0 tests before the feature (baseline) in build/windows-msvc

## Phase 2: Foundational

- [X] T002 Register both named tests (sources may be stubs that fail) in tests/core/CMakeLists.txt (`core.r6_audit_fields`, program `r6_audit_fields_check`, links mg_core, PASS_REGULAR_EXPRESSION "r6_audit_fields_check: OK") and tests/cli/CMakeLists.txt (`cli.r6_audit_export`, program `r6_audit_export_check`, links mg_core, args `$<TARGET_FILE:midigenesis_studio_core>`, the golden path and a work folder, PASS_REGULAR_EXPRESSION "r6_audit_export_check: OK")

## Phase 3: User Story 1 - Local-model telemetry on every audit record (P1)

**Goal**: four always-written record fields (`provider_class`, `runtime`, `weight_format`, `quantisation`).
**Independent test**: `core.r6_audit_fields`.

- [X] T003 [US1] Write tests/r6/audit/r6_audit_fields_check.cpp first (fails to compile or fails before T004-T006): US1-1 mock records carry `provider_class` `mock` and the three telemetry fields `not_applicable` beside every format 2 field (latency_ms, stop_reason_raw, usage.cache_creation, usage.cache_read); US1-2 a test-only offline local double (kind local-compatible, isMock false, no I/O) with declaration `llama.cpp`/`gguf`/`Q4_K_M` gives exactly those values and class `local`; US1-3 undeclared local gives `unknown`; US1-4 an audit JSON without the fields reads with `unknown` and a derived class, version stays 2; US1-5 a declared value with a key-like string and a home path is stored redacted; US1-6 replay, cloud (kind claude) and offline give `replay`, `cloud`, `offline` and `not_applicable` even with a declaration; auditToJson writes exactly kAuditRecordFields (plus optional fields); round trip auditFromJson(auditToJson(a)) keeps the four fields
- [X] T004 [US1] Add `LocalModelDeclaration`, `SessionAudit::localModel`, `kTelemetryUnknown`, `kTelemetryNotApplicable`, `providerClassFor`, the four `AuditRecord` fields and the four names in `kAuditRecordFields` in include/midigenesis/ai/audit.h (values: "never empty"; declared values "at most 64 characters" after redaction)
- [X] T005 [US1] Stamp, write and read the four fields in src/ai/audit.cpp (RecordingProvider::send, auditToJson, auditFromJson with defaults for older audits)
- [X] T006 [US1] List the four fields in the `kAuditRecordFields` row of docs/guides/privacy-security.md "Recorded fields" so `docs.audit_fields` stays green
- [X] T007 [US1] Build Release and run `core.r6_audit_fields`, `core.provider_ops`, `docs.audit_fields`; commit WIP

## Phase 4: User Story 2 - Content-free audit export with a per-configuration summary (P1)

**Goal**: `exportAudit` core function and `studio audit export <audit> --out F`.
**Independent test**: `cli.r6_audit_export` (plus the core export cases in `core.r6_audit_fields`).

- [X] T008 [US2] Extend tests/r6/audit/r6_audit_fields_check.cpp first with core export cases: call lines sorted by seq then summary lines sorted by configuration JSON; exact call and summary key sets (data-model.md); mock usd 0, unpriced cloud usd null, priced estimate; unknown latency null and excluded from millis_total; no planted transcript content, tool name, request id or hash in the JSON lines; two exports byte-identical; empty audit gives an empty string
- [X] T009 [US2] Write tests/r6/audit/r6_audit_export_check.cpp first: builds an audit in process from mock calls with planted transcript content (key-like string assembled at run time), fixes latencies, writes raw JSON and an `MGAUDIT1 plain <sha256>` file and a `MGAUDIT1 dpapi` stub in the work folder; runs midigenesis_studio_core: US2-1 exit 0, envelope result keys and outcome `exported`, file equals tests/r6/audit/export.golden.jsonl; US2-2 second run to another file byte-identical and identical envelope; US2-3 no planted string in file or envelope; US2-4 missing folder exit 3, nothing written; US2-5 no audit argument exit 2; US2-6 missing file 3, dpapi 3, not an audit 4, bad plain hash 4; US2-7 priced run via --params gives a number; US2-8 existing output exit 7 with bytes unchanged, --dry-run exit 0 writes nothing; plain-header file exports the same bytes as raw JSON
- [X] T010 [US2] Add `AuditExport` and `exportAudit(const SessionAudit&, const PriceTable&)` to include/midigenesis/ai/audit.h and src/ai/audit.cpp (allow-listed fields; every copied string redacted and capped at 64 characters)
- [X] T011 [US2] Add the trailing `bool songOptional = false;` to `CommandRow` and `void addAuditCommands(Registry&);` in src/cli/studio_core.h; in src/cli/studio_core.cpp let a song-optional row run on an empty in-memory workspace when neither `--project` nor `--input` is given, with `revision`/`content_hash` null
- [X] T012 [US2] Implement src/cli/studio_audit.cpp: `audit export` row (exit codes {0,1,2,3,4,7}), audit argument from `params.args[0]` or `params.audit`, raw/plain/dpapi reading with the error codes of contracts/studio-audit-export.md, optional `params.prices`, output via `Invocation::writeOutput` (format `jsonl`), result `{outcome, records, overflow, calls, summary, output}`, overflow warning; call `addAuditCommands` from src/cli/studio_commands.cpp
- [X] T013 [US2] Generate tests/r6/audit/export.golden.jsonl from the reviewed output of the check program (`--write-golden`), inspect it for content, commit it
- [X] T014 [US2] Add the `audit export` row and the no-song note to docs/cli/studio-cli.md
- [X] T015 [US2] Re-run `cmake --preset windows-msvc`, build Release, run both named tests and `core.r6_studio`, `cli.r6_studio`; commit WIP

## Phase 5: Polish & Cross-Cutting

- [ ] T016 Merge main (committed at once), rebuild Release, test-count check `ctest --preset windows-msvc-release -N -R "^(core\.r6_audit_fields|cli\.r6_audit_export)"` = Total Tests: 2
- [ ] T017 Run the named tests (`R6RX='^^(core\.r6_audit_fields^|cli\.r6_audit_export)'`) and the full Release ctest (`-j 8`, below normal, `--timeout 900`); core-release build/tests skipped (B6, gate covers)
- [ ] T018 Write evidence under .autonomy/evidence/MG-677/<stamp>/ (commands, exit codes, log sha256, revision, golden sha256; no user home paths)
- [ ] T019 Checklist count 0 (`grep -c "\- \[ \]" specs/677-mg-677-audit-telemetry-fields-and-audit-export/checklists/*.md`) and final P9 report

## Dependencies

- T001 -> T002 -> US1 (T003-T007) -> US2 (T008-T015) -> Polish (T016-T019).
- US2 uses the US1 record fields in its call lines, so US1 comes first.
- [P]: none marked; the test and source files of each story depend on each other in order (test first).

## Parallel example

- T006 (docs) could run beside T005 (code) on disjoint files, but both are small; executed in order.

## Implementation strategy

MVP = US1 (fields recorded); then US2 (export). Each phase ends with its tests green and a WIP commit.

## Phase 6: Convergence

- [X] T020 Add an overflowed-audit case (overflow > 0) to tests/r6/audit/r6_audit_export_check.cpp: result.overflow equals the count and the envelope carries the overflow warning, per Spec Edge Cases (partial)
