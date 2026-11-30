# Streaming Requirements Quality Checklist: MG-175 Streaming and cancellation

**Purpose**: Reviewer-owned unit tests for the MG-175 requirements (fragmented streams, timeouts, cancellation, no partial score commit, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete. Generated unchecked (autonomous run; depth Standard; audience: lead reviewer at gate).

## Requirement Completeness

- [x] CHK001 - Is every documented event type and delta type assigned an explicit handling (use, ignore, fail)? [Completeness, Spec §FR-002, research.md]
- [x] CHK002 - Are all line-ending forms and the split-across-chunks cases named in the requirements? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK003 - Are all stream failure codes listed with their triggers? [Completeness, Spec §FR-008]
- [x] CHK004 - Is the persisted streaming setting (default, key, UI control) fully specified? [Completeness, Spec §FR-006, Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "no partial score commit" defined precisely (which outcomes may change the score, and how they are labelled)? [Clarity, Spec US3, §FR-007]
- [x] CHK006 - Are idle and overall timeouts both quantified and their interaction explained? [Clarity, Clarifications]
- [x] CHK007 - Is "promptly" for cancellation quantified? [Clarity, Spec §SC-002]
- [x] CHK008 - Is the preview (partial text) explicitly excluded from results and logs? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK009 - Is cumulative usage handling consistent with the documented statement and with non-streamed usage reporting? [Consistency, Spec §FR-002]
- [x] CHK010 - Are refusal and truncation outcomes consistent between streamed and non-streamed responses (MG-168/173)? [Consistency, Edge Cases]
- [x] CHK011 - Is the "no fallback after cancel" rule consistent with MG-167's offline-fallback rule for other failures? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK012 - Are fragmentation criteria stated as a count of variants with an identical-result oracle? [Measurability, Spec §SC-001]
- [x] CHK013 - Is the score comparison oracle (byte-identical serialisation) independent of the code under test? [Measurability, Spec §SC-003]
- [x] CHK014 - Are timing criteria given with margins suitable for loaded CI machines? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are early close, error events, HTTP errors before streaming and bytes after message_stop all covered? [Coverage, Edge Cases]
- [x] CHK016 - Are protocol violations (ordering, indices, name/type mismatch, non-JSON, open blocks) covered? [Coverage, Edge Cases]
- [x] CHK017 - Is resume/continuation of interrupted streams explicitly deferred with a reason? [Coverage, Assumptions]

## Non-Functional (Security, Offline, Resources)

- [x] CHK018 - Are bounds for lines, events, text, tool input and total stream size specified? [Resources, data-model.md]
- [x] CHK019 - Is it required that streaming uses the single guarded transport and the same policy, consent and credential checks? [Security, plan.md]
- [x] CHK020 - Is streaming kept off by default so offline/explicit-opt-in behaviour is unchanged? [Offline, Clarifications]

## Dependencies, Evidence and Regression

- [x] CHK021 - Is non-streaming behaviour declared unchanged with the historical suites in the gate? [Regression, Spec §SC-004]
- [x] CHK022 - Are the official streaming facts recorded with URL and access date? [Traceability, research.md]
- [x] CHK023 - Is it stated that real streaming against the provider is MG-181 (owner-blocked) and mocks prove protocol only? [Assumption, Spec Assumptions]

## Notes

- Items are evaluated by the lead reviewer; `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the offline default with no built-in model id (a test scans src/ and include/), secure migration that never leaves key-like values in settings, the workspace-id pattern guarding header injection, schema-subset refusal before any provider call, unknown-tool refusal running no handler of that turn, and streaming off by default with no partial score commit; all tests use 127.0.0.1 mocks and fake keys, real provider validation stays MG-181.
