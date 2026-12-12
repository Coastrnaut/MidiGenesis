# Feature Specification: Integration review (ref drift, authorized cherry-picks, allowed paths)

**Feature Branch**: `round8/mg-1000-1004-governance` (group G1; spec folder `specs/1002-mg-1002-integration-review`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1002 (Round 8, handle F04, group G1, Wave 1). Plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan (round8/refactor) §6 R8F04, acceptance R8F04-AC01
(ref drift), AC03 (old macOS branch), AC05 (merge review). AC02 (build isolation), AC04 (build token) and AC06 (context
reset) test operator conduct and move to runbook text drafted for the lead (master plan amendment: "They move to the
runbook"). Files: `cmake/integration_review.cmake` (new), `tests/governance/r8/integration_*`.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible lead default.

- Q: In what form does the lead give the allowed paths, the pin, the restricted ref and the authorized cherry-picks? →
  A: One JSON review file (`mg.r8.integration/1`: `allowed_paths`, `pin`, `restricted_ref`, `authorized_picks` with
  `sha` and `note`) named on the command line; base and candidate refs are arguments.
- Q: How is a cherry-pick recognised when the picker did not record the `cherry picked from` line? → A: By change
  equivalence (the same patch as a restricted commit, as `git cherry` reports it) as well as by the recorded line; a
  picked restricted commit counts as picked either way.
- Q: Is `base not merged` checked when no pin is given? → A: Yes; the base tip must always be an ancestor of the
  candidate before integration. Only the drift count and the `SEMANTIC` list need a pin.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A feature branch with a file outside its allowed paths is blocked (Priority: P1)

Before the lead integrates a Round 8 feature branch into the integration branch, the lead runs one review that compares
the branch against its base and the feature's allowed paths. A file changed outside the allowed paths (for example an
unrelated tool or the ledger) blocks the integration and is listed so the lead can reconcile it with the branch owner.
The review never pushes, deletes or rewrites anything.

**Why this priority**: R8F04-AC05; 6 to 8 agents write to disjoint files, and one stray file breaks the
one-writer-per-path rule silently.

**Independent Test**: `governance.r8_integration_allowed_paths` builds a disposable repository with a base and a feature
branch that changes one allowed file and one unrelated file; the review exits 1 and names the unrelated file; with only
the allowed change it exits 0; refs and the working tree are unchanged afterwards.

**Acceptance Scenarios**:

1. **Given** a branch that changes only files under its allowed paths, **When** the review runs, **Then** it reports
   `allowed paths: OK (N files)` and exits 0.
2. **Given** a branch that also changes a file outside its allowed paths, **When** the review runs, **Then** it reports
   `OUTSIDE <path>` for that file, `integration blocked`, and exits 1.
3. **Given** any review run, **Then** every ref of the repository and the checked-out tree are byte-identical before and
   after (no push, no deletion, no ref update).

---

### User Story 2 - Ref drift since the pinned snapshot is reported and an ordinary merge keeps every base change (Priority: P1)

A feature was planned against a pinned base snapshot. The base (main or the integration branch) moved since. The
review reports the drift, and once the feature branch has merged the base in, it proves every base commit is an
ancestor of the candidate and that the merge is an ordinary one (no squash, no rewritten base history). Files changed
on both sides since the pin are listed as needing semantic review, so a conflict is never settled by a blanket "ours"
or "theirs".

**Why this priority**: R8F04-AC01.

**Independent Test**: `governance.r8_integration_ref_drift` on a disposable repository: base moves two commits after the
pin; before the merge the review reports drift and `base not merged`; after an ordinary merge it reports the base as
preserved; a file changed on both sides is listed for semantic review; a candidate that reverts a base change in a file
outside its allowed paths is blocked.

**Acceptance Scenarios**:

1. **Given** the base moved after the pinned snapshot, **When** the review runs, **Then** it reports
   `drift: base moved <n> commits since pin <sha>`.
2. **Given** the candidate does not contain the current base, **Then** it reports `base not merged` and exits 1.
3. **Given** the candidate merged the base with an ordinary merge, **Then** it reports `base preserved` and exits 0
   (when no other finding).
4. **Given** a file changed both on the base since the pin and on the branch, **Then** it is listed as
   `SEMANTIC <path>` (needs semantic review, informational, exit unchanged).

---

### User Story 3 - Only authorized macOS cherry-picks enter; restricted history never becomes an ancestor (Priority: P2)

The old macOS platform branch must not be merged wholesale. Fixes come over only as authorized cherry-picks listed in a
reviewed map. The review flags any commit of the restricted branch that became an ancestor of the candidate, any
cherry-pick whose source commit is not authorized, and lists authorized fixes not yet picked.

**Why this priority**: R8F04-AC03 and W11.

**Independent Test**: `governance.r8_integration_cherry_picks` on a disposable repository with a restricted branch of
three commits and a map authorizing two: picking the two passes and reports the third as not authorized and not
picked (informational); merging the restricted branch is flagged `RESTRICTED <sha>`; picking the unauthorized commit
is flagged `UNAUTHORIZED <sha>`; an authorized commit not yet picked is reported `UNPICKED <sha>`.

**Acceptance Scenarios**:

1. **Given** the candidate contains cherry-picks of authorized commits only (recorded with `cherry picked from commit
   <sha>`), **Then** it reports `cherry-picks: OK (k authorized)`.
2. **Given** a restricted-branch commit is an ancestor of the candidate, **Then** it reports `RESTRICTED <sha>` and
   exits 1.
3. **Given** a cherry-pick from a restricted commit not in the authorized map, **Then** it reports `UNAUTHORIZED <sha>`
   and exits 1.
4. **Given** an authorized commit that has not been picked, **Then** it reports `UNPICKED <sha>` (informational, for
   the PM) and the exit code is not changed by it.

---

### User Story 4 - Operator-conduct cases are runbook text, not product tests (Priority: P3)

AC02 (build isolation), AC04 (build token) and AC06 (context reset) describe how agents and the lead behave. They are
drafted as runbook text for the lead to place in CLAUDE.md or role instructions; this feature does not edit CLAUDE.md.

**Why this priority**: the master plan moved them to the runbook; they remain citable by id.

**Independent Test**: the runbook draft in the feature folder has one section per AC with the rule, the adverse case and
the evidence to keep.

**Acceptance Scenarios**:

1. **Given** the feature folder, **Then** `runbook-draft.md` has sections R8F04-AC02, AC04 and AC06, each with rule,
   adverse case and evidence.

### Edge Cases

- No pinned snapshot given: drift is not checked (reported `drift: no pin given`), the other checks run.
- The pinned snapshot is not an ancestor of the base (base history rewritten): reported `REWRITTEN pin <sha>`, exit 1.
- An allowed-paths entry ending in `/` covers that folder; any other entry is one exact file.
- A file renamed from an allowed into a disallowed path counts as a change of the disallowed path.
- A cherry-pick trailer naming a commit that does not exist in the repository: `UNAUTHORIZED <sha>`.
- A cherry-pick made without the recorded line is still recognised by its identical change.
- An empty authorized map: every restricted cherry-pick is unauthorized; nothing is unpicked.
- A merge commit on the candidate whose second parent is a restricted commit: `RESTRICTED`.
- A candidate equal to its base (no change): `allowed paths: OK (0 files)`, `base preserved`, exit 0.
- An `authorized_picks` entry without a note, or a pick sha that does not resolve: usage error (exit 2).
- Refs or arguments that do not resolve: usage error, exit 2, nothing changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST take the repository, the base ref, the candidate ref and a review file
  (`mg.r8.integration/1`: required `allowed_paths`; optional `pin`, `restricted_ref`, `authorized_picks`); a review
  file that is missing, not JSON, of another schema or with an empty `allowed_paths` is a usage error (exit 2); it MUST NOT update any ref, push,
  delete, fetch, or write to the repository's working tree or object store.
- **FR-002**: Allowed paths (R8F04-AC05): every file changed between the merge base of base and candidate and the
  candidate, outside the allowed paths, MUST be reported `OUTSIDE <path>`; any such file blocks (exit 1).
- **FR-003**: Ref drift (R8F04-AC01): with a pin, the review MUST report the number of base commits since the pin, refuse
  a pin that is not an ancestor of the base (`REWRITTEN`), report `base not merged` (exit 1) when the base tip is not an
  ancestor of the candidate, and `base preserved` otherwise.
- **FR-004**: Files changed on the base since the pin and on the candidate since the pin MUST be listed `SEMANTIC <path>`
  (informational).
- **FR-005**: Restricted history (R8F04-AC03): every commit reachable from the restricted ref and not from the base that
  is an ancestor of the candidate MUST be reported `RESTRICTED <sha>` (exit 1).
- **FR-006**: Cherry-picks: a restricted commit (on the restricted ref, not on the base) counts as picked when a
  candidate commit records `(cherry picked from commit <sha>)` for it or carries the same change (patch equivalence).
  A picked restricted commit not in the authorized map, or a recorded source not on the restricted ref, MUST be
  reported `UNAUTHORIZED <sha>` (exit 1); authorized commits not picked are reported `UNPICKED <sha>` (informational).
- **FR-007**: Output ends with one summary line `integration review: OK (...)` or `integration review: BLOCKED (...)`;
  exit 0 OK, 1 blocked, 2 usage error.
- **FR-008**: Tests MUST build disposable repositories under the build tree only, never touch this repository's refs,
  and check that every ref and the tree are unchanged after each review.
- **FR-009**: A runbook draft MUST cover R8F04-AC02, AC04 and AC06 (rule, adverse case, evidence) for the lead.
- **FR-010**: Evidence of each test is its CTest log, passing only on the driver's final line
  (`<driver>.cmake: all N cases ok`). No provider, network, credential, consent or resend path is involved.

### Key Entities

- **Allowed paths**: list of exact files and folder prefixes (ending in `/`) one feature may change.
- **Authorized cherry-pick map**: list of restricted-branch commit ids approved for picking, with a note each.
- **Finding**: code (`OUTSIDE`, `REWRITTEN`, `RESTRICTED`, `UNAUTHORIZED`, blocking; `SEMANTIC`, `UNPICKED`,
  informational), subject, detail.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted out-of-scope files, restricted ancestors and unauthorized picks block the integration
  with the offending path or commit named.
- **SC-002**: 0 changes to refs, HEAD, the index or working-tree files during any review run in the tests.
- **SC-003**: A base that moved since the pin is reported with the exact commit count, and the merged candidate is
  confirmed to contain 100% of the base commits.
- **SC-004**: The three operator-conduct cases each have one runbook section.

## Assumptions

- The review is run by the lead or the PM before integrating a branch; it is a check, not a merge tool (the merge stays
  an ordinary `git merge` by the lead).
- The "kept-branches audit" named in the plan entry is the PM's branch list (`.claude/worktrees/pm/deleted-branches-*`);
  no tool for it exists in the repository, so the review reuses only its rule (no deletion without separate approval).
- Allowed paths and the authorized map come from the feature's plan entry and the PM; this feature defines their file
  form and does not fill the real macOS map (no macOS branch is inspected by the tests).
- Disposable test repositories use a local git identity set per repository; no global git config is changed.
