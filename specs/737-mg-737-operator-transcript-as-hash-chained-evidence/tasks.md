# Tasks: Operator transcript as hash-chained evidence (MG-737)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/transcript-v1.md, quickstart.md
**Tests**: requested (named tests, test-first): governance.r6_operator_transcript_schema,
governance.r6_operator_transcript_chain, governance.r6_operator_transcript_redaction.

## Phase 1: Setup

- [X] T001 Create tests/r6/operator/transcript/transcript.cmake registering the three tests (cmake -P drivers, -DPYTHON -DREPO -DBIN -DWORK, PASS_REGULAR_EXPRESSION "<name>: OK", TIMEOUT 600, Qt PATH environment) under `if(Python3_FOUND AND TARGET midigenesis_studio_core AND TARGET midigenesis_ws)` and include it from tests/governance/CMakeLists.txt after the MG-729 block

## Phase 2: Foundational

- [X] T002 Write docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json: `$defs` header, child, rejected, verdict per data-model.md ("additionalProperties": false; every string with pattern, enum or const)

## Phase 3: User Story 1 - tamper evidence (P1)

**Independent test**: governance.r6_operator_transcript_chain

- [X] T003 [US1] Write tests/r6/operator/transcript/transcript_chain.cmake: record a session (op studio info, a failing step, snapshot), verify (verified, head equals chain-head.txt); planted cases delete first/middle/last, swap, edit without and with rehash, edit head, append forged record, non-canonical spacing, version 0 transcript; expected outcome and step for each; print "r6_operator_transcript_chain: OK (<n> tamper cases)"
- [X] T004 [US1] Implement the chain in scripts/experiments/studio.py: TRANSCRIPT_SCHEMA `/1`, `Session.append` adds prev_sha256 and sha256 and rewrites chain-head.txt; `op verify [--chain] [--schema]` per contracts/transcript-v1.md (fixed `op.chain.*` codes; version 0 handling)

## Phase 4: User Story 2 - provenance (P1)

**Independent test**: governance.r6_operator_transcript_schema

- [X] T005 [US2] Write tests/r6/operator/transcript/transcript_schema.cmake: session with info, snapshot --out (a file), a refused request; `op verify --schema` verified; header fields (operator_guide_sha256, skills, build source_commit/compiler/preset/binary_sha256_info); child env_sha256, files with the snapshot file, envelope_revision and envelope_content_hash; a rejected record with the code; a planted extra free-text field -> schema_invalid; every string property of the schema file has pattern, enum or const; print "r6_operator_transcript_schema: OK"
- [X] T006 [US2] Implement header provenance (guide hash, skills, build identity with preset lookup in CMakePresets.json), child fields (env_sha256, files snapshot diff, envelope revision/content hash, runner result hash), `rejected` records from main(), and the standard-library schema validator in scripts/experiments/studio.py

## Phase 5: User Story 3 - redaction (P2)

**Independent test**: governance.r6_operator_transcript_redaction

- [X] T007 [US3] Write tests/r6/operator/transcript/transcript_redaction.cmake: at least 6 secret shapes (sk-ant-, sk-, Bearer, AKIA, --api-key value, long mixed run) as studio options and op options, on a new and on an existing session: exit 5, error code op.validation.secret_like, no new child, a rejected record with arg_index only on the existing session, the value found in no file of the sessions folder; a 64-hex hash and long paths are accepted; print "r6_operator_transcript_redaction: OK (<n> shapes)"
- [X] T008 [US3] Implement the secret screen in scripts/experiments/studio.py main() before any verb runs (research.md R3 patterns; message names the position only)

## Phase 6: Polish

- [X] T009 Update docs/lab/engineering/rounds/round6/operator/op-cli.md (transcript v1 table, chain, chain-head.txt, verify flags and outcomes incl. schema_invalid, redaction, rejected records) and the studio.py docstring; keep governance.r6_operator_wrapper_table passing
- [X] T010 Run the MG-729 tests (governance.r6_operator_wrapper_table, governance.r6_operator_exit_codes, governance.r6_operator_wrapper_schema, cli.r6_operator_wrapper_smoke) and the three new tests; fix only schema-version assertions in MG-729 tests if any
- [X] T011 Save test logs to .autonomy/evidence/MG-737/ (chain-tamper.log, schema.log, redaction.log) and write evidence.md

## Dependencies

T001 -> T002 -> (T003 -> T004) -> (T005 -> T006) -> (T007 -> T008) -> T009 -> T010 -> T011. All Python changes are in
one file, so the story phases run in sequence; the three test files are independent of each other ([P] across stories
only for the .cmake files).

## Implementation strategy

MVP is US1 (chain + verify). US2 adds provenance fields (schema test), US3 the redaction screen.

## Phase 7: Convergence

- [ ] T012 Refuse the value of an option whose name ends in `key` (not only api-key, access-key, secret-key) in scripts/experiments/studio.py and add a `--key` shape to tests/r6/operator/transcript/transcript_redaction.cmake per FR-007 (contradicts)
