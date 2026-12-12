# Feature Specification: MG-1121 Paper merge by research's map (F43-D0)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for the start condition)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1121 (F43-D0) Paper merge by research's map. Source: round8-plan.md #### MG-1121 and count-record.md section 12 id D0. Scope: research performs the merge of research-owned text by its map (research map e34ec8af3: 562 -> 19; 527 into topics, 7 records, 28 deleted); engineering only lands it through gates once D1-D6 (MG-1115..MG-1120) are done for the files they block; v2/equivalence-checklist.md content goes to engineering's testing volume (MG-1114), not topic 5. Also needs X06 and research's closing verdict. Owner 2026-12-10 09:26 EST: 'researches merge plan, but dont lose the assertion outline'. Start: X06. Acceptance: research's final set present (19); assertionoutline.md kept whole (20 claims, 80 reasons, every E-line; census of claim ids, reason ids and evidence keys with locators identical before and after; any reshaping refused without a separate owner decision); the 8 records and deviations.md byte-unchanged (append-only rows excepted); hash-pinned working files deleted only after X06 plus amendment 11 a, each with a locator row whose sha256 at the recorded commit matches the recorded pin; the spec names the tests for each."

## Context

- Research's merge map (`docs/lab/research-review-audit/agents-1210/a9-paper-merge-map.md` on `research/paper`, at e34ec8af3, checked at 549c5d1ad) gives each of the 562 tracked files under `docs/lab/paper` one target: 527 merge into the 10 in-folder topic files, 7 stay as byte-preserved records, 28 are deleted with history in git.
- Research's final set is 19: 11 topic files (`README.md`, `manuscript.md`, `technical-report.md`, `assertionoutline.md`, `experiments.md`, `deviations.md`, `sources.md`, `reviews.md`, `candidate-studies.md`, `findings-backlog.md`, `../songwriter-guide.md`) and 8 records (`../round6/experiments-r6.md`, `v2/deviation-log.md`, `v2/decision-rules.md`, `v2/rp031-protocol.md`, `v2/paid-supplement-draft.md`, `v2/paid-supplement-row-draft.md`, `v2/rp031-stage1-commands.md`, `preregistration.json`; the 400 USD study protocol takes the 8th slot when written and `preregistration.json` then leaves after X06 with its bytes at a named commit).
- `assertionoutline.md` today holds 20 claim sections (`## C..`), 80 reason sections (`### C..-R.`) and 392 evidence lines (`- E<n>: [citekey] <locator>: <finding>`), counted on this branch's base; the census is taken again on the merge's base commit.
- Research owns `docs/lab/paper`; engineering does not author its text. This feature is engineering's landing of research's merge commits: the checks, gates and records.
- The engineering readers that block the merge are handled by MG-1115 (reproduction rules), MG-1116 (citations), MG-1117 (style bands), MG-1118 (X1 briefs), MG-1119 (X8 results) and MG-1120 (manuscript readers).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, a reversible agent decision reported in the hand-back.

- Q: How many of the 19 live under `docs/lab/paper`? → A: 17. `../songwriter-guide.md` (`docs/lab/songwriter-guide.md`) and `../round6/experiments-r6.md` (`docs/lab/round6/experiments-r6.md`) are outside it. The final-set check requires the 17 to be the only tracked files under `docs/lab/paper` and the 2 others to exist at their paths.
- Q: Which 8 records does the byte check cover while the 400 USD study protocol is not yet written? → A: The 8 named in Context, `preregistration.json` included. When research writes the protocol, the record list fixture changes in a later id (protocol in, `preregistration.json` out after X06 with its bytes at a named commit); this feature does not anticipate it.
- Q: Is a renumbered E-line (same content, new E-number) a census difference? → A: Yes. The key is (claim id, reason id, E-number, citation key, locator); any renumbering is a reshape and needs the owner's separate decision, as the plan says.
- Q: Is the finding text after the locator part of the census? → A: No. Only the keys and locators are compared (the plan's "claim ids, reason ids and evidence keys with locators"); wording edits of a finding are research's to make. A deleted or added E-line is still caught by its key.
- Q: Where do the census and final-set fixtures live, and from which commit are they taken? → A: `tests/fixtures/r8_paper_merge/outline-census.tsv` and `final-set.txt`, both `-text` in the attributes file, written from the merge's base commit (the last commit before research's first merge commit lands) and named in their header line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The assertion outline survives whole (Priority: P1)

The owner's one condition: "dont lose the assertion outline".

**Independent Test**: compute the outline census on the base commit and on the merge commit; compare.

**Acceptance Scenarios**:

1. **Given** the merge commit, **When** the outline census runs, **Then** the sets of claim ids, reason ids and evidence keys (claim id, reason id, E-number, citation key, locator) equal the base commit's sets exactly (20, 80, and the base's E-line count).
2. **Given** a planted merge that drops one E-line, renames a reason id, or changes a locator, **When** the census runs, **Then** it fails naming the missing or changed key.

---

### User Story 2 - Research's final set is present and the records are untouched (Priority: P1)

**Independent Test**: list `docs/lab/paper` (plus the two outside paths) on the merge commit and hash the records.

**Acceptance Scenarios**:

1. **Given** the merge commit, **When** the final-set check runs, **Then** the 17 paper paths are the only tracked files under `docs/lab/paper` and the 2 outside paths exist (19 in all, none missing).
2. **Given** the 8 records and `deviations.md`, **When** their bytes are compared with the base commit, **Then** each record is byte-identical and `deviations.md` differs only by appended rows (the base bytes are a prefix of the new bytes).

---

### User Story 3 - Hash-pinned working files leave only through locator rows (Priority: P1)

**Independent Test**: for each deleted hash-pinned working file, resolve its locator row from git objects.

**Acceptance Scenarios**:

1. **Given** a deleted file that a hash pin names, **When** the locator verifier runs, **Then** its row (path, last commit, blob id, sha256, new home) resolves: the blob exists at that commit and its sha256 equals the recorded pin.
2. **Given** X06 or amendment 11 a not yet recorded, **When** a hash-pinned working file is deleted, **Then** the landing is refused (the file stays and counts).

---

### User Story 4 - Engineering lands it only after its blockers (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a merge commit that removes a file one of MG-1115..MG-1120 still reads, **When** the lead lands it, **Then** it is held until that feature is recorded pass; files with no engineering reader land without waiting.
2. **Given** `v2/equivalence-checklist.md`, **When** it is merged, **Then** its content lands in the MG-1114 testing volume, not topic 5.

### Edge Cases

- Research adds paper files after the map (7 already added after count record 1): each needs a map row from research before landing; an unmapped file blocks the merge commit that would leave it unhandled.
- An outline change that research proposes (new claim, reshaped reasons) is refused by the census and needs a separate owner decision recorded before it lands.
- The merge touches `docs/lab/paper/deviations.md` (a registration path in `tools/ledger/repath.cpp`): only appended rows are allowed; the path stays.
- Readers outside engineering's six (for example a governance check that greps `docs/lab/paper/`) found at landing: the landing stops and a new Round 8 id is opened (cycle-time rule 8), not a reopen.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Research performs the merge on its branch; engineering MUST NOT author paper text, and lands research's commits through batch gates only.
- **FR-002**: A new repository check MUST compute the outline census (claim ids, reason ids, evidence keys with citation key and locator) of `docs/lab/paper/assertionoutline.md` and compare it with a census file recorded from the base commit; any difference fails.
- **FR-003**: A new repository check MUST confirm the final paper set from a committed list of research's 19 paths: the 17 under `docs/lab/paper` are the only tracked files there, and the 2 outside paths exist.
- **FR-004**: The 8 records MUST be byte-identical to the base commit; `deviations.md` MUST have the base bytes as a prefix.
- **FR-005**: A hash-pinned working file MUST be deleted only after X06 and amendment 11 a are recorded, and only with a locator row that the MG-1123 locator verifier resolves from git objects.
- **FR-006**: A merge commit MUST NOT land while it removes a path that MG-1115..MG-1120 list as read, until that feature is recorded pass.
- **FR-007**: `v2/equivalence-checklist.md` content MUST go to the MG-1114 testing volume.
- **FR-008**: The landing MUST follow the holdout rule: no path under `out/r6-holdout` or any holdout folder is listed, read or hashed, and every name list is filtered through `grep -iv holdout`.
- **FR-009**: The spec and tasks MUST name the test for each acceptance item.
- **FR-010**: The merge lands in several waves. The outline census, the record-hash and `deviations.md` prefix checks MUST pass on every wave; the final-set check (exactly 17 tracked files under `docs/lab/paper`) applies from research's last wave on and is not run before it (registered disabled until then).

### Test map

| Acceptance item | Test |
|---|---|
| Outline kept whole (SC-001) | new `governance.r8_outline_census` (`mg_repo_check outline-census`, with planted drop, rename and locator cases) |
| Final set of 19 (SC-002) | new `governance.r8_paper_final_set` (`mg_repo_check paper-final-set`) |
| Records byte-unchanged (SC-003) | `governance.r8_paper_final_set` record-hash step; `mg_ledger registration-unchanged` for `deviations.md` |
| Locator rows (SC-004) | MG-1123's locator verifier test (`governance.r8_locator_rows`) over the paper rows |
| Blockers respected (SC-005) | lead landing checklist in the implement record; the six features' reader tests (`governance.r8_reproduce_rules_readers`, `governance.r8_citations_readers`, `governance.r8_style_band_pinned`, `regression.x1_census_negative`, `governance.r6_corpus_census`, `governance.r8_manuscript_markers`) green on the landing commit |

### Key Entities

- **Outline census**: sorted rows `claim, reason, E-number, citekey, locator` from the base commit, committed as `tests/fixtures/r8_paper_merge/outline-census.tsv`; finding text is not part of the key.
- **Final-set list**: the 19 research paths, committed as `tests/fixtures/r8_paper_merge/final-set.txt` from research's map.
- **Locator row**: path, last commit, blob id, sha256, new home (shared with MG-1123).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 census differences; 3 of 3 planted outline defects caught.
- **SC-002**: 19 of 19 paths present (17 under `docs/lab/paper`, 2 outside); 0 other tracked files under `docs/lab/paper`.
- **SC-003**: 8 of 8 records byte-identical; `deviations.md` prefix-equal.
- **SC-004**: every deleted hash-pinned file has 1 resolving locator row.
- **SC-005**: 0 landed removals of a path a still-open D1-D6 feature reads.

## Assumptions

- X06, research's closing verdict and amendment 11 a are outside this repository's ledger; the lead records their dates in the implement record.
- MG-1123 provides the locator verifier; if it lands later, hash-pinned working files stay until it does.
- Ledger binding and status for Round 8 ids live on `round8/integ`; this spec edits no ledger.
