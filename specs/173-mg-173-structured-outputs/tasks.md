# Tasks: MG-173 Structured outputs

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/structured-api.md, quickstart.md
**Tests**: required (constitution §V): tests written and seen failing before `structured.h` exists.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-173/` for the red-phase log and gate evidence

## Phase 2: Foundational tests (red first)

- [X] T002 [P] Write `tests/unit/test_structured.cpp` (core code only, scripted providers, no network): (a) schema validator table of >= 15 verdicts with expected paths: types incl. type lists, integer vs number, enum, const, required, `additionalProperties: false`, items, minItems/maxItems, minimum/maximum, minLength/maxLength, anyOf, local `$ref`, recursive `$ref` refused, depth bound (FR-001, SC-002); (b) enum case normalisation: single case-insensitive match normalised, ambiguous rejected (Edge Cases); (c) provider subset: plan schema accepted with 8 optional / 0 union params; refused: `additionalProperties: true`, missing `additionalProperties`, `oneOf`, `not`, external `$ref`, `minimum`, `minLength`, 25 optional params, 17 union params (FR-002, SC-003) and a constrained request with such a schema makes 0 provider calls; (d) bounded parse: prose-wrapped object accepted unconstrained, rejected constrained; > 256 KiB, depth > 32 rejected; empty reply -> `structured.no_json` (FR-004); (e) ACCEPTANCE: five schema-valid semantic faults (tempo 999, engine `no_such_engine`, bars 0, instrument `kazoo-9000`, 17 tracks) each pass `validateJsonSchema(planOutputSchema())` and fail `requestPlanStructured` with `structured.semantic`, no plan, calls == 2 (FR-005, SC-001, SC-005); (f) invalid-then-valid -> success, attempts 2, repair turn appended (assistant excerpt <= 2000 chars, final user turn) (FR-006); (g) refusal, max_tokens, model_context_window_exceeded, pause_turn, offline provider failure -> 1 call, no repair (FR-007, SC-004); (h) constrained provider receives `outputSchema`; unconstrained receives the schema in the system text and no `outputSchema` (FR-003); (i) `planWithStructuredFallback` falls back to the offline planner with a note naming the failure and never calls a second provider (FR-010); (j) result reports attempts, constrained flag, failures, last response (FR-009)
- [X] T003 [P] Write `tests/qt/test_structured_claude.cpp`: Claude adapter against a 127.0.0.1 `MockHttpServer` (fake key, local-only mode, consent opt-in): request body has `output_config.format.type == "json_schema"` and the plan schema; mock reply with a semantically invalid plan twice -> `structured.semantic`, 2 requests; valid plan -> accepted (SC-006)
- [X] T004 Build Debug and record the failing output to `.autonomy/evidence/MG-173/red-phase-build.log`

## Phase 3: User Story 1 - Only truly valid plans are used (P1) MVP

- [X] T005 [US1] Create `include/midigenesis/ai/structured.h` and `src/ai/structured.cpp` (core): `SchemaViolation`, `SchemaLimits` ("maxDepth = 32", "maxNodes = 100000", "maxRefDepth = 16"), `validateJsonSchema`, `normaliseEnumCase` (FR-001)
- [X] T006 [US1] `StructuredOptions` ("maxAttempts = 2" clamped 1..4, "maxReplyBytes = 256 * 1024", "maxDepth = 32", "repairExcerptChars = 2000"), `parseStructuredReply`, `requestStructured` with semantic validator and bounded repair (FR-003..FR-006, FR-009)
- [X] T007 [US1] `planOutputSchema()` (required title, genre enum of preset ids, tempo, key{tonic enum 0..11, scale}, sections[{label, bars, energy}], tracks[{role enum, engine}]; optional meter, mood, themes, provenance, type, harmony, instrument, notes) and `requestPlanStructured` using `planFromJson` as the semantic validator (FR-008)

## Phase 4: User Story 2 - Unconstrained providers (P1)

- [X] T008 [US2] Unconstrained path in `requestStructured`: schema described in the system text, first JSON object extracted with the same bounds (FR-003, FR-004)

## Phase 5: User Story 3 - Refusal and truncation (P2)

- [X] T009 [US3] Stop-reason handling in `requestStructured`: refusal, `structured.truncated`, `structured.incomplete`, provider failures returned without repair (FR-007)

## Phase 6: User Story 4 - Provider schema subset (P2)

- [X] T010 [US4] `checkProviderSchema` (subset rules and limits "24 optional parameters", "16 union-typed parameters") and local refusal `structured.schema_unsupported` before sending (FR-002)

## Phase 7: Integration

- [X] T011 `planWithStructuredFallback` in `src/ai/structured.cpp`; `MainWindow::composeWithProvider` (`src/gui/mainwindow.cpp`) uses it for Claude (FR-010)

## Phase 8: Polish

- [X] T012 Flip T02 "Strict structured outputs from the provider" in `docs/security/threat-register.json` to implemented citing `test_structured` / `test_structured_claude` slots; regenerate `docs/security/threat-model.md`; `python scripts/threat_check.py` clean
- [X] T013 Docs: structured-output paragraph in `docs/security.md`
- [X] T014 Run `test_structured`, `test_structured_claude`, `test_ai`, `test_provider_contract`, `test_claude_messages`, `test_provider_panel`, `test_studio` until green
- [X] T015 Commit `feat(mg-173): ...`; native gates (Debug, Release, core) on the clean tree; record evidence

## Dependencies

T001 -> T002, T003 -> T004 (red) -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014 -> T015.

## Parallel example

T002 (core tests) and T003 (Qt wire test) are separate files.

## Implementation Strategy

MVP = US1 (semantic validation after schema validation). US2-US4 harden the path; integration wires the studio.

## Phase 9: Convergence

- [X] T016 Reject replies that are not valid UTF-8 in `parseStructuredReply` (`src/ai/structured.cpp`, code `structured.parse`/`structured.no_json`) and add `test_structured::hostileRepliesAreRejected` covering duplicate keys, invalid UTF-8 and out-of-range numbers per Spec Edge Cases (partial)

## Phase 10: Amendment 2026-11-30 (engine catalogue, from the MG-128 real run)

- [X] T017 `planEngineCatalog(prompt)` and `planSystemPrompt(prompt)` in `src/ai/ai.cpp`: allowed engine ids per role (bounded, deterministic, registry members only) listed in the plan prompt
- [X] T018 `planOutputSchema(prompt)` constrains `tracks[].engine` with an enum of the catalogue union; provider subset check unchanged (8 optional, 0 unions)
- [X] T019 Repair hint: `requestStructured(..., RepairHint)` and `engineRepairHint` name the rejected id and the valid ids for its role; `requestPlan` uses the same hint
- [X] T020 Tests: `test_structured` (catalogue validity/determinism, schema enum within the subset, invented id repaired in one turn for constrained and unconstrained providers, always-invalid falls back offline, bounded hint) and `test_hybrid_run` (127.0.0.1 mock: repair succeeds; always-invalid falls back)
