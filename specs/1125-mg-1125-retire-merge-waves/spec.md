# Feature Specification: MG-1125 Retire and merge waves (F43-F)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for X06, MG-1100 and MG-1113)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1125 (F43-F) Retire and merge waves. Source: round8-plan.md #### MG-1125 and count-record.md section 12 id F. Scope: 349 retire and 39 merge rows, steer.md, inventory-review.md, and rows for the 17 cited-untracked paths; needs X06. Dependencies MG-1100 (merge targets), MG-1113 (readers). Start: X06. Acceptance: owner approval per path; each wave a new count record; the spec names the tests for each."

## Context

- Count record 1 (MG-1099, commit 597bcf918, `disposition-list.tsv`) proposes:
  - **retire 349**: R19 closed-round history 274, R21 Round 6 evidence 1, R22 engineering records 10 (owner engineering), R23 steering history 4 and R27 research history 60 (owner research, "proposal, research to confirm").
  - **merge 39**: into CLAUDE.md 5 (`docs/lab/agents/{README, build-engineer, engineering-lead, project-manager, research-lead}.md`, R23), into MG-1100's composer guide 18 (R26), reference 11 (R18 2, R25 9), engineering guide 4 (R20 3 then retire, R22 1), research guide 1 (R26).
  - plus step 6: `docs/lab/engineering/steer.md` (R11; its operative rules go into CLAUDE.md) and `docs/lab/round8/inventory-review.md` (R17b prose) retired after X06 and after the items citing them are recorded.
- Section 6: 17 paths named by the Round 8 plan files or `steer.md` were not tracked at 597bcf918 (on `research/paper` and `chore/r8-living-backlog`, for example `docs/lab/engineering/backlog.md`); with any document added after 597bcf918 they need merge or retire rows in the next count record.
- Projection (section 9 step 5-6): 1,166 -> 778 -> 776. "Merge" and "retire" are proposals; each path needs its readers migrated, X06, and the owner's approval (section 1).
- Owner 2026-12-09 (RC1 exploratory, Round 8 budgets): documents are deleted, not archived; history stays in git.
- MG-1123 supplies `governance.r8_fold_readers`; MG-1126 supplies the permanent count check used for each new count record.

## Clarifications

### Session 2026-12-10

Autonomous run. Each answer below is the recommended option, recorded as a reversible agent decision and reported in the hand-back.

- Q: Where do the wave lists and approvals live? → A: In tracked files under `tests/fixtures/r8_waves/` (`wave-NN.tsv`, `-text`). They are not under specs/, so this spec's folder is never edited after its gate. A `.tsv` file is outside the document count. The approval column refers to an approval entry kept in the same folder's `approvals.tsv` (path, words verbatim, time EST, session, research confirmation).
- Q: How large is a wave? → A: At most 50 paths, all from one rule and one owner. This keeps each owner approval readable and each revert small. Merges into one target volume go in one wave.
- Q: Does a merge need proof that the content arrived? → A: The wave row names the target file and heading. `governance.r8_wave_rows` checks that the heading exists at the head. Whether the content is faithful is judged by the reviewer, not a byte check: merged prose is rewritten for its new volume (MG-1100). The reviewer's sign-off is the approval entry.
- Q: Which count tool writes each new record? → A: MG-1126's `mg_repo_check docs-count --record`. If this feature lands before MG-1126, the record is written with MG-1099's existing counting-rule tool and recounted by MG-1126 at the end.
- Q: What happens to the 17 cited-untracked paths if their branches never merge? → A: They get rows only if they are tracked at the record's commit. A path that never becomes tracked needs no row, and the record lists it as "not tracked".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A retired file leaves no reader and no lost record (Priority: P1)

**Independent Test**: build one retire wave on a branch and run the wave checks.

**Acceptance Scenarios**:

1. **Given** a retire wave, **When** `governance.r8_wave_rows` runs, **Then** every path in the wave is a retire row of the current count record (or a new row of the next record), absent at the head, approved by the owner, and listed with its last commit.
2. **Given** the wave, **When** `governance.r8_fold_readers` runs, **Then** no reader of any retired path remains.
3. **Given** a planted path that is not a retire row, or lacks an approval, **When** the check runs, **Then** it fails naming the path.

---

### User Story 2 - A merged file's content reaches its target (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a merge row, **When** its wave lands, **Then** the target (the named MG-1100 volume or CLAUDE.md section) exists at the head and the wave record names, for the path, the target file and heading the content went to.
2. **Given** a merge into CLAUDE.md, **When** it lands, **Then** the change touches only the engineering-owned sections (the research section changes only through the research session) and is a small commit touching CLAUDE.md alone.

---

### User Story 3 - Each wave is a new count record (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a landed wave, **When** the count tool runs on the wave commit, **Then** a new count record is written with the new total and the wave's rows; record 1 is never edited.
2. **Given** the 17 cited-untracked paths and any document added after 597bcf918, **When** the next record is written, **Then** each has a row (keep, merge or retire) with its rule.

### Edge Cases

- A row whose file still has a live reader: it stays out of the wave until MG-1113 or another reader migration moves the reader.
- R23 and R27 rows (research history): they need research's confirmation as well as the owner's approval; without it they stay.
- `rounds/post-experiments-sweep.md` retires only after the sweep closes (record 1 section 4).
- A file that is ledger-cited, registration, pinned or frozen is not a retire or merge row (it belongs to MG-1123 or MG-1124).
- A wave whose checks fail after the commit: revert commit, no count record, approvals kept for the retry.
- The holdout: no holdout path is listed or read; every name list is filtered with `grep -iv holdout`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Waves MUST start only after X06; merge waves also need their MG-1100 target written.
- **FR-002**: Each wave (at most 50 paths, one rule and one owner; file `tests/fixtures/r8_waves/wave-NN.tsv`, approvals in `approvals.tsv`) MUST list for every path: disposition (retire or merge), rule, owner approval (verbatim, time, session), last commit, and for merges the target file and heading.
- **FR-003**: A C++ check `mg_repo_check wave-rows` (CTest `governance.r8_wave_rows`) MUST verify each wave list against the current count record's disposition list and the head tree, with a planted-row self-test.
- **FR-004**: Before a path leaves, every reader MUST be migrated (`governance.r8_fold_readers` on the wave list).
- **FR-005**: Retired files MUST be deleted with `git rm` (no archive folder); their history stays in git.
- **FR-006**: Merges into CLAUDE.md MUST follow the section ownership rule (engineering sections by engineering; research section only by research) and land as small CLAUDE.md-only commits, in the daily amendment window between gates (throughput rule 4). A merge that changes an operative rule (for example `steer.md`'s rules or an agent runbook) quotes the owner's approval with its time in the commit message.
- **FR-007**: Research-owned rows (R23 steering history, R27) MUST carry research's confirmation as well as the owner's approval.
- **FR-008**: `steer.md` and `inventory-review.md` MUST retire only after X06 and after every item citing them is recorded; `steer.md`'s operative rules are merged into CLAUDE.md first.
- **FR-009**: Each wave MUST be followed by a new count record on the wave commit; record 1 is never edited.
- **FR-010**: The 17 cited-untracked paths that are tracked at the record's commit, and every document added after 597bcf918, MUST get rows in the next count record; untracked ones are listed as "not tracked".
- **FR-011**: A failed wave MUST be undone with a revert commit (no history rewrite).
- **FR-012**: The holdout rule MUST hold for every listing; the spec and tasks MUST name the test for each acceptance item.

### Test map

| Acceptance item | Test |
|---|---|
| Owner approval per path (SC-001) | `governance.r8_wave_rows` (approval field required; planted missing approval fails) |
| No reader left (SC-002) | `governance.r8_fold_readers` on each wave list |
| Merge targets exist (SC-003) | `governance.r8_wave_rows` (target file and heading present at the head) |
| New count record per wave (SC-004) | MG-1126's `governance.r8_docs_count` on the wave commit; record review in the implement notes |
| Rows for cited-untracked and added files (SC-005) | `governance.r8_wave_rows --record` (every counted path at the head has a row) |

### Key Entities

- **Wave list**: header `# wave <n> <retire|merge> <area>`; rows `path<TAB>disposition<TAB>rule<TAB>last commit<TAB>target<TAB>approval ref`.
- **Approval entry**: path, owner's words verbatim, time (EST), session; research confirmation for research rows.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 recorded owner approval per wave path; 0 paths leave without one.
- **SC-002**: 0 readers of any retired or merged path.
- **SC-003**: 39 of 39 merge rows (or every one landed) name an existing target heading.
- **SC-004**: 1 new count record per wave; total after all waves at or below the projection (776, adjusted by the next record's new rows).
- **SC-005**: every counted path at the head has a row in the latest record.

## Assumptions

- MG-1100 has written the composer guide, reference, engineering guide and research guide volumes.
- The counts (349, 39) are record 1's; the actual wave contents follow the latest record.
- Ledger binding for Round 8 lives on `round8/integ`; this spec edits no ledger.
