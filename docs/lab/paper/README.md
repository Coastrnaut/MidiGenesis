# MidiGenesis research: reader guide

> **Status: internal RC1 exploratory research. Not for submission.**
> This folder records exploratory work on one release-candidate build (RC1) of MidiGenesis. A release candidate is a version of the program that could be released; this one was frozen for the runs. The owner set this label
> on 2026-12-09: RC1 is exploratory. The RC1 results were filled in on 2026-12-12; the Linux reproduction step is complete, Windows and macOS are still owed. This work is not peer reviewed and will
> not be submitted. A later study, now on hold (current design: v7.1, see manuscript section 10.3; earlier candidates: [candidate-studies.md](candidate-studies.md)), is the only route to a
> peer-reviewed paper. That paper may cite this work as design rationale, never as evidence.
> All reviews recorded here are simulated, AI-assisted review passes. None is an independent human review.
> There is no human-participant study and no listening claim. Short forms such as C13, E39 or MG-776 are explained in the [list at the end](#short-forms-and-terms).

## What this package is

The paper package is a small set of plain Markdown files. Together they hold the internal RC1 paper, the claims with
their literature and the list of runs. They also hold the disclosure log (what was checked, corrected or done differently from the plan), the reviews, the findings handed to engineering and the
design of the later study. The set has 11 files, listed below. Registered records (written down before the runs) and frozen records (no longer changed) sit beside them and
are read-only.

The folder is in transition. The consolidation plan is section 6 of
[../research-review-audit/rev06-16-internal-paper-plan.md](../research-review-audit/rev06-16-internal-paper-plan.md),
with [../research-review-audit/consolidation-map-addendum.md](../research-review-audit/consolidation-map-addendum.md).
It merges the older files into the 11 and then deletes them. Until that cut, the older files stay at their paths,
because tests, scripts and frozen records read them by name. Do not move or rename any of them by hand.

## How to read a claim: evidence labels

Some paragraphs of the manuscript state a result or a claim. They carry one of these labels where a missing label could mislead.

| Label | Meaning | It can say | It never says |
|---|---|---|---|
| **Observed** | A run record or log shows it happened, with a count and a denominator. | ran, produced, refused, matched, failed | that the design works |
| **Product test** | A repository test, gate or by-construction check passes. | passes, enforces, rejects by construction | that it is evidence of benefit |
| **Exploratory association** | A comparison or contrast in exploratory data, with an estimate and an interval. | was associated with, differed by, was higher in this sample | confirms, proves, causes, improves; "significant" without "exploratory, unadjusted" or "Holm-adjusted, exploratory" |
| **Literature** | Another work's finding, with a locator and its directness (direct or indirect). | reports, found, in [setting] | that it supports MidiGenesis |
| **Post-hoc explanation** | A reason offered after the result was seen. | may explain, is consistent with | "because" as a fact |
| **Untested hypothesis** | A claim no run has tested. | we expect, is untested, would be tested by | any result verb |
| **Not run / not estimable** | A registered entry, arm or part did not run, or ran without the data its primary needs. | was not run (reason), was not estimable (reason) | "null", "no effect" |

Registered entries (planned experiments) keep their registered names, such as "primary" or "family". Those names are facts about the
registration. Their RC1 results are still exploratory.

## The 11 files

| # | File | What it holds |
|---|---|---|
| 1 | `README.md` | This guide: status, labels, file map, read-only records, data rules, rebuild steps, closeout record. |
| 2 | [manuscript.md](manuscript.md) | The internal RC1 paper, main text only. |
| 3 | [technical-report.md](technical-report.md) | Everything the main text points to: system and method detail, per-experiment detail, full related work, historical grades, verification notes. |
| 4 | [assertionoutline.md](assertionoutline.md) | The claim appendix: 20 claims and 80 reasons, with their counted literature links, review verdicts, counterarguments and red-team dispositions. |
| 5 | [experiments.md](experiments.md) | Run and coverage inventory: X1-X8 and every RC1 entry, with denominators, artifact paths and sha256, and the registration chronology. |
| 6 | [deviations.md](deviations.md) | The disclosure log. Append-only. |
| 7 | [SOURCES.md](SOURCES.md) | Source register view and literature method. It becomes `sources.md` at the cut (a rename). |
| 8 | [reviews.md](reviews.md) | Every review wave and audit, with findings and their actual dispositions. |
| 9 | [candidate-studies.md](candidate-studies.md) | Designs for the later study, kept and rejected, with reasons; reproduction principles. |
| 10 | [findings-backlog.md](findings-backlog.md) | Findings handed to engineering, with evidence, acceptance tests and current disposition. |
| 11 | [../songwriter-guide.md](../songwriter-guide.md) | How an AI makes songs and albums with MidiGenesis; measured engine notes. |

Files 8, 9 and 10 are marked as drafts for the consolidation. They become final at the cut (the step that deletes the merged older files).

## Frozen and registered records (read-only)

These files are registration or frozen records. **Do not edit them.** The two deviation logs take new rows at the end
only. None is deleted. Several are cited by sha256 (a fingerprint of the file's bytes), so any byte change breaks a recorded hash.

| File | Why it is read-only |
|---|---|
| [../round6/experiments-r6.md](../round6/experiments-r6.md) | The experiment registration of 42 entries. Each entry is frozen by its sha256. |
| [deviations.md](deviations.md) | The disclosure log (file 6). Append-only. |
| [v2/deviation-log.md](v2/deviation-log.md) | The registered deviation log of the experiments. Append-only. It takes notes about a registered entry or a grading rule. The numbered disclosure items go in `deviations.md`; an item that also concerns an entry is copied here. |
| [v2/decision-rules.md](v2/decision-rules.md) | Grading rules fixed before any result. Cited by sha256. |
| [v2/rp031-protocol.md](v2/rp031-protocol.md) | RP-031 protocol, stage 1 of the paid supplement. Cited by sha256. |
| [v2/paid-supplement-draft.md](v2/paid-supplement-draft.md) | Paid supplement protocol. Cited by sha256. |
| [v2/paid-supplement-row-draft.md](v2/paid-supplement-row-draft.md) | Registration row text of the paid supplement, approved by the owner. |
| [v2/rp031-stage1-commands.md](v2/rp031-stage1-commands.md) | RP-031 stage 1 commands, fixed before any paid call. |

Engineering keeps its own frozen contracts under `../engineering/` (for example
`../engineering/rounds/round6/contracts/*.frozen.json`). Research does not edit them.

## Data, privacy and the source cache

- **Source PDFs.** The PDF cache is private and is not distributed. `docs/lab/pdf` is a local folder that git ignores; a
  private copy is kept outside this repository. No PDF or text extract is committed. Records cite DOIs, arXiv ids and
  official URLs. The `cache_file` names in the source register reveal no content.
- **Paid-run results.** Outputs and logs of paid runs are kept in a private results repository, not here.
- **Run outputs.** Raw outputs of offline runs stay in the `out/` tree, which git ignores. This repository keeps only their
  paths and sha256 values.
- **No prompt or answer text.** No prompt text or model answer text from any run is committed. Records hold counts,
  hashes, costs and status codes.
- **Holdout.** The experiments' holdout (test material that stays closed) is sealed.
- **Licence.** The repository is MIT. No copied music, corpora or source text is included.

## Header convention for research documents

A new or rewritten research document starts with five short lines (RP-757), so a reader knows at once what it is and
whether it is current:

| Line | What it says |
|---|---|
| Purpose | One sentence: what question the document answers. |
| Owner | The session that keeps it (research, engineering or Music). |
| Status | One of: current, draft, superseded (with the replacing file), or frozen (read-only, cited by sha256). |
| Source commit | The commit or run folder its facts were read from. |
| Next | A link to the next document to read, or to the one that replaces it. |

The status block at the top of this guide plays that role here. Existing documents take the header when they are next
rewritten or merged at the cut; frozen and registered records never get one, because they are not changed. Generated
files carry their generator line instead.

## Rebuilding the generated files

Two scripts write the generated files. Run both with `python -I` from `docs/lab/paper`. Do not edit their outputs by
hand. A rewrite in C++, listed in the feature backlog, replaces both scripts; update this section then. The rebuild works only on branch
`research/paper`, because only that branch keeps the literature records both scripts read.

| Command | Reads | Writes |
|---|---|---|
| `python -I tools/integrate.py` | the per-claim literature records `evidence/literature/C##.json` and their independent reviews `evidence/literature/review-*.json`, and the hand-written entries in `bibliography-extra.bib` | `evidence-register.json`, `claim-evidence-matrix.csv`, `bibliography.bib`, `search-log.jsonl`, `screening.csv`, `counterarguments.md`, `validation-report.md`, `assertionoutline.md`, `redteam-register.md`, `redteam-register.json` |
| `python -I tools/build_sources.py --offline` | the same records, `novelty-matrix.md`, `bibliography.bib`, `evidence-register.json` | `sources.json`, `sources.csv`, `SOURCES.md` |

Three checks read files and change nothing. `python -I tools/build_sources.py --check-release --pdf-dir <folder>` checks counts, cached copies and
citation keys. `python -I tools/build_sources.py --check-locators C06 --pdf-dir <folder>` asks whether a finding is on the pages its
record names; a hit is a reason to look. `python -I tools/check_tables.py` checks table rows and grades.

Run `integrate.py` first. A link between a claim and a source counts only if its independent reviewer verified it; unreviewed links never count.

`--offline` forbids every network request. The script uses the resolution cache already stored in `sources.json`. It
looks up cached PDFs in `docs/lab/pdf` and stops if that folder is missing. A reader without the private cache can
read the register but cannot rerun this step.

`assertionoutline.md` is still regenerated by `integrate.py` today. After the cut it is kept by hand until a C++ tool
from the feature backlog renders it.

## RC1 closeout record

**Signed by the owner on 2026-12-12 at about 17:22 EST, at commit f724a0afc, and confirmed at about 17:30 EST for commit e8b8bbf49, with three added gaps.** The owner had answered the
[disposition packet](../research-review-audit/xc28-owner-disposition-packet.md) and the final read was done. Later changes to this section are dated. The research work-item ledger
(`ledger.json`) stays in use on the main branch; this record does not replace it.

| Topic | Record | Source |
|---|---|---|
| End | The owner ended the experiments on 2026-12-12 at about 13:20 EST. Nothing was running. | rulings §174, §175 |
| Build | Frozen commit 3190b5597; 46 program files matched the frozen manifest (`cddd8b152`) at 13:35 EST that day. | rulings §177 |
| Inventory, offline | 42 registered entries: 25 ran, 10 not estimable, 7 not run. Of the 25: 18 recorded as support (15 met a registered criterion), 3 null, 4 contrary. | `experiments.md`; xc08-10-checks.md |
| Inventory, paid | 1,064 counted cells; 736 gave no accepted plan or song. | `manuscript.md` Slot C; the units per block are in `experiments.md` Section 6 |
| Claim table | 6 of 17 contrasts count as newly backed, equal to the threshold of 6, with no margin. Exploratory. Two of the six are narrowed since 2026-12-23: C04-R3 (E47) and C02-R1 (E02). | rulings §188, §193, §258, §259 |
| Paid study RP-031 | Arm C higher than A (fewer failed plans) and B (which failed everywhere); no difference shown against D. | rulings §200; `v2/rp031-report-v2.md` |
| Grades | One claim fell: C13, B to C. No claim rose. | `technical-report.md` Section 7.2 |
| Spend | 934.212748 USD billed; 939.321898 USD in the run logs. The first count (933.622328 and 938.731478) missed one log because its file name differs (the MG-642 rerun of 2026-12-08, `wire-claude.jsonl`). That log adds 0.590420 USD to both totals. Both totals are sums over the request logs; see the first gap added after the sign-off. | rulings §177; xc08-10-checks.md, annotation |
| Custody | Run folders and their hash lists are in the private results repository (2dcf0545b for the runs, 211edc707 for the scores). | xc08-10-checks.md; rulings §194 |
| Deviations | 75 items on the main branch; the copy on this branch is equal. Items 74 (Linux step, E05 and E10) and 75 (corrected spend total; wording for E15) came after the sign-off. | `deviations.md` |
| Dispositions | Owner, 2026-12-12 17:07 EST, through the PM: "1 A, 2 A, 3 A". E15, E26, E32, E44 and E52 are accepted as not run, with no rerun. The held-out set stays sealed and MG-776 stays pending. The engineering ledger gets a dated note that names run 20261209T200610Z. | the packet; rulings §222 |
| Reproduction | Owed after sign-off: Linux, then Windows, then macOS. The Linux step was reviewed on 2026-12-15 (rulings §257). No outcome is part of this sign-off. | rulings §179, §185 |
| Research verdict | 17:08 EST: the record is fit for the owner's sign-off. REV-06, REV-11 and REV-14 are closed. Every item due before the sign-off is done or listed as a gap below. The results are exploratory. | rulings §222; the checklist's "State at sign-off" |
| PM verdict | 17:07 EST, on commit 8d2b7631f: the record is fit for the owner's sign-off, with its known gaps as listed. The PM checked the inventory counts, both custody commits, the 73 deviation items, the frozen commit and the three pending ledger items. The PM did not recheck the program hashes, p values, grades or request logs. | PM message; rulings §222 |
| Owner's sign-off | 2026-12-12, about 17:22 EST, in the PM session. Asked "Do you sign off the experiment closeout record (version f724a0afc), with the gaps I listed?", the owner chose: "I sign off the closeout". The owner did not yet know of ruling §225 and its correction, written at about the same time, which add the three gaps marked "added after the sign-off" below. **Confirmed at about 17:30 EST.** Asked "Do you confirm your sign-off of the experiment closeout record, version e8b8bbf49, with these three added gaps?", the owner answered: "yes, I confirm the sign off". | PM messages; rulings §225 to §228 |

### Known gaps the sign-off accepts

None of these changes a registered result. Each is disclosed in the papers or in the rulings.

- The adherence medians of the supplement lines R-1 to R-6 were not recounted by a second person. They are descriptive only (rulings §208).
- Three steps of the closing pipeline did not run: MG-823, MG-826 and MG-827 (rulings §193).
- The governance and docs tests were not run on this branch after the last edits. The owner moved all tests to one run at the end of the current engineering work.
- For 71 RP-031 run folders no command line was recorded, so the 600 s timeout rests on the run notes and drivers (rulings §221).
- The source register was checked once for retractions and corrections, on 2026-12-12 (rulings §243: none retracted, two corrected). Newer versions were not read, and web links in the papers were not opened (rulings §211).
- Per-attempt cost figures from the request logs were not made (RP-238, rulings §211).
- The papers were reviewed with AI help. No second person has read the filled papers closely.

**Added after the sign-off, 2026-12-12 (confirmed by the owner at about 17:30 EST):**

- **Unnoticed write failures.** At the frozen commit 3190b5597 the program does not notice a failed write to the checkpoint, the request log or the spend file. So the records alone cannot prove that every request was logged or that the spending limits held. The spend total could miss a line. Nothing found so far suggests that it does. The provider's own billing page would be the independent check.
- **Key ledgers below the request logs.** For keys 2 to 5 the gaps are 11.906370, 2.232813, 1.962229 and 4.608128 USD. One cause is known: answers cut off before any text are billed, but the key ledger books them as free. Over the evidence lines, 39 such answers and two requests booked at maximum cost explain the whole difference of 1.752356 USD between share and key ledger. For the other lines the cause has not been itemised. The key limits were checked against these ledgers, which were too low.
- **Paid song runs outside the evidence.** They were not fully checked for requests sent twice. The evidence runs show no sign of it in the checked records.

### Closeout update, signed by the owner on 2026-12-16 as an exploratory RC1 record

The owner approved the repository snapshot on 2026-12-14 ("yes approve all as recommended", relayed by the PM; steer entry a44fc3c20). This
update closes the record for that snapshot. It changes no registered result and no claim grade. Research's independent
check is [x06-independent-check-2026-12-14.md](../research-review-audit/x06-independent-check-2026-12-14.md) (23abb56eb); a second
independent check, made by Codex for the PM from the primary records only, is steer entry a69ebb134.

| Topic | Since the 12-12 sign-off | Source |
|---|---|---|
| E39 | Recorded: E39-r3, rc 0, support (operator log line 161, 2026-12-12 13:29 EST). The registry now reads 25 run, 10 not estimable, 7 not run. | operator.log; results registry |
| E41 | The validity summary had read no pairs. With pairs.json beside the frozen record: 771 untested and 8 failing of 1,596. The outcome (contrary) and result.json are unchanged. | rulings §255, §256 |
| Spend | 934.212748 USD billed, 939.321898 USD in the request logs (second reader). | deviations item 75; rulings §241 |
| Exploratory paid comparisons | T1b (limit 12 minus 6): +0.133, "12 supports a default change". RR-1 (tools minus direct): +0.300, "T1 replicated". P3: +0.333, no verdict set. Protocol O and P2: every interval includes 0. Not evidence. | rulings §245 to §248 |
| Reproduction | The Linux step is accepted (2026-12-15), timing group included; same computer and team, not an independent reproduction. Not reproduced: E01's main comparison (no second build on Linux) and three counts of E49's bytes arm (they differ only in the 4 calls that start from files whose line ends differ between the systems; likely the cause, no rerun). Windows (step W, under trackA-commands.md revision 5) and macOS are owed. | rulings §213, §235, §237, §257 |
| Snapshot pointers | Material that leaves the documentation stays in this repository's git history. Pointers read `path @ commit`: P is the last main commit before the cut; R is e59c5c76d on research/paper, which is never deleted. Each pointer is checked with `git cat-file -e`, and each frozen record by blob sha256, before the cut. | the owner's 2026-12-14 approval |
| Generated paper files | Rebuilt offline at R on 2026-12-14: byte-identical apart from a date line. assertionoutline.md blob sha256 aec6e59d3cc66fc98ed70c517df4d560dce415760dcd6e71d058eee9f6533616. | research, 2026-12-14 |
| Research verdict | Fit for the owner's sign-off as an exploratory record, with the known gaps above. No gap is new. | the independent check |
| PM verdict | Codex's check for the PM: "do not sign yet" (X01 and X03 to X05 partial; X02 manifests 38 of 38 exact). Its gaps (the second reads of RP-031 and RP-193, the listening list, the cost distribution) are recorded as open, not as blockers. | steer a69ebb134 |
| Owner's sign-off | "Sign as exploratory" (owner decision 107, 2026-12-16, relayed by the PM). Both checks' gaps stay open, not blockers. The raw request logs stay closed (owner: "Keep closed"), so the double-send gap stays open. No result or grade changes. | decision 107 |

### After the sign-off

1. Linux: run the offline experiments again (leg A-L3) and have research read it. Then Windows, then macOS.
2. Remove the held files, after the Linux step is reviewed.
3. Make the documentation cut, then set the final locator commits (XC-30, XC-31).
4. Release MG-1085 when the conditions of rulings §206 hold.

Two working files will merge into this section later:

- [../research-review-audit/x06-research-closeout-checklist.md](../research-review-audit/x06-research-closeout-checklist.md):
  the sign-off, counts and locators.
- [../research-review-audit/doc-cut-decision-packet.md](../research-review-audit/doc-cut-decision-packet.md): the
  owner's documentation-cut decisions and the history locator table (deleted path, last commit, where its content
  now lives).

X06 was signed on 2026-12-16 (owner decision 107). Both files stay until the documentation cut (step 3 above), which needs the owner's yes for each path. Until then, read them at those paths.

## Merged from docs/lab/paper/v2/README.md (RP-223 wave 2, 2026-12-10)

This section holds the full text of `docs/lab/paper/v2/README.md` as it stood before RP-223 wave 2; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### Paper v2 pre-build (RP-184, 2026-12-05)

Built before the Round 6 evidence pack (R6-090) exists, so that the Paper v2 update after results land is
substitution and branch selection, and so that the grading rules were fixed before any result was seen. Nothing here
contains a Round 6 result. The manuscript (`manuscript.md`, pinned to build f30c9b8d) is not changed by this
pre-build.

#### Contents

| File | What it is |
|---|---|
| `decision-rules.md` | Preregistered rules: reason grade (G-1), claim aggregation (G-2), current flags (G-3), outcome rules for family reasons (O-1..O-6 with modifiers M-1..M-4), other entries (W, L, OPT, U-1), combination (C-1..C-4), round-level statement (RL-1), deviations (D-1), freeze (F-1). Frozen by sha256 in `specs/rp-184-paper-v2-prebuild/status.md`. |
| `regrade-worksheet.csv` | 80 reasons: current links, flags and grades, mapped entries, family, support predicate, rule ids, grade per outcome branch, empty result columns. |
| `regrade-worksheet.md` | The same, grouped by claim, with each claim's best and worst grade reachable by rule. |
| `sections-5-7-draft.md` | Paper v2 results (5), claim regrade (6) and discussion (7); numbers only as placeholders; one conditional branch per outcome. |
| `placeholders.md` | Every placeholder (486 tokens): schema source, field and producing entry or feature. |
| `redteam-brief.md` | Blind red team (four lenses) on the filled sections. |
| `factcheck-brief.md` | Two independent fact checks of every number and branch against the pack. |
| `deviation-log.md` | Log for departures from the rules (D-1). It was empty when this guide was written. It now holds dated notes and deviation entries, so it is not empty; its first table, for departures applied when grading, has no rows. |
| `limitations-prerun.md` | Limitations known before the runs of record (design, named entries, run-dependent placeholders), for section 7.3 at fill time. |
| `equivalence-checklist.md` | Per-entry acceptance for the Round 7 experiment-code migration before the freeze: allowed inputs (no-peek), required matches, methods to port, pinned behaviours. |
| `rp031-protocol.md` | RP-031 exploratory paid pilot protocol (draft; frozen by a deviation-log row after MG-769 and the route items). |

Mapping (from the 42 frozen entries): 16 reasons are the family of a contrast entry and can be strengthened (C13-R1
has two members, E43 and E59); 49 reasons are listed by some entry but are the family of none and can only be weakened
or stay; 15 reasons are mapped by no entry and are unmoved by Round 6 (C02-R2, C04-R1, C04-R2, C05-R4, C06-R2, C07-R4,
C08-R3, C09-R3, C09-R4, C10-R2, C16-R2, C16-R4, C19-R1, C19-R3, C19-R4). The grade rules reproduce 20 of 20 round 2
claim grades. Reachable range by rule: only C04 can rise (B to A, via E47 on C04-R3 with a robust, reproduced
support); at worst, with every contrast contrary and every check failed but all narrowings applied, nine claims fall
to C and none to D.

#### Order of use after R6-090

1. Confirm the pack is final: release-manifest.json present, reproduce outcome recorded, E26 and E39 results present
   (missing E26 or E39 is allowed; M-2 and M-3 then apply). Record the pack commit in `deviation-log.md`'s header
   note (not a deviation).
2. Confirm the placeholder field paths against the implemented JSON (they follow the prompts' prose wording; see
   ruling R-10). A renamed field is a mapping note, not a deviation.
3. Fill the empty result columns of `regrade-worksheet.csv` from the claim table, family table, result directories
   (deviations.md for fallback use), E39 and E26.
4. Apply `decision-rules.md` C-1 per reason and G-2 per claim; write `effect`, `reason_grade_after`,
   `claim_grade_after`. Any departure goes to `deviation-log.md` first.
5. In `sections-5-7-draft.md`, keep one branch per entry, substitute placeholders, fill section 6 from the worksheet.
6. Run `factcheck-brief.md` (two agents), correct to the pack, re-apply rules where a correction changes a branch.
7. Strip branch labels and rule references into `redteam/input.md`; run `redteam-brief.md` (four agents); answer each
   objection (a, b or c); an unanswered major objection sets its reason to D (C-4).
8. Move the filled sections into the manuscript, update claim-strength.md (git history, 9b6750ccc, `docs/lab/paper/archive/review-wave1/`) with a round 3 table, the paper's Table A1
   and `docs/lab/round6/paper-code-mismatches.md` as needed (outside this pre-build).

#### Expected tail effort

About one working day of research-lead time after R6-090: steps 1-5 about 2-3 h (mostly substitution and branch
selection; 17 contrast and 25 other entries), step 6 about 1 h of agent time plus 30 min review, step 7 about 1-2 h of
agent time plus answering (depends on objections), step 8 about 1-2 h. No new analysis, rule or wording design is
expected in the tail.

#### Conservative rulings for ambiguous frozen fields

Where the frozen entries, Conventions or claim-table rules leave a choice open, the rule takes the outcome that cannot
strengthen a claim:

- **R-1 Fallback methods.** The frozen fields say a fallback is used only as a logged deviation but not whether its
  result counts. A support reached through a fallback never adds a link (M-1); nulls and contraries still count.
- **R-2 Specification-curve labels (E39).** E39 never moves a claim, but its labels qualify supports: only `robust`
  gives a direct link, `mixed` or a missing label an indirect one, `fragile` none plus a concession (M-2).
- **R-3 Failed checks, censuses, verification checks and re-analyses.** These weights never move a claim; when their
  frozen contrary text narrows wording, the listed reasons are still flagged conceded (W-2), since a concession cannot
  strengthen. The listing is applied to every reason the entry lists because most contrary texts name claims, not
  reasons.
- **R-4 Contrast entries on reasons outside their family.** Every contrast entry's moves field names only its
  family, so other listed reasons can only be weakened (L-1, L-2).
- **R-5 Raw support that fails after Holm.** The claim-table rules do not name a status for it; it counts as "holds"
  (no link), never as support (O-2).
- **R-6 Null outcomes whose frozen null text reads "n/a" or "claim unchanged"** (for example E05, E06, E08): the null
  still flags the family reason conceded (O-3), with one sentence on the result at the stated MDE.
- **R-7 E26 rerun differences.** Any differing content file, or E26 missing for an entry, blocks a link from that
  entry (M-3).
- **R-8 Concessions and claim caps.** No Round 6 outcome lifts an existing concession, design-property flag or claim
  cap (G-5); only the research lead can, by a logged deviation.
- **R-9 Within-family conflicts.** A contrary member makes the reason fall regardless of supporting members (C-2),
  matching the claim-table rule that any contrary gives `measured: contrary`.
- **R-10 Schema field names.** The prompts describe result files, the family table, the claim table and the manifest
  in prose; the placeholder paths are named from that prose and must be confirmed against the implemented JSON
  (step 2) before substitution.
- **R-11 Reason grades.** claim-strength.md (git history, 9b6750ccc, `docs/lab/paper/archive/review-wave1/`) grades claims only; reason grades are derived with the same rubric and
  the derivation is calibrated to reproduce all 20 claim grades (G-4).

#### Commit ids after the 2026-12-05 history rewrite (RP-187)

2026-12-05: engineering rewrote the repository history (owner-directed), so every commit has a new id; file content
is identical at the new ids except `.autonomy/evidence`, `.autonomy/checkpoints` and `.autonomy/logs`, which left the
history and are kept local only. RP-187 re-pointed the commit ids in research-owned files to the new ids at the same
length. Later the same day the owner directed that the frozen files be re-pointed too and the map deleted:
`docs/lab/paper/preregistration.json` and `docs/lab/paper/exp/x8-plan.md` changed only in their commit ids (one each;
map-substituted old bytes equal the new bytes) and their hashes were updated in `artifact-manifest.json` and
`exp/x8-results.json`. `decision-rules.md` cites no commit and keeps its sha256. Counts: `specs/rp-187-commit-repoint/status.md`.

## Short forms and terms

This list was added on 2026-12-22. The signed closeout record and the merged text above keep their own wording.

| Term | Meaning |
|---|---|
| C and two digits (C13) | one of the 20 claims in `assertionoutline.md`; C13-R1 is its first reason |
| E and two digits (E39) | one entry of the experiment registration, the first file in the table of frozen records; "-r3" is the third attempt at that entry |
| X and one digit (X6) | one of the eight numbered experiments in `experiments.md` |
| MG and a number | an engineering feature; the list is `.autonomy/ledger.json` on `main` |
| RP and a number | a research work item; the list is `ledger.json` in this folder |
| REV and a number | an internal review |
| XC and a number, X06 | items of the closeout checklist; X06 is the closeout itself |
| "rulings" and a section number | the research lead's decisions in `../research-review-audit/rulings-2026-12-10.md` |
| steer entry | an entry of the owner's steering record; it is not part of this package |
| PM | the project-manager session, which passes on the owner's decisions |
| arm | one of the settings a study compares, for example with and without tools |
| block, cell | a block is a planned group of paid runs; a cell is one planned run |
| family | contrasts that are tested together, so that the correction for many tests covers them together |
| Holm-adjusted | corrected for testing several contrasts, by Holm's method |
| MDE | smallest detectable effect: the smallest difference the design could have found with good chance |
| null, contrary | null: no difference was shown; contrary: the result points against the claim |
| grade A to D | how well a claim is backed; A is the best; the rules are in `v2/decision-rules.md` |
| custody | where the run files are kept, with the hashes that show they are complete and unchanged |
| provider | the company or program that runs the language model |
| DOI, arXiv id | permanent ids of a published paper and of a paper on the arXiv server |
| rc 0 | the program ended without an error |
| denominator | the total a count is taken from, for example 40 in "33 of 40" |
| locator | the page, section or table of a source where the finding stands |
| primary | the one main measure of a registered entry, fixed before the run |
| by construction | the program is built so that the wrong case cannot occur; a check of the build, not a finding |
