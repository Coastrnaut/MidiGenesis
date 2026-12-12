# Feature Specification: MG-1099 Documentation consolidation below 40 docs (zero-deletion pilot)

**Feature Branch**: `round8/mg-1099-docs-pilot`

**Created**: 2026-12-10

**Status**: Draft (pilot scope: specify, clarify, plan, checklist, tasks, analyze only; no implement, no converge)

**Input**: User description: "MG-1099 (F43-a) Documentation consolidation below 40 docs: zero-deletion pilot. Source: round8-plan.md #### MG-1099, round8-master-plan.md R8F43, the section 8 documentation rule and R8F43-AC06, steer.md 11.10 (at 3294afcef) Q7 (one manual, honest count), Q8 (zero-deletion pilot, then reader migration, then small retirement waves), Q10 (plan now, deletion only after X06 plus per-path approval). PM steer 2026-12-10: this run produces only the design: the honest current documentation count under the plan's counting rule and a per-path disposition list (keep / merge into X / retire / generated / out of count, with reason and owner), applied to nothing. No document is deleted, moved, retired or edited by this feature; any later deletion, move or retirement only after X06 and per-path owner approval. Registration/deviation files, frozen records, pinned docs, gated specs, the paper and docs/lab/pdf are always keep, untouched."

## Context

- Round 8 plan row MG-1099 (F43-a): "deletions under docs/ and docs/lab/ to fewer than 40 docs (deleted, not archived; registration files only on the owner's go)", start X06, acceptance R8F43-AC06.
- Round 8 master plan, section 8 documentation rule: a conservative union count of every tracked file under `docs/` plus active documentation anywhere (root README, CLAUDE.md, contribution guide, constitution, legal notices, ordinary test prose, spec records on the merge candidate); tool configuration under `.specify/` and `.claude/` only as approved exceptions; unknown classification fails; a planted 40th file and moved or disguised prose are negatives; hard maximum 39.
- Owner decision 2026-12-09 (PM session, verbatim "Also count tool READMEs", recorded by research in `doc-count-40.md` and `doc-cut-decision-packet.md` on `research/paper`): option 2, so test, script and example READMEs count; `specs/`, test fixtures and tool config are excluded; the hard cap is 39 and replaces the plan's "12-14 total". Research's consolidation MAP and decision packet already give the research-side dispositions (packet case: 34 planned documents).
- R8F43-AC06 (Consolidation): old navigation and steering duplicates are mapped before anything is pruned; the expected outcome is single canonical instructions plus history references; missing critical content blocks; the evidence is the map.
- steer.md 11.10 (owner answers 2026-12-09, about 21:35 EST): Q7 one canonical manual tree and an honest count (actual page, file and protected counts reported); Q8 zero-deletion pilot first, then reader migration, then small retirement waves; Q10 planning only now, deletion only after X06 plus per-path owner approval; Q6 historical spec folders retire only in signed waves after X06 and a separate amendment.
- PM steer 2026-12-10 (relayed by the lead): six skills only (specify, clarify, plan, checklist, tasks, analyze); no implement, no converge.

## Clarifications

### Session 2026-12-10

Autonomous run (CLAUDE.md "never stop a run to ask"): each question was answered with the recommended option as a reversible agent decision, reported to the lead in the hand-back.

- Q: What is the unit the headline count counts: a file, or a document folder? → A: A tracked file. The master-plan union counts every tracked file under `docs/` and every in-scope prose file elsewhere; spec records count file by file in the spec-inclusive union figure (not in the owner-rule headline, see the plan-phase correction below), while the disposition list may group them one row per spec folder (FR-004).
- Q: Which commit is the count recorded on? → A: The branch base, `origin/round8/integ` at 597bcf91886d61584134c2e1132257e5e3b81704 (the commit this branch was cut from); the record names it.
- Q: How is a Markdown or text file outside `docs/` and `specs/` decided to be prose (in count) or a machine input (out of count)? → A: By a written path rule: README/SOURCE/NOTES-style files and top-level prose files are prose; files under fixture, planted, expected, golden, recorded or data folders, or read by a test as input, are machine resources; anything matching neither rule is "unknown" (FR-008).
- Q: Who decides a disposition for a research-owned path? → A: The pilot only proposes. Rows under research-owned paths carry owner "research" and are marked "proposal, research to confirm"; engineering never decides research's documents, and the owner approves every retirement per path after X06.
- Q: Does the headline count include non-prose tracked files under `docs/` (JSON, CSV, images, scripts)? → A: Yes, under the master-plan union rule (every tracked file under `docs/`); the Q7 measure reports prose files separately so both readings are visible.
- Plan-phase correction (2026-12-10, found while researching the plan): the owner already settled the counting rule on 2026-12-09 ("Also count tool READMEs", recorded in `docs/lab/research-review-audit/doc-count-40.md` and `doc-cut-decision-packet.md` on `research/paper` at 886e186f3): spec records, test fixtures and tool configuration are excluded, test/script/example READMEs count, cap 39. FR-001/FR-002 now use that owner rule for the headline and report the spec-inclusive union beside it; the first clarification (file as unit, spec folders as rows) stands.

### Session 2026-12-10 (owner answers, PM session, 09:26 EST, relayed verbatim by the lead)

The owner answered the five open decisions of count record 1 section 5. These are owner decisions, not agent defaults.

- Q: Do the 771 protected files (553 paper, 122 ledger-cited, 58 pinned run inputs, 25 frozen records, 8 registration, 5 legal) count toward the cap of 39? → A: "Count them". They stay in the owner-rule count. They leave the count only by being folded under CLAUDE.md's historical-record rule: after X06, an explicit owner amendment, each file's exact commit, path and bytes kept verifiable, and an archive tag authorized separately. Registration files are not folded by that rule (FR-016).
- Q: How are the 553 paper files reduced? → A: "researches merge plan, but dont lose the assertion outline". Research's merge plan (`doc-cut-decision-packet.md`, `lab-consolidation-map.md`, `consolidation-map-addendum.md` on `research/paper`, recommended answers accepted by the owner on 2026-12-09) governs; the AssertionOutline (every claim, its reasons, each reason's verified evidence, and the per-claim reasons-and-evidence structure) must survive the merge complete (FR-017).
- Q: Do the 164 generated files count? → A: "Count after fixing (Recommended)": they are moved out of `docs/` (generators write elsewhere), then the count is taken (FR-018).
- Q: Do the 171 prose files read by code or tests count? → A: "Count after fixing (Recommended)": their readers move first, then the files move out of `docs/` (machine-read text becomes a resource; human prose merges into the manual), then the count is taken (FR-018).
- Q: Do the 45 test READMEs count? → A: "Count after fixing (Recommended)": they are folded into the manual (one testing volume), then the count is taken (FR-018).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Honest documentation count (Priority: P1)

The owner and the PM need to know, from the repository as it stands, how many documents count toward the "fewer than 40 docs" target, so they can judge how far the cut is and whether the target is realistic, without anyone guessing or quoting an old figure.

**Why this priority**: every later decision (what to merge, what to retire, whether the cap needs redefinition) depends on an honest baseline. The 11.8 review found the earlier "34 planned / under 40" figure was a historical policy reference, not a current count.

**Independent Test**: re-run the recorded counting procedure on the recorded commit and get the same totals and the same per-class subtotals.

**Acceptance Scenarios**:

1. **Given** the recorded source commit, **When** a reviewer re-runs the recorded counting procedure, **Then** the headline total and every per-class subtotal match the recorded figures exactly.
2. **Given** the count report, **When** the reviewer reads it, **Then** it states the counting rule used (the owner rule of FR-001), the spec-inclusive union beside it, the number of documents that count, the number outside the count by reason, the protected count, and separately the steer 11.10 Q7 measure (standalone maintained prose documents outside a canonical manual).
3. **Given** a path in scope whose class cannot be determined by the rule, **When** the count is produced, **Then** it is reported as "unknown" and the count is marked incomplete rather than silently placed in a class.

---

### User Story 2 - Per-path disposition list, applied to nothing (Priority: P1)

The owner needs one list giving, for every path in the counting scope, a proposed disposition (keep, merge into a named target, retire, generated, out of count), the reason and the responsible owner (engineering, research, PM or owner), so that later retirement waves can be approved path by path after X06.

**Why this priority**: R8F43-AC06 makes the map the evidence; nothing can be pruned before the map exists and is reviewed.

**Independent Test**: check that every in-scope path appears exactly once in the list, every row has a disposition from the allowed set plus a reason and an owner, and every protected path is "keep, untouched".

**Acceptance Scenarios**:

1. **Given** the disposition list and the recorded commit's file list, **When** a reviewer compares them, **Then** each in-scope path occurs exactly once and no path outside the scope appears.
2. **Given** a row with disposition "merge into X", **When** the reviewer reads it, **Then** X names one existing or planned canonical target (for example a named MG-1100 final document) and the reason states what content moves.
3. **Given** a registration or deviation file, frozen record, pinned document, gated spec record, paper file or file under `docs/lab/pdf`, **When** its row is read, **Then** the disposition is "keep, untouched" and no later wave of this feature may change it.
4. **Given** the feature's branch after all six skills, **When** a reviewer diffs it against its base, **Then** no file outside the feature's own `specs/1099-…` folder has been added, deleted, moved or edited.

---

### User Story 3 - Path to the cap, staged after X06 (Priority: P2)

The owner needs to see whether the proposed dispositions, if later approved, would bring the counted total below 40, and what the remaining gap is, so that a cap redefinition (steer 11.10 Q7) or more merges can be decided with numbers.

**Why this priority**: useful for the decision, but the pilot itself changes nothing.

**Independent Test**: starting from the recorded 2,898, apply the owner's answers of 2026-12-10 group by group (protected, paper per research, generated moved out, code-read prose moved out, test READMEs folded, retire and merge rows); the projected total, its arithmetic per group and the gap to 39 are stated and reproducible from the lists.

**Acceptance Scenarios**:

1. **Given** the disposition list and the owner's answers, **When** the projection is computed, **Then** the projected total is stated with one arithmetic line per group, the earliest stage at which each group can be applied (Round 8 on main, or after X06), and the gap to the hard maximum of 39.
2. **Given** protected paths that stay in count ("Count them"), **When** the projection reaches or exceeds 39, **Then** the report says so plainly, gives the exact residual, and names what decides it (which owner words, which feature's volume count), instead of hiding the excess by reclassification.
3. **Given** the protected set, **When** the report is read, **Then** it lists step by step what is needed after X06 to fold it, and gives the amendment wording that needs the owner's words (text only; CLAUDE.md is not edited by this feature).
4. **Given** the deletion scope of the Round 8 row, **When** the report is read, **Then** it recommends a split into ids (this zero-deletion count and plan, plus later ids for the moves, folds and merges), each with scope, predecessors and acceptance; ids are allocated by the lead, not by this feature.

### Edge Cases

- A Markdown file that is a machine input (test fixture, planted case, golden expectation) rather than prose: classified "out of count, machine resource" with its reason; a prose file disguised as a fixture is a negative the later check must catch.
- A file under `docs/` that is not prose (JSON register, CSV, images, data): still inside the union scope of the master-plan rule (every tracked file under `docs/`), so it is counted under that rule and given a disposition; the Q7 measure lists it separately as non-prose.
- A document that is both generated and checked in (generated references): disposition "generated", with the generator named; it stays in the union count until the generator stops writing it.
- A path that one rule protects (for example a pinned doc) and another would retire (for example a navigation duplicate): protection wins; the row is "keep, untouched" and the conflict is noted.
- Paths cited by the Round 8 plan or `steer.md` but not tracked at the recorded commit (they live on other branches): listed in the count record as missing from the count, to be given rows in the next record once merged.
- Files that change on the branch base while the pilot runs: the count is tied to one recorded commit; a re-count on a later commit is a new record, not an edit.
- Paths under `out/` and the sealed holdout: never in scope, never listed, never read.
- `docs/lab/pdf`: not tracked in this repository (kept in the private MG-doc copy); recorded as protected and out of the tracked count, never read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The feature MUST record the counting rule as the Round 8 master plan section 8 union, narrowed by the owner's decision of 2026-12-09 ("Also count tool READMEs", option 2 of research's doc-count-40.md, relayed by the PM): every tracked file under `docs/` of any type, the root README, CLAUDE.md, contribution guide and licence, the constitution, and test, script and example READMEs count; `specs/` (removed from main before merge, OD-R8-5, and retired only in Q6 waves), test fixtures and tool configuration, skills and templates under `.specify/` and `.claude/` do not; hard cap 39. This is the "owner rule" and gives the headline.
- **FR-002**: The feature MUST produce the honest current count under the owner rule on one recorded commit of the branch base, with the headline total, per-class subtotals, the out-of-count total by reason and the protected total, and MUST report beside it the master-plan union that still includes spec records (the count before OD-R8-5 takes effect).
- **FR-003**: The feature MUST also report the steer 11.10 Q7 measures: standalone maintained prose documents outside a canonical manual (no manual exists yet, so this is stated as such), total tracked files, and protected files, each as a separate figure.
- **FR-004**: The feature MUST produce a per-path disposition list covering every in-scope path exactly once, each row with a disposition from {keep, keep untouched (protected), merge into <target>, retire, generated, out of count, or unknown under FR-008}, a reason and an owner from {engineering, research, PM, owner}. Spec records under `specs/` MAY be listed one row per feature folder (the folder is the unit of the Q6 signed waves), with the folder's file count.
- **FR-005**: The feature MUST mark every registration or deviation file, frozen record, pinned document, gated spec record, paper file and `docs/lab/pdf` entry as "keep untouched (protected)" (a pinned document is a `docs/` path named in `.autonomy/ledger.json` as recorded evidence or a check, or a pinned RC1 run input under `docs/lab/round6/` or `docs/lab/engineering/protocol/`), and MUST name the source of each protection (for example the registration path list, a freeze record, a pin, a ledger gate).
- **FR-006**: The feature MUST NOT delete, move, rename, retire or edit any document or any other file outside its own spec folder; every disposition is a proposal applied to nothing.
- **FR-007**: The spec, plan and disposition list MUST state that any later deletion, move or retirement happens only after X06 and only with the owner's per-path approval, through small waves after reader migration (steer 11.10 Q8/Q10), and that spec folder retirement additionally needs the Q6 amendment and signed waves.
- **FR-008**: Any in-scope path the rule cannot classify MUST be reported as "unknown"; a non-zero unknown count makes the count incomplete and MUST be stated, never resolved silently.
- **FR-009**: The feature MUST state the projected owner-rule total under the owner's answers of 2026-12-10, with one arithmetic line per group (protected, paper after research's merge, generated moved out, code-read prose moved out after readers move, test READMEs folded, retire and merge rows, the documents that replace them), and the gap to the hard maximum of 39; if 39 is not reached with headroom it MUST give the exact residual and what decides it.
- **FR-016**: Protected files count ("Count them"). The feature MUST list the steps needed after X06 to fold the protected set (readers migrated first, a locator of exact commit, path and bytes with a check that resolves each row from git objects, an archive tag authorized separately, owner approval per path, signed waves, unresolved or live-pinned files stay) and MUST state that registration files (the `tools/ledger/repath.cpp` list including `paper/deviations.md`, every tracked `*frozen.json` and the paths they name) are not folded by that rule: they stay byte-unchanged at their paths and count. It MUST give the amendment wording that needs the owner's words, as text only.
- **FR-017**: The paper is reduced by research's merge plan (the paper-side merge map at `research/paper` e34ec8af3: 562 -> 19, `assertionoutline.md` kept whole). The feature MUST take research's planned research file count (with its arithmetic and commit) rather than its own paper rows, and MUST state as an acceptance condition of the later paper-merge id that the AssertionOutline survives complete: every claim, every reason of every claim and every verified evidence link present before the merge is present after it, with the claim-reason-evidence structure unchanged.
- **FR-018**: Generated files, code- or test-read prose and test READMEs count after fixing: the projection removes them from `docs/` only by the fix the owner chose (generators write outside `docs/`; readers move first, then machine-read text becomes a resource outside `docs/` and human prose merges into the manual; test READMEs fold into one manual testing volume). Prose moved into a data folder without a machine reader still counts (no disguised-prose loophole).
- **FR-019**: The feature MUST recommend a split of the Round 8 row's deletion scope into ids (MG-1099 as the zero-deletion count and plan, later ids for each kind of move, fold and merge), each with scope, predecessors and acceptance. It allocates no id and edits no ledger.
- **FR-010**: The counting procedure MUST be reproducible: it reads only the tracked file list of the recorded commit (no working-tree walk), never reads `out/` or the sealed holdout, makes no network connection, needs no product build, writes its working files only to a folder outside the repository, and is recorded so a reviewer can re-run it.
- **FR-012**: The count MUST be recorded on the branch base commit 597bcf91886d61584134c2e1132257e5e3b81704 (`origin/round8/integ` when the pilot started), with the tracked file as the counting unit.
- **FR-013**: Outside `docs/` and `specs/`, a file MUST be classed by a written path rule: under `tests/`, `README*`, `SOURCE*` and `NOTES*` files are prose and count, and every other in-scope file is a test input (out of count); `.github/` and `tools/*/data/` files are CI or tool data (out of count); `.claude/` and `.specify/` files other than the constitution are the tool-config exception (out of count); root, `scripts/` and `examples/` prose counts; anything else is "unknown".
- **FR-014**: Rows for research-owned paths MUST carry owner "research" and the note "proposal, research to confirm"; the pilot decides no research document's fate, and research's consolidation MAP and owner-approved decision packet override these proposals wherever they differ.
- **FR-015**: No path with a live reader (named by native, test, script or CI code) or cited by the Round 8 plan files or `steer.md` may be proposed for retire or merge; it is "keep" until its readers are migrated or the citing feature is recorded.
- **FR-011**: The feature MUST map navigation and steering duplicates (R8F43-AC06): for each group of overlapping instructions, the proposed single canonical target and the history references that stay, with any content that would be lost named as a blocker.

### Key Entities

- **Counting rule**: the scope definition and class rules that decide whether a tracked path counts as a document; versioned with the commit it was applied to.
- **Count record**: commit, rule version, headline total, per-class subtotals, out-of-count total by reason, protected total, unknown total, Q7 measures.
- **Disposition row**: path (or spec folder), class, proposed disposition, merge target if any, reason, owner, protection source if protected.
- **Protection source**: the record that makes a path untouchable (registration path list, deviation log, freeze record, pin, gated spec, paper ownership, private PDF store).
- **Projection group**: a set of in-count rows that one owner answer or one later id removes or replaces, with its file count, the arithmetic line, the earliest stage (Round 8 on main, or after X06) and the proposed id.
- **Duplicate group**: a set of paths carrying overlapping instructions or navigation, with the proposed canonical target and the history references kept.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A reviewer re-running the recorded counting procedure on the recorded commit gets the same headline total and the same per-class subtotals (0 differences).
- **SC-002**: 100% of in-scope paths appear exactly once in the disposition list; 0 rows lack a disposition, reason or owner; 0 unknown rows, or the count is explicitly marked incomplete.
- **SC-003**: 100% of protected paths (registration and deviation files, frozen records, pinned documents, gated spec records, paper files, `docs/lab/pdf`) carry "keep untouched (protected)" with a named protection source.
- **SC-004**: The branch diff against its base touches 0 files outside `specs/1099-mg-1099-documentation-consolidation-below-40-docs/`.
- **SC-005**: The projected owner-rule total under the owner's answers, each group's arithmetic line, the gap to 39 and the residual with its deciders are stated as numbers; the group lines sum from 2,898 to the projected total with 0 difference.
- **SC-007**: The report contains the post-X06 protected-set steps, the amendment text and the id split with scope, predecessors and acceptance for every proposed id; the AssertionOutline condition is in the paper-merge id's acceptance.
- **SC-006**: Every duplicate group of navigation or steering instructions names exactly one proposed canonical target.

## Assumptions

- The branch base is `origin/round8/integ` at 597bcf91886d61584134c2e1132257e5e3b81704; the count is recorded on that commit and a later count is a new record.
- The "plan's counting rule" is the Round 8 master plan section 8 union as narrowed by the owner on 2026-12-09 (FR-001, the owner rule); the spec-inclusive union and the steer 11.10 Q7 prose measure are reported beside it, and none of the three is merged into another.
- `docs/lab/pdf` is not tracked in this repository (it lives in the private MG-doc repository); it is protected and outside the tracked count.
- Owners: engineering for `docs/lab/engineering/**`, public `docs/` and engineering-side root files; research for the rest of `docs/lab/**` and the paper; PM for `steer.md` and coordination records; the owner for licence, constitution and CLAUDE.md-level instructions, and for every retirement approval.
- MG-1100 (F43-b, the 14 final documents) is the natural merge target family; its exact file names are not fixed yet, so merge targets name the MG-1100 topic (first song, composer, reference, engineering, research) where the file is not yet chosen.
- Ledger binding and status changes for this feature are done by the lead on `round8/integ` (ledger writes are serialized); this pilot does not edit any ledger.
- Manual pages count (conservative reading): each file of the manual tree, including the testing volume that receives the test READMEs, counts as one document under the owner rule; the steer 11.10 Q7 reading (standalone prose outside the manual, manual pages reported separately) is given beside it. Research's planning case of 9 engineering volumes (range 8-11) is used for the manual; the Round 8 row MG-1100 says "14 final files", and the two must be reconciled by MG-1100 (it decides whether 39 holds).
- The owner's answers of 2026-12-10 change no counting rule and no disposition row: count record 1 (commit 597bcf918, rule version 1, the two TSVs) stays as recorded; the answers change only the projection and the hand-off sections. Where research's map differs from a row of this pilot (for example `docs/lab/songwriter-guide.md`, which research keeps as paper file 11), research's map wins (FR-014) and the record notes it.
- The predecessors MG-1018, MG-1053, MG-1086 and MG-1087 are not required for the zero-deletion pilot because it changes no reader and no path; they remain predecessors of any later retirement wave.
