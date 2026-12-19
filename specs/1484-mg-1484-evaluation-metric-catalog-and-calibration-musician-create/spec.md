# Feature Specification: Re-analyse a saved song and keep both results

**Feature Branch**: `feat/g015-evaluation`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-1484 (ledger AC-1): "Re-analysing a saved song under a newer analyser version keeps the old and the new
results side by side, each with its analyser version, and does not regenerate any note." Test
`ws.analysis.reanalyse_keeps_both` [fail: the old result is overwritten, or the song is regenerated]. Source CAP-0155
(artifact: metric catalog and calibration); actor: musician. The ledger's AC-2 is a research item and is not part of
this feature.

## Clarifications

### Session 2026-12-19

Autonomous run: each answer is a documented, reversible lead default.

- Q: Where are analysis records kept? → A: In a folder the caller names (for a project directory, its `analysis/` folder); one sub-folder per revision id, one JSON file per analyser version.
- Q: How is a version turned into a file name? → A: The file name is the lower-case hex SHA-256 of the version text plus `.json`; the version text itself is stored in the record, so any allowed version text is safe on every platform.
- Q: What counts as an "identical" result when storing again? → A: The same canonical JSON text of the result document (keys sorted, as the core JSON writer prints them) and the same score hash.
- Q: Which revision is re-analysed when a branch is named rather than a revision? → A: Only revision ids are accepted here; callers resolve a branch to its head revision first.
- Q: Is the default analyser's version the build's engine version? → A: Yes: `midigenesis <version>` (the workspace's engine identity), with the core metric analysis as its result.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Re-analyse without losing the old reading (Priority: P1)

A musician saved a song months ago and its analysis was stored with it. The analyser has since been updated. They
re-analyse the saved song: the new results are stored next to the old ones, each labelled with the analyser version that
produced it, so they can compare the readings. The song itself — every note, the revision history — stays exactly as it
was.

**Why this priority**: an analyser update must never silently replace an earlier judgement or touch the music.

**Independent Test**: save a song revision, store an analysis under version v1, re-analyse under v2, then list the results
and read the workspace history and score.

**Acceptance Scenarios**:

1. **Given** a saved revision with a v1 result, **When** it is re-analysed with v2, **Then** listing the revision's
   results returns both, v1 and v2, each with its analyser version, the revision id and the score hash it was computed on,
   and the v1 result is byte-identical to before.
2. **Given** the re-analysis, **When** the workspace is read, **Then** the branch head, the number of revisions and the
   revision's score are unchanged (no revision was committed; no note was regenerated).
3. **Given** a v2 result already stored, **When** re-analysed with v2 again and the same result, **Then** nothing changes
   and the call reports that the result was already present.
4. **Given** a v2 result already stored, **When** a different result is offered under the same version, **Then** it is
   refused with `ws.analysis.conflict` and the stored result is kept.

---

### User Story 2 - Results are tied to the music they read (Priority: P2)

Each stored result names the score hash of the revision it read, so a result is never shown against different music.

**Acceptance Scenarios**:

1. **Given** a stored result file whose score hash no longer matches the revision's score, **When** results are listed,
   **Then** that result is reported as stale (`ws.analysis.stale`) and not as current.
2. **Given** a damaged result file (not valid JSON or wrong schema), **When** listed, **Then** it is reported as damaged
   (`ws.analysis.damaged`) and never returned as a result.

### Edge Cases

- An unknown revision id: refused with the service's existing not-found error; nothing is written.
- An analyser version that is empty, longer than 64 bytes, or has characters other than letters, digits, `.`, `-`, `_`,
  `+` or space: refused with `ws.analysis.bad_version`.
- The analyser fails: nothing is written; the error is returned.
- A failed write leaves no partial result file (written to a temporary name, then renamed).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The workspace MUST keep analysis results per saved revision and per analyser version, append-only: storing a
  new version never changes or removes another version's result.
- **FR-002**: Re-analysing MUST read the saved revision's score, run the given analyser, and store its result with the
  analyser version, revision id and score hash (record schema `mg.analysis_record/1`).
- **FR-003**: Re-analysing MUST NOT commit a revision, change a branch head or modify any note.
- **FR-004**: Storing an identical result again MUST be a no-op reported as already present; a different result under an
  existing version MUST be refused with `ws.analysis.conflict`.
- **FR-005**: Listing MUST return every result of a revision ordered by analyser version text, flag results whose score
  hash differs from the revision's as stale, and report damaged files without returning their content.
- **FR-006**: Version text MUST be validated (FR edge case rule, `ws.analysis.bad_version`).
- **FR-007**: The feature is in the Qt-free core, offline, and changes no metric, CHART rule or analyser output.
- **FR-008**: A record MUST hold only the revision id, score hash, analyser version and the analyser's result; never
  credentials, API keys, personal paths, prompts or transcripts.

### Key Entities

- **Analysis record**: revision id, score hash, analyser version, result document.
- **Analysis shelf**: the per-workspace folder of analysis records.

## Success Criteria *(mandatory)*

- **SC-001**: After re-analysis under v2, both v1 and v2 results are listed, and the v1 result is byte-identical to before.
- **SC-002**: The branch head token, revision count and score hash are identical before and after re-analysis.
- **SC-003**: A conflicting result under an existing version is refused every time, and the stored one is kept.

## Assumptions

- The shelf lives in a folder the caller names (the project directory's `analysis/` folder for a project directory); the
  SQLite workspace schema is not changed.
- The analyser is supplied by the caller with its version; a default analyser (the core metric analysis under the build's
  engine version) is provided.
- Studio, CLI and MCP surfaces are out of scope here.
