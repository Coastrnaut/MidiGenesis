# Feature Specification: Operator transcript as hash-chained evidence

**Feature Branch**: `feat/mg-701-amend1206` (group branch; feature MG-737, R6-184)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-737 (R6-184), preamble S1. Operator transcript as hash-chained evidence. Each operator-run result carries a tamper-evident record of exactly which commands produced it (C20-R4) and links revisions to their hashes (C19-R1), without storing model text. Basis: Schneier and Kelsey 1999, doi:10.1145/317087.317089 (hash-chained audit logs); Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285. Acceptance: transcripts validate against the schema; deleting, reordering or editing any record breaks verification at that record; a planted secret-like string in an argument is rejected by the wrapper before recording (redaction, not access control), and the transcript contains no free-text field beyond the fixed diagnostic codes. Failure that must be detectable: a tampered transcript verifies, or a transcript stores model or chat text."

Theme T30 (Claude Code sessions as experiment operators); informs paper reasons C20-R4 and C19-R1
(docs/lab/paper inventory; moves no claim reason). Predecessors: MG-729 (R6-182, the operator wrapper
`python -I scripts/experiments/studio.py op ...` and its version 0 transcript), R6-070 (studio script transcripts),
R6-249/R6-250 (MG-651/MG-652 process tooling).

## Clarifications

### Session 2026-12-06

- Q: Why does the transcript store no model text? → A: Evidence must not depend on what the agent said; commands, exit codes and hashes suffice for replay, and leaving text out avoids storing personal or prompt content.
- Q: How do studio script transcripts (R6-070) relate to the operator transcript? → A: Studio script transcripts are embedded by hash as an output file of the step that ran `studio run`; the operator transcript does not duplicate their lines.
- Q: Is the transcript signed? → A: Hash chain only; a signature would need a key, which the operator must not hold.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Verify that a recorded operator session was not altered (Priority: P1)

The lead (or a paper reader re-checking evidence) receives an operator session folder from an experiment run and wants
to know, without re-running anything, whether its transcript is exactly what the operator wrapper wrote: no record
deleted, inserted, reordered or edited.

**Why this priority**: tamper evidence is the whole point of the feature (C20-R4); without it a transcript is only a
log anyone could have written.

**Independent Test**: record a session on fixtures with the wrapper, run `op verify --chain` (verdict `verified`), then
apply each planted tamper case (delete, swap, edit a field, edit the chain head, truncate, append a forged record) to a
copy and run the verifier again.

**Acceptance Scenarios**:

1. **Given** an untouched transcript written by the wrapper, **When** the operator runs `op verify --chain`,
   **Then** the result outcome is `verified` with the record count and the chain head, and the exit code is 0.
2. **Given** a transcript with record *k* deleted, **When** it is verified, **Then** the outcome is `chain_broken` and
   the reported record is *k* (the first record whose link no longer matches).
3. **Given** a transcript with records *k* and *k+1* swapped, **When** it is verified, **Then** the outcome is
   `chain_broken` at record *k*.
4. **Given** a transcript with one field of record *k* edited (and that record's own hash left alone or recomputed),
   **When** it is verified, **Then** the outcome is `chain_broken` at record *k* or *k+1* respectively, never `verified`.
5. **Given** a transcript whose last record was removed or whose final chain head was edited, **When** it is verified,
   **Then** the outcome is `chain_broken` naming the head.

---

### User Story 2 - Know exactly which commands produced a result (Priority: P1)

An experiment runner or agent scripting the studio CLI through the wrapper wants every result to carry a record of the
build that ran, the plan it followed, every child command with its exit code and output hashes, every output file
with its hash, and the studio revision and content hash each studio step returned, so the result can be replayed and
linked to the revisions it changed (C19-R1).

**Why this priority**: the chain only helps if the records it protects contain the provenance a replay needs.

**Independent Test**: record a session on fixtures (a studio step that writes a file and returns an envelope with a
revision and content hash, plus a refused request) and check the transcript against the schema file.

**Acceptance Scenarios**:

1. **Given** a new session, **When** its header is written, **Then** it names the session id, the operator-guide
   hash, the plan hash (or null), the hashes of the operator skill files in use (an empty list when none exist), the
   wrapper version and the build identity (source commit, preset, compiler full version; binary sha256 as
   information only).
2. **Given** a studio step, **When** it ends, **Then** its record holds the command template id, argv (anchored),
   an environment digest, the exit code, stdout and stderr sha256 and byte counts, every output file below the
   scratch folder with its relative path and sha256, and the envelope `revision` and `content_hash` when the
   output is a studio envelope.
3. **Given** a runner step, **When** it ends, **Then** its record also holds the sha256 of the runner result file.
4. **Given** a request the wrapper refuses (unknown command, schema-invalid parameter), **When** it is refused,
   **Then** a `rejected` record with its fixed diagnostic code is appended and nothing is started.
5. **Given** any transcript, **When** it is validated against
   docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json, **Then** every record matches its kind.

---

### User Story 3 - No secrets and no model text in the evidence (Priority: P2)

The lead wants evidence that can be committed or shared: no credential, prompt, chat or model text is ever written
into a transcript.

**Why this priority**: a transcript is shared evidence; storing text the agent wrote would make the evidence depend on
the agent's words and could leak personal or prompt content.

**Independent Test**: call the wrapper with a planted secret-like argument (for example an `sk-ant-...` key shape or a
`--api-key` value) and check that it refuses before any child starts and before anything is recorded; scan every
transcript for free-text fields.

**Acceptance Scenarios**:

1. **Given** an argument that looks like a credential, **When** the wrapper is called, **Then** it exits with the
   validation code and diagnostic `op.validation.secret_like`, no child starts, and the transcript neither contains the
   value nor gains a record holding it (a `rejected` record names only the code and the argument position).
2. **Given** any transcript, **When** its fields are inspected, **Then** no field holds free text: every string is a
   hash, an anchored path or argv element, an id, a fixed diagnostic code, an enum value or a version string defined
   by the schema.

---

### Edge Cases

- A version 0 transcript written by MG-729 (no chain): `op verify --chain` reports `chain_broken` at record 1 with
  reason `op.chain.unchained` (also with `--schema`); `op verify` without flags keeps its MG-729 structure check.
- An empty transcript file or a header-only transcript: verify reports `chain_broken` (empty) or `verified` (one
  record whose head equals its own hash).
- A child that times out: exit is null; the record is still chained.
- Output files that change while the wrapper hashes them are not possible: hashing happens after the child ended.
- Large output folders: hashed file by file in sorted relative-path order; no file content is stored.
- A secret-like string inside a file the studio reads is not inspected (redaction covers argv only; not access
  control).
- Text that cannot be decided: a value that only resembles a key (long base64 run) is refused as well; false
  refusals are acceptable, false accepts are not.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The wrapper MUST write transcripts in schema `mg.r6.operator.transcript/1`, one canonical JSON object
  per line (sorted keys, no spaces), kinds `header`, `child`, `rejected`, `verdict` and a final chain head kept current.
- **FR-002**: Every record MUST carry `prev_sha256` (the sha256 of the previous record's canonical line; 64 zeros for
  the header) and `sha256` of its own canonical form without the `sha256` field; the transcript's chain head (the last
  record's `sha256`) MUST be written to `chain-head.txt` beside the transcript after every append. The canonical form is JSON with sorted
  keys, separators `,` and `:` and UTF-8 bytes.
- **FR-003**: The header MUST hold: session id, operator-guide sha256
  (docs/lab/engineering/rounds/round6/operator/operator-contract.md), plan sha256 or null, sha256 of each operator skill
  file in use (`.claude/skills/r6-*/SKILL.md`, empty list when none), wrapper version, and the build identity per
  program: source commit, preset, compiler full version, and binary sha256 marked informational.
- **FR-004**: Each child record MUST hold: template id, anchored argv, anchored cwd, environment digest `env_sha256` (sha256 of
  the canonical JSON object of the variables the wrapper sets or changes for the child, values anchored as argv are), exit code (null on timeout), stdout and
  stderr sha256 and bytes, the files written below the child's scratch folder (relative path, sha256, bytes), the
  studio envelope `revision` and `content_hash` when stdout is a studio envelope (else null), and the runner result
  sha256 for runner steps (else null).
- **FR-005**: A request the wrapper refuses after a session exists MUST append a `rejected` record with the verb, the
  fixed diagnostic code and nothing else from the request (the argument position for secret-like arguments); a refusal
  before the session exists records nothing.
- **FR-006**: `op verify --chain` MUST recompute every record hash and link, compare the last hash with the chain head
  file, and report `verified` (records, head), `chain_broken` with the first failing record number and a fixed
  reason code (`op.chain.*`), or `schema_invalid` with the record number and an `op.schema.*` code; `op verify` without `--chain` MUST also check the chain on version 1 transcripts.
- **FR-007**: Before recording or starting anything, the wrapper MUST reject an argument (op option or studio option)
  that looks like a credential (fixed patterns: `sk-ant-` prefix, `sk-` followed by 20+ key characters, `Bearer `
  tokens, `AKIA` followed by 16 upper-case letters or digits, any value of an option whose name ends in `api-key`,
  `key`, `token`, `password` or `secret`, and runs of 40 or more `[A-Za-z0-9+=_-]` characters holding upper-case,
  lower-case and digits that are not 40- or 64-digit hex) with exit code 5 (validation) and diagnostic
  `op.validation.secret_like`, naming only the argument position.
- **FR-008**: No transcript field MAY hold model output, prompts, chat text, credentials or error messages (Q1: commands, exit codes and hashes suffice for replay); messages
  stay on stderr only; the schema MUST declare every string field as a hash, anchored path, id, enum, diagnostic code
  or version pattern.
- **FR-009**: The schema file docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json (JSON Schema
  2020-12 subset) MUST describe all record kinds; a standard-library validator in the wrapper MUST check transcripts
  against it (`op verify --schema`).
- **FR-010**: Studio script transcripts (R6-070) written by a `studio run` step MUST appear only as an output file
  hash of that step; their lines are not copied (Q2).
- **FR-011**: The MG-729 behaviour (verbs, exit codes, replay, plan) MUST stay the same apart from the version bump of
  the transcript schema; the MG-729 tests MUST keep passing, updated only where they assert the schema version.
- **FR-012**: The feature MUST be offline (zero outbound connections, 0 USD, no provider contact, so no resend and no
  provider switch can arise; Q4), standard library only, run with
  `python -I`, and touch no product source; tests are registered from tests/r6/operator/transcript/.
- **FR-013**: The documentation (op-cli.md transcript section) MUST describe version 1 fields, the chain and the
  redaction rule.
- **FR-014**: The chain-tamper test output MUST be kept as evidence in .autonomy/evidence/MG-737/chain-tamper.log,
  with the schema and redaction test logs beside it.

### Key Entities

- **Transcript**: ordered records of one operator session; version 1 is hash-chained.
- **Header record**: session identity and provenance (guide, plan, skills, wrapper, build).
- **Child record**: one started process with its hashes, files and studio revision link.
- **Rejected record**: one refused request, diagnostic code only.
- **Verdict record**: the outcome of a verb.
- **Chain head**: the last record's hash, stored beside the transcript for tail-truncation detection.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted tamper cases (at least: delete first/middle/last record, swap two records, edit one
  field with and without recomputing that record's hash, edit the head, append a forged record, version 0 transcript)
  are reported as `chain_broken` at the expected record; 0 tampered transcripts verify.
- **SC-002**: Every transcript produced by the test sessions validates against the schema file (0 schema errors) and
  an untouched transcript verifies.
- **SC-003**: 100% of the planted secret-like arguments (at least 6 shapes) are refused with exit 5 and
  `op.validation.secret_like`; the planted value occurs 0 times in any file of the session folder; no child started.
- **SC-004**: The three named tests `governance.r6_operator_transcript_schema`,
  `governance.r6_operator_transcript_chain` and `governance.r6_operator_transcript_redaction` pass, and the MG-729
  operator tests still pass.

## Assumptions

- The wrapper file stays scripts/experiments/studio.py (the prompt's `op.py` is the MG-729 `op` verb set of that
  file); verification uses the same canonical JSON function as writing.
- The chain is integrity evidence against accidental or casual edits; an attacker who rewrites the whole file and the
  head can forge it (hash chain only, no signing: a signature would need a key the operator must not hold, Q3); the head can be copied into the result manifest or a commit for stronger anchoring.
- Build identity fields come from the binaries' `--version --json` output (sourceCommit, preset, compiler); missing
  fields are recorded as null.
- r6-* skill files do not exist yet in this repository; the list is empty until a later feature adds them.
