# Feature Specification: Plan, render and export statuses of a song are recorded separately (MG-3352)

**Feature Branch**: `feat/spec-ahead-9` (spec ahead; no implementation on this branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-3352, full-review group DRAFT-08b (owner decision 297, group R7-G098): "Per-stage completion
statuses" (CX008-0169, CX007-0226, CX015-0385; drafts-002.md).

## Background: what exists on main

- `studio song create` runs the song flow brief, plan, review, generate, approve on a draft branch `song-<sha12>` and
  keeps a flow record there (the last step reached, the attempts, a refused plan). At generate it compiles the reviewed
  plan into the song and commits it (the render), then, when asked with `--out` or `--out-dir`, writes `song.mid`
  (the export).
- When the export write fails, the command returns an error, but the flow record still only says "generate reached":
  nothing says that the song was saved and the export failed. When the compiled song has no notes, the command still
  ends with exit 0. `studio song status` shows the step but no status per stage, and offers nothing when a valid plan
  sits behind a failed render.

## Which source ask each criterion stands for

| AC | Source ask | What it adds | Covered by |
|----|-----------|--------------|------------|
| AC-1 | CX008-0169 | Exit 0 without MIDI is not success. | US1 |
| AC-2 | CX007-0226 | A valid plan behind a failed render is offered for offline realisation. | US2 |
| AC-3 | CX015-0385 (11.7.69 case 08) | Draft saved then export fails: reopen shows the saved draft and export failed. | US3 |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song without notes is not reported as a success (Priority: P1)

**Independent Test**: a reviewed plan that compiles to a song with no notes (every part empty). The flow's render
status is `failed` with the reason "the song has no notes", the export status is `not_reached`, and the command exits
5 (validation), not 0. Planted fault "status success": a record that says render `done` fails the test.

**Acceptance Scenarios**:

1. **Given** a plan that compiles to a song with no notes, **When** `studio song create --until generate --out F` runs,
   **Then** render is `failed` with its reason, no file F is written, export is `not_reached`, and the exit code is 5.

---

### User Story 2 - A valid plan behind a failed render is offered (Priority: P1)

**Independent Test**: plan stage done (the plan was accepted), render failed (no notes, or the compile refused it).
`studio song status` shows plan `done`, render `failed`, and a `recover` block: the stored plan's hash and the command
that writes it out and realises it offline.

**Acceptance Scenarios**:

1. **Given** plan done and render failed, **When** `studio song status --brief B` runs, **Then** it shows `recover`
   with the plan hash, the plan's file name to write with `--plan-out`, and the command line
   `studio song create --brief B --resume --until generate --plan-out FILE` (offline; no provider is contacted).
2. **Given** the planted fault "plan not offered", **When** the test runs, **Then** it fails.

---

### User Story 3 - A failed export after a saved draft is shown after reopen (Priority: P1)

**Independent Test**: render done (draft revision with content hash H), then the export write of `song.mid` fails on a
planted write error (the target is a folder that cannot be written). After reopening, `studio song status` shows render
`done` with hash H and export `failed` with the write error code; the draft branch head is H.

**Acceptance Scenarios**:

1. **Given** a planted write error at export, **When** create runs, **Then** it exits with the write error's code,
   the flow record holds render `done` (hash H) and export `failed` (code, message), and the draft revision H is kept.
2. **Given** that workspace reopened, **When** `studio song status` runs, **Then** it shows the same statuses and H.
3. **Given** the planted faults "song marked failed with the draft hidden" and "export marked done", **When** the test
   runs, **Then** each fails it.

### Edge Cases

- No `--out` or `--out-dir`: export is `not_requested`; the run's exit code is as today.
- A run that stopped before generate (`--until plan` or `review`): render and export are `not_reached`.
- The plan was refused after its repair turn (MG-2870): plan is `failed` with the refusal code; render and export
  `not_reached`; nothing is offered.
- A later successful run of the same flow (resume): each stage's status is replaced by the newest result; the
  previous statuses are not kept.
- `--plan-out` write fails: it is part of export; export is `failed` with that file named.
- The flow record written by older builds (no `stages`): status shows `stages` absent and says "recorded before
  stage statuses"; nothing is inferred.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The flow record MUST hold `stages` with `plan`, `render` and `export`, each with `status` (`done`,
  `failed`, `not_reached` or `not_requested`), and for `failed` a `code` and a `message`; render `done` also holds the
  revision id and content hash.
- **FR-002**: Render MUST be `done` only when the committed song has at least one note; a song without notes is
  render `failed` ("the song has no notes", code `studio.song.no_notes`), nothing is exported, and the command exits 5.
- **FR-003**: Export MUST be `done` only when every requested file was written; a write failure sets `failed` with the
  error's code and message, keeps the draft revision, and the command exits with that error's code as today.
- **FR-004**: Each stage's status MUST be stored in the flow record before the command reports it (the record is
  saved before the export write starts and again after it).
- **FR-005**: `studio song status` MUST show `stages` and, when plan is `done` and render `failed`, a `recover` block
  {`plan_sha256`, `command`} naming an offline command that writes the stored plan and realises it; no provider is
  contacted by it.
- **FR-006**: The JSON output of `studio song create` MUST include `stages`; its output schema in the command catalog
  changes, and that golden (tests/resources/generated/reference/cli/command-catalog.md) is regenerated in the same
  change.
- **FR-007**: Exported MIDI bytes MUST NOT change for songs that export today.

### Key Entities

- **Stage status**: stage, status, code, message, revision and hash (render done).
- **Recover offer**: plan hash, command.

## Success Criteria *(mandatory)*

- **SC-001**: The no-notes fixture: render failed, exit 5, no file; the fault "status success" fails.
- **SC-002**: Plan done and render failed: status shows `recover`; the fault "plan not offered" fails.
- **SC-003**: The export-write fixture: after reopen render done with H, export failed; both planted faults fail.
- **SC-004**: Existing `studio song create` tests and exported MIDI bytes are unchanged apart from the added `stages`.

## Assumptions

- Offline only: the tests use `--provider offline` or the stored plan; no provider is called.
- Limit stops of provider calls are MG-3357; this feature does not change them.
- The studio window's view of these statuses is a later split (studio window slot).
