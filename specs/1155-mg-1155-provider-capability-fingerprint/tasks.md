# Tasks: MG-1155 provider capability fingerprint

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/capability-fingerprint.md, quickstart.md
**Tests**: `ai.capability_fingerprint` is written first; its refusal cases must fail (spy counts 1) before the pre-send
check exists.
**Start condition**: start label X06; predecessor MG-1031 (scanner). Spy: MG-1078's when present, else a counting
stand-in (removed at the recording gate). Builds through the build token, tests through the test pool, `-j 8`
below-normal; mocks only, no key read, 0 USD; stop only processes you started.

## Phase 1: Setup

- [X] T001 Create tests/ai/capability/ with capability.cmake (included from tests/CMakeLists.txt) registering
  `ai.capability_fingerprint` as an mg_core_tests subcommand `capability_fingerprint_check` (PASS_REGULAR_EXPRESSION
  `capability_fingerprint: OK`, TIMEOUT 120) and a fixtures/ folder of mock metadata JSON files

## Phase 2: Foundational

- [X] T002 Add include/midigenesis/ai/capability_fingerprint.h and src/ai/provider/capability_fingerprint.cpp:
  `CapabilityFacts` with exactly the FR-001 version-1 facts (`provider`, `provider_kind`, `model_id`, `context_tokens`,
  `model_max_output_tokens`, `tool_use`, `structured_output`, `reasoning`, `effort_levels` sorted, `streaming`,
  `system_prompt`, `remote`, `tool_schemas` sorted `{name, schema_sha256}`; "each value is the known value or the string
  `unknown`"), built from `ModelMetadata`/`DerivedParameters`/`ProviderCapabilities` and the offered tool set; add to the
  mg_core sources (no Qt)
- [X] T003 Implement canonical JSON (keys sorted bytewise, no whitespace, UTF-8) and
  `capabilityFingerprint()` -> `mg.capfp/1:<64 lowercase hex>` in src/ai/provider/capability_fingerprint.cpp

## Phase 3: User Story 1 - one fingerprint per provider and model (P1) MVP

**Independent test**: equal facts give byte-equal fingerprints; each single-fact change gives a different one.

- [X] T004 [P] [US1] Fixtures in tests/ai/capability/fixtures/: `base.json` and one variant per fact (13 files) plus a
  reordered-keys and extra-whitespace copy of `base.json`
- [X] T005 [US1] In tests/ai/capability/capability_fingerprint_check.cpp: equal facts twice -> equal; each variant ->
  different; reordered copy -> equal; print one line per case
- [X] T006 [US1] Add `capability_fingerprint` to `kAuditRecordFields` in include/midigenesis/ai/audit.h, write it in the
  audit writer (value `none` for the offline provider), add `capability_fingerprints` to the run `result.json` writer,
  and add the field to the "Recorded fields" list of docs/guides/privacy-security.md
  (the `result.json` part is T015: written, not yet compiled or run)
- [X] T007 [US1] Update the historical audit fixtures that change (tests/ai/audit/export.golden.jsonl and any other the
  `docs.audit_fields`/`core.provider_ops` runs name) and list each old and new sha256 in
  specs/1155-mg-1155-provider-capability-fingerprint/evidence/fixture-versions.md (FR-010)

## Phase 4: User Story 2 - unsupported settings refused before send (P1)

**Independent test**: tools on a no-tool model, `max_tokens` above the limit and an unknown structured-output fact are
refused with the named code and spy 0.

- [X] T008 [US2] Refusal cases in capability_fingerprint_check.cpp with the spy (MG-1078's or the stand-in): tools on
  `tool_use=false` -> `capability.unsupported tools`; `max_tokens` above `model_max_output_tokens` ->
  `capability.unsupported max_tokens`; structured output with `structured_output=unknown` -> `capability.unknown
  structured_output`; effort `xhigh` on a model whose `effort_levels` lack it -> `capability.unsupported effort`; an
  unasked unknown fact -> no refusal; supported request -> 1 mock send. Confirm the refusal cases
  fail before T009
- [X] T009 [US2] Implement `checkRequestAgainstFacts()` and call it in the outer send layer in
  src/ai/provider/provider.cpp before transport for every route; the request is never altered and no other provider is
  tried; add the three codes (failure_kind `refused`) to the diagnostic registry
- [X] T010 [US2] Run-level change: keep the first send's fingerprint per run; a later differing one refuses with
  `capability.changed` recording `fingerprint` and `previous_fingerprint`, stops the run's later sends, resends nothing;
  add a test case for it
- [X] T011 [US2] Scanner case: run the MG-1031 boundary scanner over every fixture's canonical bytes and require 0
  findings (FR-005, SC-004)

## Phase 5: User Story 3 - study census not replaced (P3)

**Independent test**: GEN census fixture bytes equal with and without the feature.

- [X] T012 [US3] If MG-1145 is on the base, run its census fixture before and after this change and compare bytes;
  otherwise write "pending: MG-1145 not on base" in
  specs/1155-mg-1155-provider-capability-fingerprint/evidence/gen-census.md (FR-011)

## Phase 6: Polish

- [X] T013 Run targeted tests: `^ai\.capability_fingerprint$`, `^(docs\.audit_fields|core\.provider_ops)$`,
  `^(governance|docs)\.`, the ai, cli and mcp suites; save logs in the evidence folder
- [ ] T014 At the recording gate: switch to MG-1078's spy, delete the stand-in, run T012 if MG-1145 has landed, rerun Reworded by amendments/001.md (ruling 557): run T012 and rerun T013 with the test's own spy.
  T013
  (open, run deferred to the final test run; not swapped, see "Note on T014")

## Dependencies

T001 -> T002-T003 -> US1 (T004-T007) -> US2 (T008-T011) -> US3 (T012) -> Polish. T008 before T009 (fail first).

## Parallel examples

T004 (fixtures) beside T002-T003; T006 and T008 touch different files once T003 is done.

## Implementation strategy

MVP is US1 (the fingerprint in records). US2 adds the safety value (refusal before send); US3 is a guard.

## Phase 7: Convergence

- [X] T015 Add `capability_fingerprints` (one per provider and model used) to the run `result.json` records written by tests/tools/real_validation.cpp, coordinated with the slot-1/slot-2 edits of that file (their branches merge first); the audit document already carries the list per FR-003 (partial)
  (written, not yet compiled or run: `stampRecords` adds the list from the session audit of every chain the command
  built; covered by `fsa_route` mockRoute. Run deferred to the final test run)

### Note on T014

MG-1078's spy counts inside the real-run tool (`tests/tools/real_validation.cpp`), which links Qt and counts only chains
that tool builds. `ai.capability_fingerprint` is a Qt-free `mg_core_tests` program that puts `RecordingProvider` directly
on a counting adapter. Reading MG-1078's counters there would need Qt in that program and would always give 0, also when
a refusal fails to stop the request, so the swap would weaken the test. Proposed instead: keep the counting adapter as
this test's own spy and reword T014, spec Assumptions and plan Testing; a lead decision. MG-1145 has landed, so the
T012 comparison (census digests with and without this feature) is part of the deferred run.
