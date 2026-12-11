# Feature Specification: Document cut after X06, the deletion wave (RP-194)

**Feature Directory**: `specs/rp-194-document-cut-after-x06`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-194 (P3; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"; steer.md 844e3741f). Acceptance (verbatim): "Research count ≤ 19 and total < 40; every reader re-pointed; 0
frozen record, registration path or parked docs-system record removed; 0 archive copies of non-parked files;
governance/docs ctest green via build token". Predecessors: RP-189 (inventory and map), RP-223 (merge waves), X06
(closeout), engineering B16 (MG-1126, document-count check, PARKED) and MG-1099, owner per-path approval (steer §11.10
Q6/Q8). Rescopes R19-37 (topic merge packet); index rows REG:L-07 and R19-37 are refreshed by the lead from text this
feature supplies.

## Context

RP-189 lists every research file under `docs/lab/` with its class, readers and target; RP-223 merges living content into
the 19 research targets in small waves and leaves the originals in place. This feature is the last step: after X06, and
only with the owner's approval of each path, it deletes the originals the waves emptied, so research keeps at most 19
files and the whole documentation set is under 40. The owner's rule of 2026-12-09 is "delete, not archive": nothing is
copied to an archive folder. The only records protected from that rule are the parked documentation-system records
(owner 18:19). Frozen records and registration paths are never removed. Old content stays reachable through git history
by commit sha.

Now (before the predecessors are met) the feature writes only the outcome-blind part: the definitions, the deletion
protocol, the per-path approval record format and an empty deletion list. No file is deleted now.

**Terms used in this spec**

- **Research count**: the number of research-owned files left as separate tracked files under `docs/lab/` outside
  `docs/lab/engineering/`, counted by the owner's counting rule (doc-cut-decision-packet.md §2, "Also count tool
  READMEs").
- **Total**: every tracked file under `docs/` of any type, the root governance and legal files, the constitution, and
  test, script and example READMEs; `specs/`, test fixtures and tool configuration (`.claude`, `.specify`) are excluded.
- **Research targets**: the 19 research files of the RP-189 map (topics T1-T11 and records R1-R8, as numbered in
  `docs/lab/research-review-audit/agents-1210/a9-paper-merge-map.md` §1 and §2.2); the research count is met when only
  these remain.
- **Parked record**: the parked documentation-system records (owner 18:19): in research's scope
  `docs/lab/process/documentation-modernization.md`; outside it, steer.md §11.10 and the DV and DM lists
  (engineering-owned, never touched here).
- **Protected file**: a file in class `registered`, `frozen` or `parked` in the RP-189 inventory (terms as defined in
  `specs/rp-189-docs-lab-inventory-merge/spec.md`), plus the owner rule list of doc-cut-decision-packet.md §0.
- **Emptied file**: a file whose RP-189 action is `merge` or `retire-after-X06` and, for `merge`, whose RP-223 wave
  record says its content reached the target.
- **Reader**: as defined by RP-189 (a tracked file that names the path, the path relative to `docs/lab/`, or the unique
  file name).
- **Archive copy**: any tracked file added in the deletion change whose content equals, or whose name or folder marks it
  as a copy of, a deleted non-parked file.
- **X06**: the research closeout record; deletion starts only after it is recorded.
- **Per-path approval**: the owner's words, relayed verbatim with the EST time, that name the path or a list that names
  it.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: What is deleted in one wave? → A: Only files that are emptied, unprotected, owner-approved by path and whose every
  reader is re-pointed in the same change; anything failing one condition stays and is listed with its reason.
- Q: Does one owner answer cover many files? → A: Yes, when the relayed words name a list that names each path (for
  example "approve deletion list D1 at sha X"); a general "go ahead" with no list does not count.
- Q: What if the counts are still too high after every approved deletion? → A: The wave records the counts honestly and
  lists the remaining files; it never deletes an unapproved or protected file to reach the target.
- Q: Who deletes and commits? → A: The research lead, in its worktree, in one scoped commit per wave; engineering-owned
  readers are re-pointed by engineering in the paired gated change (MG-1099 and its amendments); research never edits
  engineering files.
- Q: Is the governance/docs ctest run here? → A: Yes, after each wave, only through the build token at below-normal
  priority by the research lead; this feature's agents run no ctest now.
- Q: What if a file's only open reader is engineering-owned and the paired engineering change has not landed? → A: The
  file stays and is listed "waiting on engineering re-point" with the MG id; it joins a later wave.
- Q: Where are wave records written? → A: As dated sections appended to the protocol file's Waves part (one section per
  wave), so one file holds the fixed protocol and every wave record.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Deletion protocol fixed before any deletion (Priority: P1)

**Why this priority**: the rules for what may be deleted must exist before any wave, so no wave is fitted to the result.

**Independent Test**: The protocol file states the five deletion conditions, the protected classes, the count rule, the
approval record format and an empty deletion list with its columns.

**Acceptance Scenarios**:

1. **Given** the protocol file, **Then** it names each predecessor and the condition for it to count as met.
2. **Given** the deletion list shell, **Then** each row has: path, RP-189 class and action, RP-223 wave record, readers
   and their re-point, approval reference, decision (delete or stay) and reason.
3. **Given** the protocol, **Then** it says protected files are never on the deletion list and no archive copy is made.

### User Story 2 - Deletion waves after X06 (Priority: P2)

**Independent Test**: After each wave, the record shows the deleted paths, the counts before and after, 0 dangling
readers, 0 protected files removed, 0 archive copies, and the governance/docs ctest result.

**Acceptance Scenarios**:

1. **Given** a file without per-path approval, **When** a wave runs, **Then** it stays and is listed "not approved".
2. **Given** a deleted file, **Then** every reader found by the RP-189 rule is re-pointed in the same change or the
   paired engineering change, and no reader is left naming it.
3. **Given** the last wave, **Then** research count ≤ 19 and total < 40, or the shortfall is reported with the files
   left and why.

### Edge Cases

- A file that gains a new reader after RP-189: the reader search is re-run on the wave commit; the new reader is
  re-pointed or the file stays.
- A protected file found in an emptied list by mistake: it is removed from the list, never deleted, and the mistake is
  noted.
- A frozen record that names a deleted path: the record is not edited; the path resolves by commit sha through the
  locator table in `docs/lab/paper/README.md` (owner decision 5 of the decision packet).
- A file under `out/` or a holdout path: never in scope, never listed or searched.
- Engineering reader not yet re-pointed: the file stays, listed "waiting on engineering re-point" with the MG id.
- Spec files: they have one home (`specs/NNN-…`); none is copied, and `specs/` is not in this cut.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The protocol MUST be one research file, `docs/lab/research-review-audit/after-t6/rp194-document-cut.md`,
  committed by the research lead before the first deletion; each wave record cites its commit sha.
- **FR-002**: A file MAY be deleted only if all five hold: (a) X06 is recorded, (b) it is emptied, (c) it is not
  protected, (d) it has per-path approval, (e) every reader is re-pointed in the same change or the paired engineering
  change.
- **FR-003**: The deletion list MUST be built from the RP-189 inventory at a named commit and the RP-223 wave records;
  every row carries the columns of User Story 1.
- **FR-004**: Protected files (registered, frozen, parked, owner rule list) MUST never appear as "delete"; the wave
  check counts them before and after and the counts MUST be equal.
- **FR-005**: No archive copy of a non-parked file MAY be created; deleted content is reached through git history by
  commit sha.
- **FR-006**: Counts MUST use the owner's counting rule and be reported as pages, files and protected files before and
  after each wave (steer §11.10 Q7, honest count); the engineering check B16 (MG-1126) is used once it exists, and a
  manual count by `git ls-files` otherwise.
- **FR-007**: After each wave the governance/docs ctest MUST pass, run by the research lead through the build token;
  a failure stops the wave; it is fixed by a new commit or the wave is undone by `git revert` of the wave commit (never
  a force push or history rewrite), and the next wave waits until the check passes.
- **FR-008**: Research MUST NOT edit engineering-owned files, frozen or registered files, `tools/`, `scripts/`, `src/`
  or `tests/`; engineering readers go to engineering as a paired task.
- **FR-009**: The protocol and records MUST be in plain English; checks are described in words or as fixed-string
  searches, with no regex pattern.
- **FR-010**: The fixed part of the protocol MUST NOT be edited after its commit; a change is a dated deviation note
  under it, and the original text stays.
- **FR-011**: Before each wave is recorded, research MUST sign a record-survival list at the wave commit: every
  protected file and research record (paper ledger, rulings files, frozen protocols, the `tools/ledger/repath.cpp`
  registration paths, deviation items) with its sha256 before and after, all equal (R19-37 research acceptance, b103
  §5.2). This feature reads rulings files only for their hash, never their content.

### Key Entities

- **Deletion row**: path, class, action, wave record, readers and re-points, approval reference, decision, reason.
- **Wave record**: wave id, commit sha, rows, counts before and after, protected count check, archive-copy check, ctest
  result.

## Success Criteria *(mandatory)*

- **SC-001**: 0 deletions before X06 and before the protocol's commit.
- **SC-002**: After the last wave, research count ≤ 19 and total < 40, or a reported shortfall with every remaining
  file and its reason.
- **SC-003**: 0 protected files removed; 0 archive copies; 0 readers left naming a deleted path.
- **SC-004**: 100% of deleted paths have a per-path approval reference.
- **SC-005**: 100% of protected files and research records on the record-survival list have equal sha256 before
  and after each wave.

## Assumptions

- RP-189's inventory and map and RP-223's wave records are the inputs; until they exist the deletion list stays empty.
- Owner decisions of 2026-12-09 in doc-cut-decision-packet.md ("Accept all recommended") hold.
- Times EST. No money, provider call, build or binary is used by this feature.
