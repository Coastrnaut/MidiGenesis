# Feature Specification: Operator agent-free replay with its normaliser, and op report (MG-958)

**Feature Branch**: `feat/mg-956-959-orchestration-3`

**Created**: 2026-12-08

**Status**: Draft

**Input**: Round 7 plan entry MG-958 (docs/lab/engineering/rounds/round7/round7-plan.md, group OC): port `op replay`
(agent-free replay with the normaliser and scripts/experiments/studio_volatile.json) and `op report` to the evidence
tool's operator. Acceptance is research's docs/lab/paper/v2/equivalence-checklist.md section 5, row O4, inputs 5.1,
rule 5.3.

## Clarifications

### Session 2026-12-08

- Q: How are the two tools' replays compared when each writes its own report? → A: Each tool replays its own copy of the same recorded session (copies made after recording, so chain head and inputs are equal) into the default fresh folder `<session>/replay-scratch`; the printed results and replay-report.json are compared byte for byte (anchored paths make them folder-independent), and so are the records each replay appends.
- Q: How does the normaliser match absolute paths: as regular expressions or as plain text? → A: As plain text compared case-insensitively (ASCII letters), for both the forward-slash and the backslash form of each anchor folder, longest folder first, exactly the matches studio.py's escaped `re.I` patterns make; after replacement, a string holding `{` has its backslashes turned into forward slashes.
- Q: Which planted divergence is used for "reported at the same step"? → A: A copy of a dev session whose kept blob for the snapshot's output file is rewritten (and a second copy whose recorded studio child names a non-offline provider): both tools must give replay_mismatch (field files, same path) and a refused step (`op.replay.provider_refused`) at the same record.
- Q: Are the replay's own child records (template `version` and re-run children, verb `replay`) also compared? → A: Yes: the session's transcript after the replay is compared byte for byte between the tools, which covers the appended version records, the replayed child records and the replay verdict.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Replay a recorded session without an agent (Priority: P1)

A reviewer (or the evidence pipeline) replays a recorded operator session with `mg_evidence op replay --session NAME
[--bin DIR] [--fresh DIR] [--cross-build]` (or the alias `replay <session>/transcript.jsonl`). The tool verifies the
chain first, checks that the replaying build matches the recorded one, rebuilds the scratch folder from the recorded
inputs, re-runs every recorded child once through its template (only offline, mock or replay providers), and compares
each step field by field after the frozen normaliser (volatile keys removed, absolute paths replaced by anchors,
presence-only files). It writes replay-report.json and returns replayed or replay_mismatch with the first mismatching
record.

**Why this priority**: the agent-free replay is the identity evidence of a recorded run (row O4: the same normalised
replay output).

**Independent Test**: each dev session recorded by the test (studio info, snapshot, failing step, refused request,
an operator-placed input; an E93 plan and run) is replayed by studio.py and by the evidence tool into separate fresh
folders; the replay reports are equal after the normaliser's own anchoring (the fresh folder is anchored as
`{scratch}`).

**Acceptance Scenarios**:

1. **Given** an untouched dev session, **When** it is replayed by both tools, **Then** both say replayed and the
   reports (steps, verdicts, volatile-only fields, inputs, rejections, counts, identity_evidence) are equal.
2. **Given** a session whose kept blob of one output file was changed (a planted divergence), **When** it is replayed,
   **Then** both tools say replay_mismatch at the same record, field and file.
3. **Given** a tampered transcript (flipped byte, reordered, dropped or appended line), **When** a replay is asked,
   **Then** both tools refuse with exit 7 `op.replay.unverified` and run nothing.
4. **Given** a recorded child whose argv no longer fits its template, or whose provider is not offline, mock or
   replay, **When** it is replayed, **Then** both tools mark that step refused with the same code.

---

### User Story 2 - Summarise a session (Priority: P2)

The operator prints `mg_evidence op report --session NAME`: the plan hash, the build identity, every child (seq, verb,
template, exit, stdout sha256), every verdict and the runner result (sha256 and outcome) when the session ran.

**Why this priority**: the runbooks and skills read this summary; it must keep its fields.

**Independent Test**: on each dev session the report document is equal through both tools.

**Acceptance Scenarios**:

1. **Given** a run session, **When** the report is printed by both tools, **Then** the documents are equal.

### Edge Cases

- `--fresh` naming a non-empty folder or a file: refused, exit 7 `op.replay.fresh_not_empty`.
- A replaying build that differs in source commit, preset, compiler or build type: refused, exit 7
  `op.replay.build_mismatch`, unless `--cross-build` (then identity_evidence is false).
- A recorded input whose bytes are no longer available: io exit 3 `op.io.input`.
- A rejected request: re-validated without starting a child; secret-like ones are withheld, older sessions without the
  sidecar report no_argv, refusals on session state report session_state.
- A `studio run --transcript T` step is also checked with `studio replay` on the kept transcript.
- Replay appends its version and child records and a replay verdict to the session (the chain keeps growing).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `op replay` MUST verify the chain (refusing anything but verified), check the build fields source_commit,
  preset, compiler and build_type per recorded program, rebuild the fresh scratch from inputs.jsonl (or, for an older
  session, from the scratch files no child wrote), and re-run each recorded child that is not a version or replay child,
  in recording order, placing each input before the child it preceded.
- **FR-002**: Each step MUST compare exit, stdout_sha256, envelope_revision, envelope_content_hash, files and
  runner_result_sha256; a stdout or result that differs only after the normaliser, and a file that differs only after
  the normaliser or is presence-only, MUST be listed as volatile-only, not a mismatch.
- **FR-003**: The normaliser MUST read scripts/experiments/studio_volatile.json (frozen mg.r6.volatile/1) and apply its
  json_keys at every depth and its path anchors (case-insensitive, both slash forms, longest first) before a content
  comparison.
- **FR-004**: The replay report (schema mg.r6.operator.replay/1, written to `<fresh>/replay-report.json`) and the
  printed result MUST equal studio.py's, as MUST the records appended to the session.
- **FR-005**: Rejected requests MUST be re-validated in-process (no child) and compared on their code.
- **FR-006**: `op report` MUST print the same fields as studio.py.
- **FR-007**: The replay MUST run only offline, mock or replay providers; any other provider is a refused step.
- **FR-008**: Equivalence MUST be shown only on allowed inputs (checklist 5.1): dev sessions recorded by the test and
  their planted copies; never registered mode, the holdout, its backup or the sealed briefs. The comparison MUST be
  mechanical; no field is declared as code identity for MG-958.
- **FR-009**: The verdict test MUST print its OK line only on a passing outcome and include a planted failing case.

### Key Entities

- **Replay report**: schema, session, chain_head, build {recorded, replaying, differs, cross_build}, volatile_version,
  fresh, inputs, steps [{seq, template, command, verdict, field, code, recorded, replayed, volatile_only,
  script_replay}], rejections, outcome, first_mismatch, counts, identity_evidence.
- **Volatile list**: record_fields, json_keys, presence_only_files, path_anchors.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On 100% of the dev sessions the replay outcome and report are equal through both tools.
- **SC-002**: The planted divergence is reported at the same record and field by both tools.
- **SC-003**: Every tampered copy is refused by both tools before any child starts.
- **SC-004**: `ctest -R "^(evidence\.r7_op_replay)$"` passes.

## Assumptions

- Depends on MG-957 (sessions written by the evidence tool) and MG-956 (template table, request checks).
- The volatile list is read, never edited (a change is a new version and a new MG id).
