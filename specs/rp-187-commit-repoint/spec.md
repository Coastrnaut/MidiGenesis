# Feature Specification: Re-point research commit citations after the 2026-12-05 history rewrite (RP-187)

**Feature Directory**: `specs/rp-187-commit-repoint`
**Created**: 2026-12-05
**Status**: Draft
**Input**: Research lead assignment (2026-12-05): engineering rewrote the repository history on 2026-12-05
(owner-directed); every commit got a new id while file content stayed identical. Engineering re-pointed its own files.
Research-owned files (docs/lab except docs/lab/engineering, and specs/rp-*) still cite the old ids. Re-point them
with the local old-to-new map that engineering keeps outside the repository; frozen text stays byte-identical with a
dated note; generated files change through their generator; the paper pin 6e97dd06 and Table A1 are re-pointed with a
dated reproducibility sentence.

## Context

A commit citation is a hexadecimal token of 7 to 40 characters, bounded by non-hexadecimal characters, that is a
prefix of exactly one old full commit id in the map. A pre-scan found 629 distinct old ids in 3,730 places in 440
research-owned files (the largest are the RP-167 process-friction data, the paper evidence register, the manuscript
and the review and fact-audit records under docs/lab/paper/). No token matched more than one old id and none matched a
new id.

Some research files are preregistrations or are pinned by a hash recorded elsewhere; changing a byte in them breaks a
freeze or an engineering governance check. These stay as they are and a dated note explains that their ids are
pre-rewrite ids.

## Clarifications

### Session 2026-12-05

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: Which round 6 generated text is re-pointed, given that the proposal and the preregistration are hash-pinned by
  engineering checks? → A: Only generator source text that renders exclusively into prompts.md and the research
  round6-plan.md. Text shared with ledger-proposal.json or experiments-r6.md stays as it is in the source and in every
  output (counted in the report as "derived from pinned text"), because a generator cannot render two ids for one
  string without carrying a map. Proved by regenerating: the two pinned outputs stay byte-identical.
- Q: An engineering-owned evidence snapshot (docs/lab/engineering/rounds/round6/evidence-release/citation-integrity.json)
  records the sha256 of 57 lit review files that will change; are those files pinned? → A: No. No check compares that
  snapshot with the current files (it records one run's inputs); the files are re-pointed and engineering is told the
  snapshot now describes the pre-RP-187 bytes, to re-run at its next evidence build.
- Q: What happens to the audit manifest's `_pin.register_sha256` (docs/lab/paper/archive/reread-audit/manifest.json)? → A: It stays:
  it records the register at the pin commit, whose content is unchanged; only `_pin.commit` and the matching pin in
  the audit records are re-pointed (all at once, so the reread-audit pin equality holds).
- Q: Where does the round 6 dated note go, given experiments-r6.md is pinned as a whole file? → A: In
  docs/lab/round6/experiments-path-map.md (non-generated, non-pinned, already the note on frozen entries), plus
  docs/lab/paper/v2/README.md for the paper-side frozen files.
- Q: Which manifests need re-hashing? → A: Every recorded current hash (raw or LF sha256, or git blob id) of a file
  that changes; the pre-scan found none in research-owned manifests (the only recorded current hashes of affected
  files belong to frozen files, which do not change), so FR-008 is verified by a repeat search after the change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader resolves every cited commit on the current history (Priority: P1)

A reader of a research document (paper, review record, audit, plan) copies a cited commit id and looks it up in the
current repository. It resolves to the commit with the content the citation describes.

**Why this priority**: After the rewrite the old ids no longer exist on the published history, so every citation in
research text is a dangling reference. This is the core value of the feature.

**Independent Test**: Re-run the scan after the change: no old id remains in research-owned files outside the listed
exempt files, and a sample of replaced tokens resolves with `git cat-file -t` to a commit.

**Acceptance Scenarios**:

1. **Given** a research-owned file that cites an old id of length n, **When** the feature is applied, **Then** the
   token is replaced by the first n characters of the mapped new id and nothing else in the file changes.
2. **Given** a hexadecimal token that is not a prefix of exactly one old id (for example a 64-character sha256 or a
   run number), **When** the feature is applied, **Then** the token is unchanged.
3. **Given** the scan after the change, **When** it runs over the scope, **Then** it reports zero old ids outside the
   exempt files and lists each exempt file with its count and reason.

### User Story 2 - Frozen and hash-pinned text stays verifiable (Priority: P1)

A reviewer checks that the preregistration and every other frozen artifact still hashes to its recorded value, and
finds a dated note saying why their commit ids are pre-rewrite ids.

**Why this priority**: Breaking a freeze would invalidate the preregistration claim of the paper and of Round 6.

**Independent Test**: The Round 6 validator reports 0 errors and 42/42 entry hashes; the decision-rules sha256 equals
the value recorded by RP-184; every other recorded hash of a research file still matches.

**Acceptance Scenarios**:

1. **Given** the exempt frozen files, **When** the feature is applied, **Then** each is byte-identical to its state
   before the feature.
2. **Given** docs/lab/paper/v2/README.md and the round 6 research folder, **When** a reader looks for an explanation,
   **Then** a dated note (2026-12-05) says that commit ids in frozen text are pre-rewrite ids, resolvable through
   engineering's map, and names the frozen files.

### User Story 3 - Generated and manifest-backed files stay consistent (Priority: P2)

A maintainer regenerates a generated research file or re-checks a manifest and gets the committed bytes back.

**Why this priority**: A hand edit of a generated file would be undone by the next regeneration; a stale manifest
hash would fail a check.

**Independent Test**: The round 6 generator run twice gives byte-identical output equal to the committed files; each
research self-check that reads changed data passes; every manifest entry naming a changed file matches its new hash.

**Acceptance Scenarios**:

1. **Given** the round 6 generator sources, **When** ids that render only into non-pinned outputs are re-pointed and
   the generator runs twice, **Then** both runs are byte-identical and the hash-pinned outputs are unchanged.
2. **Given** a manifest that records the hash of a changed file, **When** the feature is applied, **Then** the entry
   is re-hashed with the manifest's own hashing rule and a dated note.

### User Story 4 - The paper states its pin on the current history (Priority: P2)

A reader of the manuscript sees the pinned build and Table A1 commits under their new ids and one dated sentence that
explains the re-pointing.

**Independent Test**: The manuscript contains no old id; the pin is the new id at the same lengths (8 and 40); the
reproducibility statement carries the sentence.

**Acceptance Scenarios**:

1. **Given** the manuscript, **When** the feature is applied, **Then** `6e97dd06` and its 40-character form appear as
   the new id, every Table A1 id is re-pointed, and the reproducibility section says that commit ids were re-pointed
   after a history rewrite on 2026-12-05 with content unchanged.

### Edge Cases

- A token that is a prefix of two or more old ids (ambiguous): left unchanged and reported (the pre-scan found none).
- A token that is a prefix of both an old and a new id: left unchanged and reported (none found).
- Files that are not valid UTF-8: skipped and reported.
- Line endings (CRLF and LF) and a byte order mark are preserved byte for byte.
- Files owned by a parallel research feature (RP-185 scripts) or by the research lead (docs/lab/paper/ledger.json):
  left unchanged, ids listed in the report.
- A hash recorded in an engineering-owned file for a research file: the research file is treated as pinned if a
  governance check compares the hash, otherwise the stale snapshot is reported to engineering.
- Hashes recorded as historical snapshots (an audit pin of the register at a commit) keep their value; only the
  commit id is re-pointed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The scope is every tracked file under docs/lab/ except docs/lab/engineering/**, plus specs/rp-*/**.
- **FR-002**: A citation is a lowercase hexadecimal token of 7-40 characters bounded by non-hexadecimal characters
  that is a prefix of exactly one old full id and of no new id. Only citations are replaced.
- **FR-003**: Each citation is replaced by the mapped new id truncated to the cited token's length.
- **FR-004**: The map is read only from its location outside the repository. No committed file contains the map, an
  extract of it or any table of old-to-new pairs; committed records hold counts only.
- **FR-005**: Exempt and unchanged (byte-identical): preregistered or hash-pinned files (the Round 6 preregistration
  docs/lab/round6/experiments-r6.md, the Round 6 ledger proposal docs/lab/round6/ledger-proposal.json, the paper
  preregistration docs/lab/paper/preregistration.json, the X8 analysis plan docs/lab/paper/exp/x8-plan.md and the
  Paper v2 decision rules docs/lab/paper/v2/decision-rules.md); the research lead's docs/lab/paper/ledger.json; and the
  14 RP-185 scripts.
- **FR-006**: A dated note (2026-12-05) in docs/lab/paper/v2/README.md and in docs/lab/round6/experiments-path-map.md
  states that commit ids in the frozen files are pre-rewrite ids, resolvable through engineering's
  map. docs/lab/paper/v2/deviation-log.md is not used.
- **FR-007**: Generated round 6 files change only through the generator sources under docs/lab/round6/tools/ and only
  where the source text does not render into a hash-pinned output; the generator is run twice with byte-identical
  results (a source edit that changes a pinned output is reverted before commit and its id counted as derived from
  pinned text), and the round 6 validator gives 0 errors with all 42 entry hashes unchanged.
- **FR-008**: Every manifest entry that records the current hash of a changed file is re-hashed with that manifest's
  rule (raw or LF-normalised sha256) and a dated note.
- **FR-009**: Research self-checks that read changed data (the RP-167 report check) pass after the change.
- **FR-010**: The manuscript pin and Table A1 are re-pointed and one dated sentence in the reproducibility statement
  says commit ids were re-pointed after a history rewrite on 2026-12-05 with content unchanged.
- **FR-011**: The replacement runs as a throwaway helper in the gitignored out/rp187/ folder with `python -I`; no new
  tracked Python.
- **FR-012**: A final scan reports ids re-pointed, places, files changed and ids left with their reason.
- **FR-013**: Engineering is told, through the research lead, that research no longer needs the map once this feature
  is merged, and which engineering-owned snapshots now describe older bytes of research files.

### Key Entities

- **Citation**: token, file, offset, length, old full id, new full id.
- **Exempt file**: path, reason (frozen, pinned by an engineering check, lead-owned, parallel feature), count of ids.
- **Manifest entry**: manifest path, recorded file, hashing rule, old hash, new hash.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 old ids remain in scope outside the exempt files listed under FR-005 and the generator-derived text
  that renders from a pinned output (each counted and named in the report).
- **SC-002**: 100% of exempt frozen files are byte-identical; the Round 6 validator reports 0 errors and 42/42 entry
  hashes unchanged; the decision-rules sha256 equals `0167073dc26c1ef423de0ee4e58a86adcf638d8fa4daf4c8d3d44017880babcd`.
- **SC-003**: 0 committed files contain an old-to-new pair table or the map: after the change, no committed line of
  the feature's diff or of specs/rp-187-commit-repoint/ holds an old id together with its mapped new id, and status.md
  holds counts only.
- **SC-004**: The generator gives byte-identical output in two runs and equals the committed files.
- **SC-005**: Every replaced token is the same length as before (diff shows only same-length hex changes, plus the
  dated notes).
- **SC-006**: Spec Kit checklists end with 0 unticked items.

## Assumptions

- The map is complete for every commit that existed before the rewrite; content at a new id equals content at the
  mapped old id outside `.autonomy/evidence`, `.autonomy/checkpoints` and `.autonomy/logs` (removed from history by
  the rewrite and kept local only), so every statement about cited source, test, build or docs content stays true.
  Checked before the change: for the pin and 60 random map pairs, `git diff --name-only <old> <new>` lists only paths
  under those three folders. Citations of evidence files under those folders keep their path; the files are local
  only since 2026-12-05 (noted in the dated notes).
- Engineering's derived copies of the round 6 proposal (its plan, its ledger) kept the old ids on purpose; research
  keeps the proposal unchanged so the engineering governance comparison stays green.
- Snapshot records (a review citing a commit at a time, the RP-167 data mined at a revision) describe the same content
  under the new id, so re-pointing them does not change any claim.
- No provider budget, no native build and no network access is needed.
