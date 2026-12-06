# Implementation Plan: Operator transcript as hash-chained evidence

**Branch**: `feat/mg-701-amend1206` (group branch) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/737-mg-737-operator-transcript-as-hash-chained-evidence/spec.md`

## Summary

Raise the MG-729 operator wrapper transcript (`python -I scripts/experiments/studio.py op ...`, the `op.py` of the
R6-184 prompt) from `mg.r6.operator.transcript/0` to `/1`:

1. **Chain**: `Session.append` gives every record `prev_sha256` (the previous record's `sha256`; 64 zeros for the
   header) and `sha256` = sha256 of the record's canonical JSON without the `sha256` field, and rewrites
   `<session>/chain-head.txt` (the last `sha256`) after every append.
2. **Provenance**: the header gains `operator_guide_sha256` (operator-contract.md), `skills` (sha256 of each
   `.claude/skills/r6-*/SKILL.md`, sorted, empty now) and per program `build` fields `source_commit`, `build_type`,
   `compiler`, `preset` (configure preset whose binaryDir contains the binary folder, else null) and
   `binary_sha256_info`; child records gain `env_sha256`, `files` (files new or changed below the child's working
   folder: relative path, sha256, bytes), `envelope_revision`, `envelope_content_hash` and `runner_result_sha256`.
3. **Rejected requests**: an `OpError` raised while a session exists appends `{"kind":"rejected","verb","code"}`
   (plus `arg_index` for secret-like arguments).
4. **Redaction**: before parsing, every argument is screened by fixed secret patterns; a match exits 5 with
   `op.validation.secret_like` and records nothing but the code and the argument position.
5. **Verification**: `op verify [--chain] [--schema]` checks canonical form, structure, schema
   (docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json, validated by a small standard-library
   JSON Schema subset validator), record hashes, links and the head; outcomes `verified`, `chain_broken`,
   `schema_invalid` with the first failing record and a fixed reason code. Version 0 transcripts keep the MG-729 check
   without flags and are `chain_broken` (`op.chain.unchained`) with `--chain`.
6. **Tests** (`cmake -P`, tests/r6/operator/transcript/, registered by transcript.cmake included from
   tests/governance/CMakeLists.txt, registered only when Python 3 and the `midigenesis_studio_core` and `midigenesis_ws`
   targets exist, like the MG-729 tests): `governance.r6_operator_transcript_schema`, `_chain`, `_redaction`.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments, owner rule 2026-12-05); CMake script
tests
**Primary Dependencies**: none new; the built studio hosts `midigenesis_ws` / `midigenesis_studio_core` as child
processes only
**Storage**: out/r6-operator/<session>/transcript.jsonl and chain-head.txt (gitignored out/); the schema file committed
**Testing**: three governance CTests (cmake -P drivers on scratch sessions under the build tree), MG-729 tests unchanged
**Target Platform**: Windows x64 (the wrapper is portable)
**Project Type**: experiment pipeline tooling
**Performance Goals**: hashing adds well under 1 s per step for the fixture sessions
**Constraints**: offline, 0 USD, no model text, no product source change, no new Python file
**Scale/Scope**: sessions of tens to a few hundred records

## Constitution Check

- I Native Windows toolchain: no toolchain change. PASS
- II Local-first, offline, deterministic core: offline only; mg_core untouched and Qt-free. PASS
- III Safe optional integrations: no provider contact, consent or budget path touched. PASS
- V Test-first: the three named tests are written before the wrapper changes (tasks order). PASS
- VI Honest claims: the chain is documented as integrity evidence, not a signature (Q3). PASS
- VII Provenance, privacy: no credentials, prompts or model text recorded; home paths anchored as before. PASS
- CLAUDE.md: Python only in scripts/experiments and in the existing studio.py; tests via CMake. PASS

Post-design re-check: same result; no violations, Complexity Tracking empty.

## Project Structure

### Documentation (this feature)

```text
specs/737-mg-737-operator-transcript-as-hash-chained-evidence/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/transcript-v1.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
scripts/experiments/studio.py                                   # chain, provenance, redaction, verify, schema check
docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json   # deliverable
docs/lab/engineering/rounds/round6/operator/op-cli.md           # transcript section v1, outcomes, redaction
tests/r6/operator/transcript/transcript.cmake                   # registration (included by tests/governance)
tests/r6/operator/transcript/transcript_schema.cmake
tests/r6/operator/transcript/transcript_chain.cmake
tests/r6/operator/transcript/transcript_redaction.cmake
tests/governance/CMakeLists.txt                                 # one include line
.autonomy/evidence/MG-737/                                      # chain-tamper test log
```

**Structure Decision**: everything lives in the existing wrapper file and the operator test folder; the tests reuse
tests/r6/operator/wrapper/op_common.cmake.

## Complexity Tracking

None.
