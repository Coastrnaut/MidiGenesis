# Consolidation map addendum: the unmapped files of `research-review-audit/`

Research, 2026-12-09 (EST). Plan only. This file moves, merges and deletes nothing. It extends
[lab-consolidation-map.md](lab-consolidation-map.md) section 2.8 and section 6.2 of
[rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md). Targets are the 11 files of that plan's section 6.1.
The actions follow the map's rules: merge (content moves, then the file is deleted), delete (history stays in git),
hand off (leaves the research set; engineering or the PM decides the details).

## 1. Inventory

`git ls-files docs/lab/research-review-audit` on `research/paper` at f0037281d: 84 tracked files.

- Named already: 41. Section 6.2 of the REV-06/16 plan names 32 (`rev01` x2, `rev02-source-audit.md`,
  `rev02-fixes-C01..C20.md`, `rev02-link-verdicts.csv`, the six edit/finding data files, `rev08-toulmin.json`, the plan
  itself). The map names 9 more (`rev09-evidence-separation.md` and `.csv`, `rev11-limitations-register.md`,
  `rev12-metric-validity.md`, `rev13-reproduction-plan.md`, `rev14-new-study-protocol-draft.md`,
  `rev15-artifact-manifest.md`, `rev18-reconciliation.md`, the map itself).
- [doc-cut-decision-packet.md](doc-cut-decision-packet.md) names `x06-research-closeout-checklist.md` and
  `rev14-new-study-protocol-draft.md` but gives no destination to any file of this folder.
- Not named: 43. This addendum maps them, plus itself (44 rows).

## 2. Frozen and registered records

Checks:
- `git grep -l -F <filename>` over every tracked path except `out/` and the file itself.
- The `tools/ledger/repath.cpp` registration list: `kRegistrationFixed` (6 paths), every tracked `*frozen.json` and the
  paths they name. No tracked `*frozen.json` names `research-review-audit`.
- The owner rule list of [doc-cut-decision-packet.md](doc-cut-decision-packet.md) section 0: `experiments-r6.md`,
  `frozen.json`, `multiplicity_registry.json`, `claim-table-rules.md`, `v2/decision-rules.md`, `deviations.md` (also
  on `origin/main`), `v2/deviation-log.md`, `v2/rp031-protocol.md`, `v2/paid-supplement-draft.md`. None names a file of
  this folder.
- Code readers (`tests/`, `tools/`, `scripts/`, `src/`, `cmake/`): none.
- Round 8 branches, read with `git grep <branch>` (no checkout): `round8/integ` names four of these files in its
  branch-local pending ledger (`.autonomy/ledger.json`, `ledger-append.json`), `round8-plan.md` and
  `planning/fold-register.md`. These are work inputs, not frozen records. They are noted in the table.

Result: **no file in this addendum is named by a frozen or registered record.** None needs the owner's words to be
deleted. Three files are cited by RC1 run or reproduction records that are not frozen (`v2/rp031-stage1-commands.md`,
`v2/rp031-report.md`, `v2/reproduction-C.md`); those citations resolve by commit SHA after a delete.

Every other citation below is inside the research set (`docs/lab/paper/*.md`, the claim JSONs and search logs under
`paper/evidence/literature/`, or this folder). Those files are themselves merged or rewritten in the cut. A delete
leaves a pointer (commit SHA) in the README locator table that doc-cut decision 5 proposes.

## 3. Table

Short names: README = `paper/README.md`, TR = `paper/technical-report.md`, AO = `paper/assertionoutline.md`,
CS = `paper/candidate-studies.md`, FB = `paper/findings-backlog.md`. Section numbers are those of the current files.

| File | Destination | Disposition | Named by a frozen record | Notes |
|---|---|---|---|---|
| `paper-readme-draft.md` | README | merge: becomes README (text between the rules replaces the file) | no | Waits for doc-cut decisions 4 and 5. Cited only by the X06 checklist. |
| `experiments-inventory-draft.md` | `paper/experiments.md` | merge: becomes the file body | no | `experiments.md` is read by tests; path unchanged. Fold in `experiments-discrepancies.md` fixes first. |
| `sources-md-draft.md` | `paper/sources.md` | merge: Part A becomes the method section of the renamed `SOURCES.md` | no | The design note (generator change for Round 8) goes to engineering as an FB entry, not to `sources.md`. |
| `rev14-candidate-studies.md` | CS | merge: becomes the register body of CS | no | Already cited by CS and `reviews.md` REV-14. Round 8 `F43` plan cites the `rev14` prefix. |
| `rc1-disclosure-register.md` | manuscript Table 11; TR §7 "RC1 entry detail" | merge | no | Short rows to Table 11, full per-entry caveats to TR §7. Fill only from verified results. |
| `rev11-fill-sheets.md` | TR §7 "RC1 entry detail"; `paper/experiments.md` (per-entry status) | merge once filled | no | 44 empty sheets now. Merge after the RC1 runs end. |
| `rev16-new-text.md` | manuscript (evidence-label table, Figure 1, Table 2, prior-art paragraph in Section 2) | merge | no | Insert at the split commit; then delete. |
| `rev10-fidelity-and-oracles.md` | TR §12 "Verification notes" (fidelity, oracles, controls); CS (study controls) | merge | no | Cited by CS, FB, `reviews.md`. Round 8 work uses the handoff file, not this one. |
| `rev04-x8-disclosure.md` | TR §6 "Results detail: offline audit and X8"; `reviews.md` REV-04 | merge | no | Wording already applied as REV-04 R01-R11 (see `rev06-manuscript-edits.md`). |
| `directness-disagreements.md` | `reviews.md` §4 "Follow-up audits"; AO (directness per link) | merge | no | Cited by `C07.json`, `C12.json` (claim data, merged into AO). |
| `uncounted-direct-ratings.md` | `reviews.md` §4; AO (directness per link) | merge | no | Ratings already in seven claim JSONs. |
| `rev09-narrowings.md` | `reviews.md` REV-09; AO (narrowed wording) | merge | no | Sentences already in the claim records. |
| `rev17-remaining-checks.md` | `reviews.md` REV-17; `paper/sources.md` (status of SCoRe, Tan, Angermeir) | merge | no | Cited by `C06.json`, `C11.json`. |
| `songwriter-guide-review.md` | `reviews.md` §4 | merge (findings and outcome) | no | 24 fixes; 23 applied, 1 skipped. |
| `track-c1-record-check.md` | `reviews.md` §4; README (RC1 closeout record) | merge | no | Cited by `v2/reproduction-C.md` (Track C record, not frozen). Resolves by SHA c094637f9. |
| `x06-research-closeout-checklist.md` | README (RC1 closeout record: sign-off, counts, locators) | merge at X06 | no | Cited by `v2/reproduction-C.md`, `reviews.md`, the packet. Keep until the X06 closeout ends. |
| `doc-cut-decision-packet.md` | README (closeout record: owner decisions and locator table); `reviews.md` §6 | merge after the owner rules | no | Decisions 1-7 are open. Do not delete before the owner answers. |
| `paper-package-manifest.md` | README (data, privacy and sharing rules; package contents) | merge | no | Cited by FB, `reviews.md`. |
| `lit-sweep-2026-12.md` | `paper/sources.md` (method: currency sweep, dates, counts) | merge | no | Cited by `search-log.jsonl` and seven `search-log-C##.jsonl` (data, merged into `sources.md`). |
| `lit-sweep-integration.md` | `paper/sources.md` (method); AO (links already in the claim JSONs) | merge | no | Cited by seven `C##.json` and search logs. |
| `r05-design-memo.md` | CS (kept and rejected designs, with reasons) | merge | no | Prepares owner decision O13. Update CS once O13 is answered. |
| `r08-novelty-prep.md` | CS (bounded novelty per design); `paper/sources.md` (query log counts, 22 works to read) | merge | no | Prep for gate P02. |
| `study400-readiness.md` | CS (readiness to P06) | merge | no | Live tracker; merge at P06 or when the study kit is settled. |
| `s9-s11-protocol-clauses.md` | CS, or the registered protocol file (doc-cut decision 6) | merge | no | Paste-ready clauses for P06. Not registered. |
| `rev10-round8-handoff.md` | engineering (Round 8 MG-1102, MG-1103, S-items); FB (summary row) | hand off | no (round8/integ pending ledger MG-1102/1103, `round8-plan.md`, `fold-register.md` name it; not frozen) | Delete only after those features pass and engineering repoints its plan. |
| `rev12-construct-checks.md` | engineering (Round 8 MG-1104..1106 input); TR §12 (summary of construct checks) | hand off | no (round8/integ pending ledger MG-1104..1106, `round8-plan.md`, `fold-register.md`; also cited by `v2/rp031-stage1-commands.md` and `v2/rp031-report.md`, RC1 run records, not frozen) | Same as above. The RC1 citations resolve by SHA (dd710290c). |
| `mg1106-port-rules-goldens.md` | engineering / Round 8 study kit (MG-1106 golden cases, 73) | hand off | no (round8/integ `fold-register.md`; not frozen) | Engineering moves the cases into the MG-1106 spec or `tests/`. |
| `mg1106-amendment-001.md` | engineering / Round 8 study kit (MG-1106 amendment) | hand off | no | Amends the file above; travels with it. |
| `s6-golden-cases.md` | engineering / Round 8 study kit (oracle goldens G01-G22) | hand off | no (round8/integ `fold-register.md`; not frozen) | Input for the independent oracles. |
| `g21d-key-profile.md` | engineering / Round 8 study kit (golden G21d) | hand off | no | Travels with `s6-golden-cases.md`. Source check summary goes to FB (unverified profile in `theory_reference.py`). |
| `goldens-second-pass.md` | engineering / Round 8 study kit (verification of S-6 and MG-1106 goldens); `reviews.md` §4 (one line) | hand off | no | The handoff asked for this pass before the goldens are pinned. |
| `rev15-fixture-scan.md` | engineering (fixture cleaning: absolute paths, handle, `xml.xsd` notice); README (privacy rules, one line) | hand off | no (round8/integ `fold-register.md`; not frozen) | Cited by FB, `reviews.md`, the package manifest. |
| `c05-c20-manuscript-edits.md` | `reviews.md` §4 (pointer) | delete with history pointer | no | Applied by the 2026-12-09 fix pass. |
| `manuscript-fix-pass-2026-12-09.md` | `reviews.md` §4 (one line: queues and commit) | delete with history pointer | no | Log of an applied pass. |
| `rev06-manuscript-edits.md` | `reviews.md` REV-06 (pointer) | delete with history pointer | no | Edits applied; cited by `reviews.md`, `rev17-delta-check.md`. |
| `rev16-split-map.md` | `reviews.md` REV-16 (pointer) | delete with history pointer | no | Delete after the split commit. Cited by TR; that citation resolves by SHA. |
| `technical-report-assembly.md` | `reviews.md` REV-16 (pointer) | delete with history pointer | no | Assembly log of the TR first draft. |
| `rev17-delta-check.md` | `reviews.md` REV-17 (pointer) | delete with history pointer | no | Fixes 1-11 applied. Cited by the REV-06/16 plan corrections. |
| `rev17-leftovers.md` | `reviews.md` REV-17 (pointer) | delete with history pointer | no | Applied in 1cb810f3d. Cited by `C17.json`. |
| `rev17-leftover-fixes.md` | `reviews.md` REV-17 (pointer) | delete with history pointer | no | Re-check of the applied text. Cited by `C17.json`. |
| `experiments-discrepancies.md` | `paper/experiments.md` (via the draft); `reviews.md` §4 (pointer) | delete with history pointer | no | Fixes are carried in the inventory draft and the fix pass. |
| `songwriter-guide-edits.md` | `reviews.md` §4 (pointer) | delete with history pointer | no | Applied to `songwriter-guide.md`. |
| `doc-count-40.md` | README (closeout record: before and after counts, pointer) | delete with history pointer | no | Measurement only; superseded by the counts at the cut. |
| `consolidation-map-addendum.md` (this file) | `reviews.md` (once the cut is done) | merge | no | Same rule as the map itself. |

## 4. Counts

| Disposition | Files |
|---|---:|
| Merge: becomes a final file (README, experiments, sources, candidate-studies) | 4 |
| Merge into a section of a final file (this file included) | 21 |
| Hand off to engineering or the Round 8 study kit | 8 |
| Delete with a history pointer | 11 |
| **Total in this addendum** | **44** |
| Named by a frozen or registered record | 0 |
| Named by a Round 8 work input (branch-local, not frozen) | 5 (`rev10-round8-handoff.md`, `rev12-construct-checks.md`, `mg1106-port-rules-goldens.md`, `s6-golden-cases.md`, `rev15-fixture-scan.md`) |
| Cited by an RC1 run or reproduction record that is not frozen | 3 (`rev12-construct-checks.md`, `track-c1-record-check.md`, `x06-research-closeout-checklist.md`) |

By destination (a file with two destinations counts under its first): README 5, `paper/experiments.md` 2,
`paper/sources.md` 3, CS 5, manuscript 2, TR 3, `reviews.md` 16, engineering or study kit 8.

With the 41 files already mapped, every one of the 85 files in this folder (84 tracked plus this one) now has a
destination. After the cut, none stays in `research-review-audit/`.

## 5. Timing

- Delete only after the content has landed in its destination.
- Hand-offs: delete only after engineering confirms it has the content (Round 8 MG-1102..1106 inputs).
- `doc-cut-decision-packet.md`, `x06-research-closeout-checklist.md` and `study400-readiness.md` are live. They merge
  last.
