# Feature Specification: Feature lifecycle and specs/ folder deletion (MG-1086)

**Feature Branch**: `round8/mg-1086-1087-lifecycle` (group G19; spec folder bound by `mg_ledger bind MG-1086`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: User description: "MG-1086 (Round 8, F02-b). Feature lifecycle and specs/ folder deletion: a feature's
Spec Kit folder is committed, cited at an exact reachable commit (MG-1003 spec-history), then removed from the active
tree by an ordinary merge while its citation still resolves and its evidence is kept; physical deletion of specs/
folders only from a staged path list after readers are migrated, dry-run compared with the Git diff, then applied on
an isolated feature. Acceptance R8F02-AC04, AC06. Start X06; disposable-repo tests PRE."

Source: docs/lab/engineering/rounds/round8/round8-plan.md (MG-1086) and the master plan sections R8F02 and 6
(R8F02-AC04 feature lifecycle, R8F02-AC06 physical deletion) on `round8/refactor`.

## Clarifications

### Session 2026-12-10

Autonomous run (lead rule: no blocking questions); each answer is the recommended option, recorded as a reversible
default unless it restates an owner rule.

- Q: May this feature delete, move or edit any real `specs/` folder or real record of this repository? → A: **No
  (owner rule, not a default).** Owner amendment 2026-12-09 in CLAUDE.md (steer.md 11.10 Q5/Q6): historical spec
  folders are retired only after X06 and an explicit owner amendment, in signed waves, with readers migrated first and
  each record's exact commit, path and bytes preserved and verifiable. MG-1086 therefore builds and tests the
  lifecycle and deletion tooling on planted roots and throwaway Git repositories under the build tree only. It never
  deletes, moves or edits a real spec folder or record, and the deletion command refuses to change any tree that does
  not hold a committed authorization record naming the exact plan (none exists in this repository, and this feature
  adds none). Running a real wave is an owner action after X06.
- Q: What is the authorization record? → A: a JSON file (schema `mg.r8.spec_retirement_authorization/1`) that is
  tracked and unmodified at HEAD of the repository being changed, naming the owner amendment, the wave, who approved
  it, the X06 closeout reference, the SHA-256 of the exact deletion plan file and the exact feature ids of the plan.
  Any mismatch, an untracked or locally modified record, or a missing field refuses (`SPEC_DELETE_UNAUTHORIZED`)
  before any file is touched.
- Q: Which files are eligible for deletion? → A: only a file `<cited folder>/<record>` whose citation (MG-1003
  citation file) is reachable from HEAD, whose recorded SHA-256 equals the working-tree bytes and the HEAD blob, and
  whose feature has no undeclared reader left (a tracked file outside `specs/` and outside the ledger that still names
  the folder). Anything else in or around the folder is `SPEC_UNKNOWN` (blocks the whole plan); a path outside
  `specs/<folder>/` can never enter a plan.
- Q: What does the dry run compare? → A: the staged path list against what `git rm --dry-run` reports for exactly
  those paths at HEAD; any difference (extra, missing, outside specs/) blocks. The dry run never changes the index or
  the working tree.
- Q: Does apply commit? → A: No. Apply removes exactly the planned files from the index and the working tree with
  `git rm` per listed file (never a recursive or wildcard delete), then checks that the staged change is exactly the
  plan (all `D`, nothing else); the person commits it as an ordinary commit and merges it normally (no squash).
- Q: How is lifecycle state reported? → A: `mg_ledger spec-lifecycle status --citations FILE` prints one line per
  ledger feature with a spec_path: `active` (folder in tree, no reachable citation), `cited` (folder in tree, citation
  reachable and digests equal: eligible), `retired` (folder absent, citation reachable), `blocked` (folder absent and
  no citation that verifies at HEAD), then counts. Exit 1 when any is blocked.
- Q: Which tracked files count as a reader of a folder in the plan's reader search? → A: every tracked file at HEAD
  outside `specs/` that names the folder path, except the ledger (`.autonomy/ledger.json`, whose spec_path stays as
  the historical citation key) and the citation and plan files given on the command line when they are tracked; no
  other exemption.
- Q: When an apply has both an authorization problem and a plan problem, which wins? → A: authorization is checked
  first, after argument parsing and before the plan's content is evaluated or any Git write; a refused apply always
  exits 3 with `SPEC_DELETE_UNAUTHORIZED` and makes no Git call that writes.
- Q: What is a folder present in the tree whose bytes differ from its citation? → A: `active` (still being edited,
  not eligible) in status, and `SPEC_DRIFT` in plan; `blocked` is reserved for an absent folder without a citation
  that verifies at HEAD (unreachable, unavailable, missing or wrong digest at the cited commit).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Feature lifecycle through an ordinary merge (Priority: P1)

The ledger engineer runs a feature through its whole life in a disposable repository: the full Spec Kit folder is
committed on a feature branch, cited, removed from the active tree in a later commit, and the branch is merged into a
disposable integration branch with an ordinary merge. The citation still resolves, the folder is absent from the
integration tree, the feature's evidence file is kept, and deleting the feature branch ref loses no reachable
ancestor. (R8F02-AC04.)

**Why this priority**: the owner wants main without specs/; this proves the records survive the removal.

**Independent Test**: CTest `governance.r8_spec_lifecycle_merge` builds the disposable repository, runs
`spec-history map/verify` and `spec-lifecycle status` before and after the removal and merge, deletes the branch ref,
and prints the tree, ancestry and count proof.

**Acceptance Scenarios**:

1. **Given** a feature folder (spec, plan, tasks, checklist, an amendment) committed and cited on a feature branch,
   **When** a later commit removes it and the branch is merged into integration with `--no-ff`, **Then** `spec-history
   verify` passes at the merge, `spec-lifecycle status` reports the feature `retired`, `git ls-tree` of the merge has
   no `specs/<folder>` entry and the evidence file is still in the tree.
2. **Given** the merged feature, **When** the feature branch ref is deleted (disposable repository only), **Then** the
   cited commit is still an ancestor of integration (`merge-base --is-ancestor` exit 0) and the counts are exactly
   `0 active, 0 cited, 1 retired, 0 blocked`, the same as before the ref deletion.
3. **Given** the same lifecycle merged with `--squash` and the branch deleted, **When** status runs, **Then** the
   feature is `blocked` (citation unreachable) and the exit is 1.

---

### User Story 2 - Staged physical deletion with dry run (Priority: P1)

The ledger engineer stages the deletion of eligible spec folders after their readers are migrated: a plan lists every
file to delete with its digest; the dry run compares the plan with the Git diff; the approved apply removes exactly
those files on an isolated feature branch. (R8F02-AC06.)

**Why this priority**: deletion must be exact and verifiable before it happens; no recursive blind delete.

**Independent Test**: CTest `governance.r8_spec_lifecycle_delete` in a disposable repository: plan, dry run, apply
with a committed authorization record; only the planned spec files are removed, product/config/tool files are
untouched; an unknown file blocks.

**Acceptance Scenarios**:

1. **Given** cited folders with no remaining readers, **When** `spec-lifecycle plan` runs, **Then** it writes a plan
   (schema `mg.r8.spec_deletion_plan/1`) listing each file, its feature id and SHA-256, and prints the staged path list.
2. **Given** the plan, **When** `spec-lifecycle dry-run` runs, **Then** it prints the `git rm --dry-run` list, reports
   it identical to the plan and leaves the index and working tree unchanged.
3. **Given** the plan and a committed authorization record naming its digest, **When** `spec-lifecycle apply` runs,
   **Then** only the planned files are staged as deleted, no file outside `specs/` changes, and the output names the
   count.
4. **Given** a folder holding a file that is not in its citation, or a file whose bytes drift from the citation,
   **When** plan runs, **Then** it exits 1 with `SPEC_UNKNOWN <id> <path>` (or `SPEC_DRIFT`) and writes no plan.
5. **Given** a tracked file outside `specs/` that still names the folder, **When** plan runs, **Then** it exits 1 with
   `SPEC_READER <id> <file>` (readers are migrated first).

---

### User Story 3 - Deletion refused without authorization (Priority: P1)

The owner's rule holds mechanically: without a committed authorization record that names the exact plan, apply
refuses before touching anything, in a disposable repository and on this repository's real tree. (Owner amendment
2026-12-09, steer.md 11.10 Q5/Q6.)

**Why this priority**: a tool that can delete specs/ must not be able to do so on the real tree by accident.

**Independent Test**: CTest `governance.r8_spec_lifecycle_refusal`: apply without `--authorization`, with an
untracked, modified, wrong-digest or wrong-feature record all refuse with `SPEC_DELETE_UNAUTHORIZED` and leave the
repository state (refs, HEAD, index, status) unchanged; apply against the real source tree with a plan naming a folder
that does not exist refuses the same way and the real tree's state is unchanged.

**Acceptance Scenarios**:

1. **Given** no authorization record, **When** apply runs, **Then** it exits 3 with `SPEC_DELETE_UNAUTHORIZED` and
   the repository is unchanged.
2. **Given** an authorization record that is untracked, locally modified, names another plan digest or other
   features, **When** apply runs, **Then** it refuses the same way.
3. **Given** this repository's real source tree, **When** apply runs with any plan, **Then** it refuses (no
   authorization record exists) and the state of the real tree is unchanged.

### Edge Cases

- A plan whose file list names a path outside `specs/<folder>/` (hand-edited plan): refused at parse (`usage`, exit 2).
- A plan whose recorded HEAD is not an ancestor of the current HEAD: refused (`SPEC_PLAN_STALE`). Later commits on top
  of the plan's HEAD are allowed (the authorization record is committed after the plan) because every eligibility,
  digest, reader and dry-run check is repeated at the current HEAD.
- Dirty working tree under a planned folder (modified or untracked file): blocks plan and apply (`SPEC_DIRTY`).
- A feature with a null spec_path: not part of the lifecycle (counted, never planned).
- A shallow clone without the cited commit: status reports `blocked` (unavailable), never `retired`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_ledger spec-lifecycle status --citations FILE [--rev REV]` MUST report one state per ledger feature
  with a spec_path (`active`, `cited`, `retired`, `blocked`, as defined in Clarifications) and counts; exit 1 when any
  feature is blocked. A folder present whose file set or bytes differ from its citation is `active`, never `cited`.
- **FR-002**: `mg_ledger spec-lifecycle plan --citations FILE --feature ID [--feature ID ...] --out FILE` MUST list
  only files `<cited folder>/<record>` whose citation is reachable from HEAD and whose HEAD blob and working-tree bytes
  equal the cited SHA-256, and MUST write the plan (schema `mg.r8.spec_deletion_plan/1`: head, features, files with
  id, path and sha256, sorted) only when nothing blocks.
- **FR-003**: plan MUST block (exit 1, no plan written) on an uncited, unreachable or absent folder
  (`SPEC_NOT_ELIGIBLE`), a file in the folder not in the citation (`SPEC_UNKNOWN`), bytes that differ from the citation
  (`SPEC_DRIFT`), a modified or untracked file under the folder (`SPEC_DIRTY`), or a tracked file outside `specs/`
  that names the folder, other than the ledger and the given citation/plan files (`SPEC_READER`).
- **FR-004**: `mg_ledger spec-lifecycle dry-run --plan FILE` MUST compare the plan's path list with `git rm
  --dry-run` of exactly those paths and report `SPEC_DIFF` lines for any difference; it MUST NOT change refs, HEAD,
  the index or the working tree.
- **FR-005**: `mg_ledger spec-lifecycle apply --plan FILE --citations FILE --authorization FILE` MUST refuse (exit 3,
  `SPEC_DELETE_UNAUTHORIZED <reason>`), checked first and before any Git write or plan evaluation, unless the authorization record is inside the
  repository, tracked and unmodified at HEAD, has schema `mg.r8.spec_retirement_authorization/1`, non-empty `amendment`, `wave`,
  `approved_by` and `x06_closeout`, a `plan_sha256` equal to the SHA-256 of the plan file and `features` equal to the
  plan's feature ids.
- **FR-006**: apply MUST re-run every plan and dry-run check at the current HEAD (stale plan, drift, dirty, reader,
  diff) before deleting, delete with one `git rm -q --` per listed file (no recursive or wildcard form), and then
  verify the staged change is exactly the plan's paths with status `D`; on a mismatch it reports
  `SPEC_STAGED_MISMATCH`, exits 1 and leaves the index for the person to inspect. It MUST NOT commit, move or create
  refs, or push.
- **FR-007**: every Git call MUST carry `-c protocol.allow=never` (no fetch or transport); status, plan and dry-run
  MUST be read-only for the repository.
- **FR-008**: this feature MUST NOT delete, move or edit any real `specs/` folder, real ledger record or other real
  record; it MUST NOT add an authorization record to this repository. All tests run in disposable repositories under
  the build tree, except the real-tree refusal case, which only proves the refusal and an unchanged state.
- **FR-009**: the new sources and test drivers MUST be declared in `tests/governance/r8/spec_readers.json` (MG-1003
  census) with their class and reason.
- **FR-010**: ordinary ledger commands MUST NOT call the lifecycle code (as FR-006 of MG-1003).

### Key Entities

- **Citation file**: MG-1003 `mg.r8.spec_citations/1` (input).
- **Deletion plan**: `mg.r8.spec_deletion_plan/1`: head (40-hex), features (sorted ids), files (id, path, sha256).
- **Authorization record**: `mg.r8.spec_retirement_authorization/1`: amendment, wave, approved_by, x06_closeout,
  plan_sha256, features.
- **Lifecycle state**: active, cited, retired, blocked (per feature).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** (R8F02-AC04): `governance.r8_spec_lifecycle_merge` passes: citation resolves after removal and ordinary
  merge, folder absent, evidence kept, cited ancestor kept after branch-ref deletion, counts equal; squash case blocked.
- **SC-002** (R8F02-AC06): `governance.r8_spec_lifecycle_delete` passes: staged list equals dry-run list equals the
  staged deletion; only eligible spec files removed (the staged name-status equals the plan, all `D`, and `git status
  --porcelain` lists no other path); unknown, drift, dirty and reader cases block with their codes.
- **SC-003** (owner rule): `governance.r8_spec_lifecycle_refusal` passes: every unauthorized apply refuses with exit 3
  and leaves the state unchanged, including on the real source tree.
- **SC-004**: `git status --porcelain -- specs .autonomy` of this repository is unchanged by the whole feature; no
  real spec folder is removed by any commit of the feature (checked at converge with `git diff --stat
  <base>..HEAD -- specs` showing only this group's own new spec folders).

## Assumptions

- MG-1003's citation file (`mg.r8.spec_citations/1`) is the only source of citations; this feature adds no ledger
  field and no ledger schema change.
- "Reachable" means an ancestor of HEAD (MG-1003); object presence alone never counts.
- The "clean build with docs absent" evidence of R8F02-AC06 cannot be produced in a disposable repository without the
  product sources; it belongs to the first real wave after X06 (owner-authorized) and is listed as an open item, not
  claimed here. The product build reads no `specs/` path today (MG-1003 reader census, class `operational` empty for
  the build), which is the precondition the wave relies on.
- The "optional evidence audit" of AC06 is the `spec-lifecycle status` count proof plus `spec-history verify`.
- Readers are detected by a literal search for the folder path in tracked files at HEAD (outside `specs/` and the
  ledger); indirect readers are MG-1003/MG-1006's census and trace, which a real wave runs first.
- Running a real wave (writing the authorization record, planning real folders, committing the deletion) is an owner
  action after X06 and is out of scope.
