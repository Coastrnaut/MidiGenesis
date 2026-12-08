# Feature Specification: Operator transcript, the hash-chained transcript.jsonl (MG-957)

**Feature Branch**: `feat/mg-956-959-orchestration-3`

**Created**: 2026-12-08

**Status**: Draft

**Input**: Round 7 plan entry MG-957 (docs/lab/engineering/rounds/round7/round7-plan.md, group OC): the evidence tool's
operator (MG-956) writes the hash-chained transcript.jsonl as studio.py does; `transcript verify` (MG-908) reads it.
Acceptance is research's docs/lab/paper/v2/equivalence-checklist.md section 5, row O4, inputs 5.1, rule 5.3.

## Clarifications

### Session 2026-12-08

- Q: Does the evidence tool write its own wrapper version into the header, or studio.py's string? → A: studio.py's string unchanged ("mg.r6.operator/0 (MG-729, transcript/1 MG-737, replay MG-740, dirty MG-888, clock MG-892)"), so transcripts written by either tool are byte-identical and verify alike; the path map declares no code-identity field for MG-957. A later format change is a new transcript version and a new MG id.
- Q: How are the "dev sessions" of the acceptance obtained, given that no operator session is committed? → A: The test records them itself on development inputs (the reference_plan MGL fixture, the studio host built in the tree, the MG-666 planted runner root entry E93), once per tool, with `--clock 2026-01-01T00:00:00Z --seed 7`; the tamper copies are made from those sessions.
- Q: In what order are scratch files listed when several were placed at once (inputs.jsonl, scratch-state.json)? → A: As studio.py: inputs.jsonl lines follow Python's sorted path order (part by part; case-insensitive on Windows); scratch-state.json and the child `files` list are written with sorted keys / sorted posix strings.
- Q: Which line numbers do the tamper verdicts name? → A: The MG-908 verifier's: the first line whose record fails (seq, canonical form, own hash, previous link, schema), or the last line for a chain-head mismatch; old and new must name the same line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Record a session that is byte-identical to the old operator's (Priority: P1)

The experiment operator records a session through `mg_evidence op` (plan, run, studio, and refused requests). The
session folder holds the same files as a studio.py session: transcript.jsonl (one canonical record per line, each with
the previous record's sha256 and its own), chain-head.txt (the last sha256), session.json (local paths, never part of
the chain), and the local sidecars a replay needs: blobs/<sha256> (each child's stdout and output files),
inputs.jsonl (scratch files the operator placed between children), scratch-state.json and rejected.jsonl (the
anchored arguments of a refused request that is not secret-like).

**Why this priority**: the transcript is the provenance of every recorded run; replay (MG-958), `transcript verify`
and the evidence bundle read it. A different byte changes the head hash and every later link.

**Independent Test**: synthetic sessions (studio info, snapshot writing an output file, a failing step, a refused
request, an operator-placed input; and an E93 plan and run on the planted runner root) are recorded once by studio.py
and once by the evidence tool with a pinned clock and seed, each in its own session folder of the same name; the
transcript, chain head, plan, catalog, inputs list, scratch state, rejected sidecar and blob names compare
byte-identical.

**Acceptance Scenarios**:

1. **Given** the same synthetic studio requests with `--clock` and `--seed` pinned, **When** they are recorded by both
   tools, **Then** transcript.jsonl and chain-head.txt are byte-identical.
2. **Given** an operator who places a file in the scratch folder between two children, **When** the next child starts,
   **Then** inputs.jsonl lists it with the number of children before it and its bytes are kept, in both tools alike.
3. **Given** a refused request on an existing session, **When** it is refused, **Then** both tools append the same
   `rejected` record and, unless it was secret-like, the same rejected.jsonl line.

---

### User Story 2 - Verify a recorded session with the same verdict (Priority: P1)

The operator or the evidence pipeline checks a session with `mg_evidence op verify --session NAME [--chain]
[--schema]` (and `mg_evidence transcript verify`). The verdict (verified with record count and head, chain_broken with
the line and reason, schema_invalid with the line, reason and field) equals studio.py's on the session and on its
tampered copies.

**Why this priority**: row O4: a tampered transcript must be rejected with the same class and line number.

**Independent Test**: on each dev session recorded by the test, a copy with one flipped byte, one reordered pair of
lines, one dropped line and one appended line is verified by both tools; the verdicts are equal.

**Acceptance Scenarios**:

1. **Given** an untouched dev session, **When** it is verified, **Then** both tools say verified with the same record
   count and head hash.
2. **Given** a copy with one flipped byte, a reordered line, a dropped line or an appended line, **When** it is
   verified, **Then** both tools give the same outcome, reason and line.

### Edge Cases

- A secret-like request: the `rejected` record keeps only verb, code and position; nothing goes to rejected.jsonl.
- A request refused before a session name is known, or with an invalid name: nothing is recorded.
- A session that does not exist: a refusal is not recorded (no folder is created).
- A child that times out: its record has exit null and empty stdout and stderr (the declared difference of MG-956's
  clarifications: studio.py kept partial bytes).
- A transcript with no chain fields (version 0): verified with the version 0 structure check, as studio.py.
- chain-head.txt missing or different: chain_broken at the last line (`op.chain.head`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each record MUST be written as studio.py's canonical form (sorted keys, separators "," and ":", ASCII
  escapes) with `seq` (1-based), `prev_sha256` (64 zeros for the header) and `sha256` (the sha256 of the record's
  canonical form without `sha256`), one LF-terminated line per record, appended; chain-head.txt MUST hold the last
  sha256 with no line end.
- **FR-002**: The header MUST carry kind, schema mg.r6.operator.transcript/1, session, wrapper_version (studio.py's
  string unchanged), entry, plan_sha256, build (per program: version_sha256, source_commit, source_dirty, build_type,
  compiler, preset, binary_sha256_info), operator_guide_sha256 and skills (path and sha256 of each
  .claude/skills/r6-*/SKILL.md), followed by the children already run for it.
- **FR-003**: A child record MUST carry kind, verb, template, argv (anchored), cwd, exit, stdout_sha256, stdout_bytes,
  stderr_sha256, stderr_bytes, env_sha256, files (path, sha256, bytes of each scratch file that is new or whose size
  or modification time changed while the child ran, sorted by path), runner_result_sha256, envelope_revision and envelope_content_hash, as studio.py computes them.
- **FR-004**: Verdict records (verb, outcome, step) and rejected records (verb, code, arg_index) MUST be written where
  studio.py writes them.
- **FR-005**: session.json (indented, sorted), catalog.json, plan.json, blobs/<sha256>, inputs.jsonl,
  scratch-state.json and rejected.jsonl MUST be written byte for byte as studio.py writes them, including the
  platform line end of the files studio.py writes in text mode (session.json, catalog.json, scratch-state.json: CRLF
  for each line end on Windows); the others are binary (LF).
- **FR-006**: `mg_evidence op verify [--chain] [--schema]` MUST give studio.py op verify's verdict, through the MG-908
  verifier.
- **FR-007**: No model text, credential or home-directory path MUST be written to any session file.
- **FR-008**: Equivalence MUST be shown only on allowed inputs (checklist 5.1): synthetic and dev sessions recorded by
  the test against the studio host built in the tree, the planted runner root, and planted copies; never registered
  mode, the holdout, its backup or the sealed briefs. The comparison MUST be mechanical (byte compare of the session
  files and the verdicts), and only fields declared as code identity in the path map may differ (none for MG-957).
- **FR-009**: The verdict test MUST print its OK line only on a passing outcome and include a planted failing case.

### Key Entities

- **Record**: kind (header, child, rejected, verdict), seq, prev_sha256, sha256 and the kind's fields.
- **Session folder**: transcript.jsonl, chain-head.txt, session.json, plan.json, catalog.json, blobs/, inputs.jsonl,
  scratch-state.json, rejected.jsonl, scratch/.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the synthetic sessions give byte-identical transcript.jsonl and chain-head.txt in both tools.
- **SC-002**: On every dev session the verified flag and the head hash are equal in both tools.
- **SC-003**: The four tamper cases (flipped byte, reordered line, dropped line, appended line) give the same outcome,
  reason and line number in both tools on every dev session.
- **SC-004**: `ctest -R "^(evidence\.r7_op_transcript)$"` passes.

## Assumptions

- The wrapper version string stays studio.py's, so transcripts can be byte-identical; the path map declares no
  code-identity field for MG-957.
- Dev sessions are recorded by the test itself on development inputs (there are no committed dev transcripts).
- Depends on MG-956 (the verbs that write records) and MG-908 (the verifier).
