# Feature Specification: Typed release checklist and exact-candidate binding (MG-1051)

**Feature Branch**: `round8/mg-1036-1052-select-release`

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1051 (Round 8 F41-A): typed release checklist and exact-candidate binding.
R8F42-AC01 exact candidate, R8F45-AC03 gate evidence (shared with R8F42-AC01), R8F45-AC05 owner authorization.
Typed checklist with the 15 areas of master plan §8, release-readiness rewrite, exact-candidate binding, stale/rerun
rules, RR4 authorization rule. Predecessors MG-1002 and MG-1004 (G1 branch, divergence note)."

## Context

Master plan §8 asks for **one** release qualification checklist with fifteen areas (authority/traceability, offline
first song, scoped safety, arrangement, inspector/presets, MIDI/DAW, musician tasks, starter MIDI, native/kit,
independent science, tests/build, speed/readability, security/reliability, documentation, integration). It must keep
technical pass, real human observation, not run/unavailable and blocker apart, and never accept a stale log, a skip,
a targeted run or a retry-only pass as a complete exact gate.

Today several release tools exist (release-readiness MG-571, quality gate, distribution, packaging, release docs) and
the MG-571 readiness areas are MG-number ranges, not the §8 areas (F41 planning note §2). Its rule RR4 refuses every
git tag, although the owner approved one pre-release tag on 2026-12-08 under a separate authorization.

This feature delivers the checklist engine (F41-A): the typed checklist data, one evaluator that binds every piece of
evidence to one exact candidate commit, the stale and rerun rules, and the owner-authorization rule for tags and
merges. It does not run gates, qualify a release, change main, create a tag or retire the old tools (retirement goes
through F03, MG-1087; preliminary and final qualification are MG-1097/MG-1098; disposable candidate checks are
MG-1052).

## Clarifications

### Session 2026-12-09

- Q: Does the new engine replace the MG-571 release-readiness command now? → A: No. It is a separate command that
  evaluates the §8 checklist; the MG-571 command and its report stay unchanged until F03 classifies and retires it
  with an assertion map (reversible lead default; F41 never deletes a check itself, planning note §3.1).
- Q: Which format does the checklist data use? → A: JSON with a fixed schema and version, stored outside docs/ as a
  machine resource (planning note §8 Q1 default).
- Q: Which commit is "the candidate"? → A: The full 40-hex commit id given to the evaluator; the evaluation also
  records whether the working tree it ran in was clean. A dirty tree can never yield a complete verdict.
- Q: How is RR4 changed? → A: A tag (or a merge/release decision) counts as authorized only when an owner
  authorization record names the action, the tag name or target and the same candidate; without it the decision stays
  HOLD and an existing tag is a blocker (planning note §8 Q3 default). The engine never creates tags, pushes or merges.
- Q: MG-1002 and MG-1004 are not on this base. → A: Divergence note: their outputs are referenced as evidence kinds
  (`integration_review`, `run_honesty`) that a record can carry; the engine does not run them.
- Q: How does the engine know a record really comes from the owner? → A: It cannot authenticate people. A record
  declares `recorded_by`, and owner authorization records must quote the owner's words, time and session; the evidence
  folder is written only by the lead's binding script or the owner. The report states this limit; the engine only
  refuses records whose declared recorder is not allowed for the kind (reversible default, no signing scheme in Round 8).
- Q: Which of the fifteen areas block a release? → A: All fifteen are blocking (master plan §8 lists each with a
  blocking rule); an area can only be relaxed by a later checklist version with the owner's decision (reversible
  default).
- Q: Where are evidence records kept? → A: In a folder the caller must name (no default): the lead chooses a local,
  untracked folder for a real candidate, and the planted checks use their own work folder. Agents never write to
  `.autonomy/evidence` (reversible default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Evidence bound to one exact candidate (Priority: P1)

The lead records the full required gate's result for a candidate commit. The evaluator accepts it only for that exact
commit from a clean tree whose evidence files still have their recorded digests; anything else is reported `stale`
and the candidate is not complete.

**Why this priority**: R8F42-AC01 and R8F45-AC03; stale or foreign logs are the most likely false pass.

**Independent Test**: In a planted repository, bind a gate record to HEAD from a clean tree, evaluate (the tests/build
area is technical_pass); then make the tree dirty, add a commit, or change the evidence file, and evaluate again each
time (the area is `stale`, the verdict not complete).

**Acceptance Scenarios**:

1. **Given** a gate record for commit C from a clean tree with matching file digests, **When** the checklist is
   evaluated for C on a clean tree, **Then** the record counts and its area shows `technical_pass`.
2. **Given** the same record, **When** it is evaluated for a later commit C2, **Then** the record is `stale`
   (candidate mismatch) and the verdict is `incomplete`.
3. **Given** a record marked as made from a dirty tree, or an evaluation run on a dirty tree, **Then** the record (or
   every record) is `stale` and the verdict cannot be `complete`.
4. **Given** an evidence file whose content changed after binding, **Then** the record is `stale` (digest mismatch).
5. **Given** a record whose pass happened only on a rerun, **Then** the area shows `passed_on_rerun` and the verdict
   is not `complete`.
6. **Given** a dirty checkout, **When** the lead tries to bind a `technical_pass` record, **Then** the binding is
   refused and no record is written.

---

### User Story 2 - One typed checklist with honest statuses (Priority: P1)

A reviewer evaluates the fifteen §8 areas and gets one status per area from a fixed vocabulary, with human-only
evidence kept apart from technical evidence.

**Why this priority**: §8 is "the sole release checklist"; without typed areas the old MG-range report stays the
de-facto gate.

**Independent Test**: Evaluate planted evidence sets: none (every area `not_run`), an `unavailable` host report, a
`blocker` finding, a human task recorded by engineering instead of the owner (not accepted as `human_observed`), and a
full set (verdict `complete`).

**Acceptance Scenarios**:

1. **Given** the checklist data, **When** it is validated, **Then** it holds exactly the fifteen §8 areas, each with at
   least one required evidence kind and a blocking rule, and an unknown field, kind or status is refused.
2. **Given** no evidence, **When** evaluated, **Then** every area is `not_run` and the verdict is `incomplete`.
3. **Given** an `unavailable` record for an area, **Then** the area shows `unavailable` (never a pass) and the verdict is
   `incomplete`.
4. **Given** a `blocker` record, **Then** the area shows `blocker` and the verdict is `blocked`.
5. **Given** a human-task kind recorded by anyone other than the owner (or a research sign-off recorded by
   engineering), **Then** the record is refused for that kind and the area stays `not_run`.

---

### User Story 3 - Owner authorization gates merge, release and tags (Priority: P2)

Even with a complete checklist and approved reviews, the evaluator says HOLD until a recorded owner authorization
names the action and the same candidate. An attempt to schedule a merge without it is refused, and nothing in the
repository changes.

**Why this priority**: R8F45-AC05 and RR4; the owner's explicit gate must be machine-checked.

**Independent Test**: Planted complete evidence with an approved review but no authorization: decision HOLD with
reason `merge not authorized`, `--action merge` exits non-zero, and the planted repository's refs are unchanged.
Add an owner authorization for the candidate: decision `authorized: merge`. A planted tag without authorization is a
blocker; with an authorization naming it, it is accepted.

**Acceptance Scenarios**:

1. **Given** a complete checklist and an approved review, **When** evaluated without an owner authorization, **Then**
   the decision is `HOLD` (merge not authorized) and a merge request action exits non-zero.
2. **Given** an owner authorization for action merge on candidate C, **When** C is evaluated and complete, **Then**
   the decision is `authorized: merge`; the engine still performs no git change.
3. **Given** an authorization for another candidate, **Then** it does not count (decision HOLD).
4. **Given** a tag in the repository with no owner authorization naming it, **Then** the authority area is `blocker`
   (RR4); **Given** an authorization naming the tag, **Then** the tag is accepted.
5. **Given** any evaluation, **Then** the repository's refs, index and work tree are unchanged afterwards.

### Edge Cases

- Two records for the same area and kind: the worst status counts (blocker > stale > passed_on_rerun > unavailable >
  not_run > human_observed/technical_pass), so a later pass cannot hide an earlier blocker for the same candidate.
- A record names an area or kind not in the checklist: refused as an input error with the file name.
- An evidence file path outside the evidence root (`..`, absolute): refused.
- A candidate id that is not 40 hex characters: input error.
- No tags readable (no repository): the RR4 check reports `tags: not checked` and the authority area cannot pass.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A typed checklist data file MUST exist outside docs/ with a schema name and version, listing the fifteen
  §8 areas, each with an id, a title, a blocking flag (true for all fifteen in version 1) and its required evidence kinds; kinds that only a person can
  supply are marked with who may record them (owner or research).
- **FR-002**: A `release-checklist` subcommand of the repository check program MUST validate the checklist
  (`--validate`) and evaluate it (`evaluate`) against a folder of evidence records for one candidate commit, starting no
  process and never writing to the repository.
- **FR-003**: Each evidence record MUST name the area, kind, candidate commit, whether the tree was clean, status,
  attempts and whether it passed only on a rerun, who recorded it, and the evidence files with their digests.
- **FR-004**: A record MUST be `stale` when its candidate differs from the evaluated candidate, its tree was not clean,
  the evaluation tree is not clean, or any listed file is missing or has a different digest.
- **FR-005**: A record that passed only on a rerun MUST give `passed_on_rerun`; it never counts as a pass.
- **FR-006**: Area status MUST be the worst status of its required kinds (a missing kind is `not_run`); the verdict is
  `complete` only when every blocking area is `technical_pass` or `human_observed`, `blocked` when any area is
  `blocker`, else `incomplete`.
- **FR-007**: The decision for merge or release MUST be `HOLD` unless the verdict is `complete` and an owner
  authorization record for the same candidate names the action. A tag is an owner decision on its own (the owner may
  approve a pre-release tag before the checklist is complete): `--action tag --tag <name>` is authorized only by an
  owner record for that tag and candidate, whatever the verdict. `--action <a>` exits non-zero when not authorized.
- **FR-008**: RR4: every tag present in the repository MUST be named by an owner authorization record (action tag,
  the tag name, and the candidate being evaluated) or the authority area is `blocker`.
- **FR-009**: A binding script MUST write an evidence record for the current HEAD of a checkout, recording the full
  commit id, tree cleanliness and the digests of the named evidence files, and MUST refuse to record a pass from a
  dirty tree.
- **FR-010**: The evaluation report MUST list per area: status, the records used, and why each other record was
  rejected (stale reason, wrong recorder), plus the verdict, the decision and a line stating that recorders are
  declared, not authenticated.
- **FR-011**: Planted checks MUST cover every status, stale reason, the rerun rule, the recorder rule, the
  authorization decision, RR4 with and without authorization, and repository immutability; they write only under their
  work folder and read no docs.
- **FR-012**: The MG-571 release-readiness command, its report and its tests stay unchanged; the new data file is never
  read by a docs check.

### Key Entities

- **Checklist**: schema, version, areas (id, title, blocking, required kinds with optional recorder restriction).
- **Evidence record**: area, kind, candidate, tree_clean, status, attempts, passed_on_rerun, recorded_by, files
  (path, sha256), note.
- **Owner authorization record**: kind `owner_authorization`, action (merge, release, tag), candidate, tag (for tag),
  decision reference (the owner's words and time).
- **Evaluation report**: per-area status and reasons, verdict, decision.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted stale cases (other commit, dirty record, dirty evaluation tree, changed file, missing
  file) are reported `stale` and none yields `complete` (R8F42-AC01, R8F45-AC03).
- **SC-002**: 0 planted rerun-only passes counted as a pass.
- **SC-003**: 0 planted cases where a merge, release or tag is reported authorized without a matching owner record;
  the planted repository's refs are byte-identical before and after every evaluation (R8F45-AC05).
- **SC-004**: The real checklist validates with exactly 15 areas.

## Assumptions

- Gate, CI and human results are produced elsewhere (gate.cmake, CI, owner sessions); this feature only binds and
  evaluates them.
- Evidence records live outside the repository's tracked files in a folder the caller names; the planted checks use
  their own work folder.
- MG-1002 and MG-1004 outputs can be bound as evidence kinds once they reach this line (divergence note).
