# Feature Specification: Branch verbs on a stock song, named musical problems and line-by-line replay (MG-2663)

**Feature Branch**: `feat/g-workspace` (group branch; spec folder
`specs/2663-mg-2663-extends-mg-690-branch-promote-merge-restore-and-history-comm`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: Ledger MG-2663, a rule-8 addition to the passed MG-690 (source R8-390, R-IDEA-40510). AC-1: promote, merge
and restore match expected head hashes; a semantic conflict names the musical problem before the target is changed
(residual after MG-690). AC-2: immutable revision checks exist; stale refusal and complete service parity plus a recorded
named run pass on stock fixtures. AC-3: MG-690 covers the revision verbs; an end-to-end line-by-line recorded replay is a
separate contract.

## Background

MG-690 gave the studio command family its branch, promote, merge, restore and history verbs, and checked them against the
studio's own path on synthetic songs. MG-745 made a merge whose result has new musical clashes (parallel fifths, parallel
octaves, register collisions, a drop in chord fit) refuse unless the person accepts them, and reports each clash by kind,
rule, bar, beat and part names, but with no sentence a musician can read. MG-697 added script runs with a transcript and a
replay that re-runs a transcript. What is missing: fixed expected results for the verbs, a readable sentence for each
clash, the same checks on a real song shipped with MidiGenesis, and a replay of the verbs line by line.

## Clarifications

### Session 2026-12-20

Autonomous run; each answer is a reversible lead default.

- Q: Which reports get the new sentence? → A: The `semantic` list of a merge report (MG-745), the only place semantic
  conflicts are reported; promotion's harmonic-interference report (MG-1240) already has its own wording and is unchanged.
- Q: How is the beat written in the sentence? → A: As in the finding: "beat 1", "beat 2.5" (at most two decimals,
  trailing zeros dropped).
- Q: The stock song is MGL, so its import carries a plan; what about the merge rule for plans (MG-384: never merged)?
  → A: The rule is unchanged. The first manual edit of a branch detaches its plan, so merging or promoting such an edit
  into a target that still has its attached plan is refused with `ws.merge.conflicts` (`plan_not_merged`). The test
  project therefore has one manual edit on main before the branch, and the candidate starts from main's head.
- Q: How is the clash planted on the stock song without changing the shipped file? → A: The test edits a copy in the
  workspace (a branch edit that makes one part move in parallel fifths with another); `examples/morning_canon.mgl` is
  read only.
- Q: What wording is used for each kind? → A: "Parallel fifths between A and B", "Parallel octaves between A and B",
  "Register collision between A and B", "Chord fit of A falls by N%"; then " at bar X, beat Y.".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A refused merge says what is musically wrong (Priority: P1)

A musician merges a branch whose changes make the bass and keys move in parallel fifths. The merge is refused, nothing is
written, and every clash comes with one plain sentence such as "Parallel fifths between Bass and Keys at bar 3, beat 1."

**Why this priority**: The person must understand why the merge stopped before deciding to accept or rework it.

**Independent Test**: `core.r6_studio_branch_stock_semantic`.

**Acceptance Scenarios**:

1. **Given** a merge whose result has a new parallel fifth, **When** it is run without acceptance, **Then** it exits 7,
   every branch head and the version count are unchanged, and the report lists the clash with a `text` sentence naming the
   kind of problem, both parts by name, the bar and the beat.
2. **Given** the same merge with explicit acceptance, **When** it is run, **Then** one merge version is written and its
   report keeps the same sentences.

---

### User Story 2 - The verbs give fixed, expected results (Priority: P1)

Promote, merge and restore on a fixed project give exactly the expected versions, so any change to their result is seen.

**Independent Test**: `core.r6_studio_branch_stock_hashes`.

**Acceptance Scenarios**:

1. **Given** the fixed project built from the stock song, **When** promote, merge and restore run in a fixed order,
   **Then** each new head has the recorded envelope hash and score hash.
2. **Given** a second identical copy, **When** the studio's own path does the same steps, **Then** it gives the same hashes
   (parity).

---

### User Story 3 - Stale bases are refused on a real song (Priority: P2)

On the stock song, a verb given an out-of-date base revision is refused with exit 7 and changes nothing.

**Independent Test**: `core.r6_studio_branch_stock_stale`.

**Acceptance Scenarios**:

1. **Given** a base revision read before another change, **When** merge, promote or restore runs with it, **Then** each
   is refused as stale (exit 7) and heads, version count, events and decisions are unchanged.

---

### User Story 4 - A named run of the verbs replays line by line (Priority: P2)

A named script of branch, revision and history lines runs with a transcript; replaying the transcript re-runs each line
and reports every line identical.

**Independent Test**: `core.r6_studio_branch_stock_replay`.

**Acceptance Scenarios**:

1. **Given** the named script `branch-verbs` (create, merge, promote, restore, show, history list and search lines),
   **When** it runs with a transcript, **Then** every line succeeds and the transcript has one record per line.
2. **Given** that transcript, **When** it is replayed from the recorded start, **Then** every line is reported identical
   and the replay names no differing line.

### Edge Cases

- A clash between more than two parts: the sentence names every part in the order of the finding.
- A part with an empty name: the sentence uses "track <id>".
- A chord-fit drop names one part and the size of the drop.
- A replay against a project that changed after the run reports the first differing line (MG-697 behaviour, unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every semantic finding in a merge report MUST carry a `text` sentence naming the kind of problem in words
  (parallel fifths, parallel octaves, register collision, chord fit drop), the parts by name and the bar and beat.
- **FR-002**: A merge with semantic findings and without acceptance MUST leave every branch head, the version count and the
  event and decision counts unchanged, and its report MUST contain the sentences.
- **FR-003**: A fixed project built only from the stock song `examples/morning_canon.mgl` (fixed clock, seeded ids) MUST
  give recorded envelope and score hashes after promote, merge and restore, held in the test as expected values.
- **FR-004**: The studio command family and the studio's own path MUST give identical versions (envelope hash, score hash,
  operation, parents, decision) for promote, merge and restore on that stock project.
- **FR-005**: Merge, promote and restore with a stale base MUST be refused with exit 7 on the stock project, changing
  nothing.
- **FR-006**: A named script of the verbs MUST run with a transcript and replay with every line identical, as the MG-697 replay reports it (outcome identical, identity rate 1).
- **FR-007**: Existing report fields stay as they are; `text` is added only. Everything new stays in the Qt-free core.

### Key Entities

- **Semantic finding sentence**: one plain line per finding, derived only from its kind, part names, bar, beat and
  evidence.
- **Expected head hashes**: the envelope and score hash after each verb on the stock project.
- **Named run**: the script `branch-verbs`, its transcript and its replay report.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of semantic findings in a refused merge carry a sentence that names the problem, all its parts, the bar
  and the beat.
- **SC-002**: Promote, merge and restore on the stock project match all six recorded hashes.
- **SC-003**: 0 changes to heads, versions, events or decisions after every refused (stale or semantic) call.
- **SC-004**: The replay of the named run reports every line identical (lines identical = lines run).

## Assumptions

- "Stock fixtures" means songs shipped in the repository; the stock song is `examples/morning_canon.mgl`.
- The recorded hashes are pinned in the test; a change of them is a deliberate version change recorded with the change.
- The verbs and refusal codes are those of MG-690 and MG-745; no new command, flag or exit code.
- Offline: no provider, no network.
