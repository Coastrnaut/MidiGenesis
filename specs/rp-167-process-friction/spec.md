# Feature Specification: RP-167 Process friction - where engineering time goes

**Feature Branch**: `research/paper` (research ledger feature RP-167; no new branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: "Find where engineering time goes, using the record: git log origin/main (Round 3-5 period), the engineering ledger read from git, .autonomy/checkpoints/*.md and the CLAUDE.md lessons. Quantify, with a commit or ledger reference for every count: attempts per feature; features that needed a second gate by cause; time from start to pass; features reopened; files that most often conflict in merges. Name the top 5 time sinks and write at least 5 process proposals with acceptance criteria and expected effect."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults.

- Q: How are the top 5 time sinks ranked? → A: By number of rework events (each event = one repeated gate record, re-pin, fix after merge, main-into-branch merge, revert or reopen, as defined under Key Entities); gate wall time is reported as context where gate manifests give it, but does not change the rank.
- Q: When several causes fit one multi-attempt feature, which one is primary? → A: The root cause, chosen in this precedence: (1) explicit ledger note or divergence text, (2) a commit naming the feature between its first and its last pass record, matched in the order usage-limit, merge conflict, golden moved, test failure, unticked checklists, stale evidence after spec edit; else "other". The other matching causes are listed as secondary.
- Q: Which commits count as engineering? → A: All commits on origin/main except those whose subject starts with docs(lab), docs(paper), paper, paper(lit), specs(research) or ledger(research); research commits are reported as one separate total.
- Q: What is a "fix after merge"? → A: A commit whose subject starts with fix(MG-X) or fix(mg-X) (any case) dated after the first merge commit whose subject names MG-X.
- Q: What are start and end times for start-to-pass? → A: Start = the earliest of `started_utc`, the committer time of the first ledger-history commit where the feature is not `pending`, and the first commit touching its `specs/NNN-mg-XXX-*` directory, among those that precede the first pass (a `started_utc` written at a later reopen is not the original start); end = committer time of the first ledger-history commit where the feature is `pass` (or `updated_utc` if earlier history is missing). Each row states its start source.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Engineering lead sees the top time sinks with evidence (Priority: P1)

The engineering lead reads `docs/lab/eng-support/process-friction.md` and finds the five largest sources of rework, each with a count and the commit hashes or ledger IDs behind it.

**Why this priority**: the lead can only change process if the record shows where time goes.

**Independent Test**: every count in the report is followed by at least one commit hash (7+ hex) or MG ID, and re-running the helper script on the same origin/main revision reproduces every count.

**Acceptance Scenarios**:

1. **Given** the report, **When** the lead reads the "Top 5 time sinks" section, **Then** it lists exactly five sinks ranked by count of rework events, each with a count and references.
2. **Given** the pinned origin/main revision, **When** `python -I docs/lab/eng-support/tools/rp167_mine.py --rev <rev>` is run, **Then** the JSON it writes contains the same counts as the report tables.

---

### User Story 2 - Engineering lead adopts process proposals (Priority: P1)

The lead reads at least five proposals, each naming the sink it targets, its acceptance criteria (checkable from git or the ledger) and the expected effect expressed in the same unit as the sink count.

**Independent Test**: each proposal has the fields Targets, Change, Acceptance criteria, Expected effect, and the expected effect cites a baseline count from the report.

**Acceptance Scenarios**:

1. **Given** a proposal, **When** read, **Then** its acceptance criteria can be verified by a command or a ledger query, not by opinion.

---

### User Story 3 - Second-gate causes are classified (Priority: P2)

The lead sees how many features needed a second gate, split by cause: stale evidence after a spec edit, unticked checklists, test failure, golden moved, merge conflict, usage-limit interruption, other.

**Independent Test**: the per-feature classification table lists each multi-attempt feature with its cause and the commit or ledger note that justifies it; the cause totals add up to the number of multi-attempt features.

### Edge Cases

- `started_utc` is null for almost all features and, where set, may be a later restart stamp: start time is the earliest qualifying source (Clarifications), and the report states which source each duration uses.
- The git history visible on origin/main starts 2026-11-30, so Round 1-2 attempts recorded in the ledger pre-date the commit record; such features are counted for attempts but excluded from duration and cause analysis, and the report says so.
- Research commits (docs(lab), docs(paper), specs(research)) share origin/main; they are excluded from engineering counts by subject prefix and listed as a separate line.
- A feature can be re-gated by a batch-wide re-record (all features of a batch re-recorded together); such a batch is counted once as an event and its member features are listed.
- Merge conflicts are not stored in history: they are replayed with an offline three-way merge of the two parents; a merge whose replay is clean is counted as clean even if the author resolved something by hand.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The study MUST use only local data: git objects of origin/main at a pinned revision, the ledger as stored in those objects, the checkpoint files and CLAUDE.md. No network, no provider calls, and no credential or key files (for example claude-api.txt, openalex_key) are opened.
- **FR-002**: The report MUST give the attempts distribution over all ledger features and list every feature with attempts >= 2 that falls in Rounds 3-5 (MG-302..MG-643).
- **FR-003**: The report MUST classify each Round 3-5 feature with attempts >= 2 or a reopen into exactly one primary cause from: stale evidence after spec edit, unticked checklists, test failure, golden moved, merge conflict, usage-limit interruption, other; with the justifying reference.
- **FR-004**: The report MUST give time from start to pass per feature where derivable (start and end as defined in Clarifications), with median and 90th percentile, stating the timestamp source per row.
- **FR-005**: The report MUST count features reopened (state went from pass to any other state in the ledger history) with the ledger commit of each reopen.
- **FR-006**: The report MUST rank files by the number of merge commits whose replayed merge conflicts on them, top 10 at least, with example merge hashes.
- **FR-007**: The report MUST count rework commit classes over the period: merge commits, "merge: main into"/"Merge branch 'main'" commits, re-pin commits, re-gate commits, reverts, and fix(MG-X) commits landing after the merge of MG-X.
- **FR-008**: The report MUST name the top 5 time sinks, each with a count and references, ranked by number of rework events (Clarifications).
- **FR-009**: The report MUST contain at least 5 process proposals, each with Targets, Change, Acceptance criteria and Expected effect.
- **FR-010**: Every count in the report MUST carry at least one commit hash or ledger ID reference.
- **FR-011**: Helper scripts MUST live under `docs/lab/eng-support/tools/rp167_*.py`, run with `python -I`, be deterministic for a given revision, and write their machine-readable output next to the report.
- **FR-012**: The study MUST NOT change product code, tests, CMake, presets, scripts/, the ledger or .specify/feature.json, and MUST NOT create MG IDs.

### Key Entities

- **Ledger snapshot**: the ledger at one commit (feature id, state, attempts, source_revision, updated_utc, notes, divergence).
- **Rework event**: a commit or ledger transition that repeats work already done once (second gate, re-pin, fix after merge, main-into-branch merge, conflicted merge, checklist-review spec fix commit, CI fix commit, re-gate or re-record commit, revert, reopen).
- **Conflict record**: merge commit hash plus the files its replay reports as conflicting.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of numeric claims in the report carry a commit or ledger reference (checked by the helper's self-check).
- **SC-002**: The cause totals equal the number of classified features (no feature unclassified, none counted twice).
- **SC-003**: Re-running the miner on the pinned revision reproduces all counts exactly.
- **SC-004**: At least 5 proposals, each with all four fields and a baseline count to measure against.

## Assumptions

- The Round 3-5 period is the commit history reachable from origin/main (2026-11-30 to 2026-12-03, about 1924 commits).
- The ledger history on origin/main (commits touching `.autonomy/ledger.json`) is the state history; there is no separate state-history field.
- Gate wall time is owned by RP-166; this study counts gate events only and cites no gate durations as its own finding.
- The lead commits the outputs; this feature does not commit.
- Usage-limit interruptions are recorded only in CLAUDE.md lessons and commit messages; counts from those are lower bounds.
