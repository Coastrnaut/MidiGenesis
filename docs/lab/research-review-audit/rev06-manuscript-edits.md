# REV-06: manuscript edits (internal RC1 reframe)

Research audit, 2026-12-09 (EST). Register item REV-06 of [../research-review.md](../research-review.md), carried out
in `docs/lab/paper/manuscript.md` under the plan in
[rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md). Inputs also read:
[rev18-reconciliation.md](rev18-reconciliation.md), [rev09-evidence-separation.md](rev09-evidence-separation.md),
[rev12-metric-validity.md](rev12-metric-validity.md) and [rev11-limitations-register.md](rev11-limitations-register.md).

Scope and rules:
- Only `docs/lab/paper/manuscript.md` was edited. No frozen or registration file was touched. Nothing was built, run or
  committed. out/ and the holdout were not searched or opened.
- No RC1 result is used or predicted. RC1 content is empty, marked slots only.
- No citation was removed or changed. No existing number was changed. New numbers come from the REV-09 and REV-12
  audits and from the plan, with the source named below.
- Sections were not renumbered. The RC1 results section of the plan (its "Section 6") became Section 5.13, so every
  existing cross-reference ("Section 9", "limitation 10" and so on) stays valid, and the `## 5. Results` heading that
  the drift test needs is unchanged. No `r6:` marker or `[@key]` citation was added.
- Line numbers ("Location") are for the edited file.

## Edits per section

| Section | Edits |
|---|---|
| Front matter (banner, title, status) | 1 (E01) |
| Abstract | 2 (E02, E03) |
| 1. Introduction | 3 (E04, E05, E06) |
| 4. Method | 2 (E07, E08) |
| 5. Results | 3 (E09, E10, E11) |
| 7. Threats to validity | 2 (E12, E13) |
| 8. Limitations | 1 (E14) |
| 9. Claims not made | 1 (E15) |
| 10. Conclusion | 1 (E16) |
| Reproducibility statement | 2 (E17, E18) |
| Statement on AI assistance | 1 (E19) |
| Appendices G.8, I.4, J.1 | 3 (E20, E21, E22) |
| **Total** | **22** |

## Edit list

### E01. Front matter: banner, title, status box (lines 1-12)

Old:
```
# MidiGenesis: A Deterministic Symbolic-Composition System and an Offline Audit, with a Replay of 183 Recorded LLM-Written Plans

Authors: [AUTHORS]. Repository: [URL withheld for review]. Licence: MIT.
```
New:
```
**Internal RC1 exploratory research - not for submission.**

# MidiGenesis RC1: an internal exploratory report on a plan-to-MIDI system

Earlier title: "MidiGenesis: A Deterministic Symbolic-Composition System and an Offline Audit, with a Replay of 183
Recorded LLM-Written Plans". Repository: MidiGenesis (internal). Licence: MIT.

**Status.** Internal report. It will not be submitted. It is not peer reviewed: every review of it was a simulated,
AI-assisted pass. One team, one Windows host, no human participants and no listening. Everything from runs is
exploratory and descriptive. The registered primary question is not answered here; it passes unchanged to a later
study of about 400 run slots on a 400 USD cap (the "400 USD study"), which cites this report only as design rationale,
never as evidence. Section 9 lists the claims this report does not make.
```
Reason: plan 2.2 (title, banner, status box); owner decision G1 in REV-18. The old title is kept as a record. The
author and "withheld for review" placeholders belonged to a submission.

### E02. Abstract: opening paragraph (lines 17-21)

Old: (none; inserted before "In the open-source system MidiGenesis, ...")
New:
```
This is an internal exploratory report, not for submission. The registered primary question asks whether combining
general-purpose LLMs, the MGL plan language and deterministic engines brings advantages or disadvantages under matched
tasks and resources. This report does not answer it: no arm compared plans with direct note writing, roles with one
generalist, or models with each other at a matched budget. The question passes unchanged to a later 400 USD study.
What follows describes one system and what its deterministic substrate did with plans it was given.
```
Reason: task item 1; plan 1.1 and 1.3; REV-18 rows 1.2-1, 5.1-a and 5.1-b (answered and deferred questions apart).
The existing abstract text and its numbers are unchanged.

### E03. Abstract: RC1 SLOT A (lines 39-42)

Old: (none; inserted after "... repeatable on one machine and build, and inspectable.")
New:
```
The RC1 exploratory runs (the 42 Round 6 entries, the paid supplement and RP-031, on the frozen release-candidate
build) had not ended when this text was written. Their place is held by empty slots (Section 5.13); no outcome is
predicted. **[RC1 SLOT A, empty: one sentence giving RC1 attempted, completed, valid, failed and not-run counts from
the run inventory. To be filled only from verified counts.]**
```
Reason: task item 3; plan 2.2 SLOT A. "42 entries" is from rev11-limitations-register.md (REG, 42 frozen entries).

### E04. Introduction: answered vs deferred question, and status of results (lines 63-76)

Old: (none; inserted before the paragraph that began "This is a system paper with an offline audit.")
New:
```
**What this report answers, and what it does not.** The registered primary question (`researchquestions.md`) is
comparative: "Under matched tasks and resource constraints, what measurable controllability, structural adherence,
validity and reproducibility advantages or disadvantages arise from combining general-purpose LLM agents, MGL and
deterministic symbolic engines?" This report does not answer it. No arm compares plans with direct note writing, roles
with one generalist, or models with each other at a matched budget. The question passes, with its wording unchanged,
to the later 400 USD study. The question this report can answer is narrower: what the deterministic substrate does
with plans it is given, on one machine and build, and which of its mechanisms worked, failed or could not be measured
as built. Its most useful results are failures, listed with counts. Literature motivates each design choice, often
by analogy from other fields; it is not evidence about this system.

**Status of results.** This is an internal exploratory report, not for submission. Results from runs are
exploratory and descriptive. Registered entries keep their registered names ("primary", "family") as facts about
the registration; their results, when they exist, are reported as exploratory associations only. The RC1 runs are
held as empty slots (Section 5.13). Section 9 lists the claims this report does not make.
```
Reason: task item 1; plan 1.1, 1.2, 1.3 (sentence 4), 2.1 (registered names) and 2.3. The question is quoted verbatim
from `docs/lab/paper/researchquestions.md` line 3 (its last sentence, "No participant data or listening outcomes.",
is left out of the quote; the status box already states it).

### E05. Introduction: scope sentence (line 78)

Old: `This is a system paper with an offline audit. It describes the system at one pinned build and tests, without people`
New: `This report covers a system and an offline audit. It describes the system at one pinned build and tests, without people`
Reason: "system paper" framed a submission (task item 1).

### E06. Introduction, Contributions item 3 (line 106)

Old: `X1 and X4 confirm generic properties, and X2, X3 and X7 were near a ceiling or a null by design.`
New: `X1 and X4 checked generic properties, and X2, X3 and X7 were near a ceiling or a null by design.`
Reason: task item 3 (no confirmatory verbs); plan 2.1 allowed verbs.

### E07. Method 4.2: RC1 SLOT B (lines 396-397)

Old: (none; inserted after "... No experiment used the network or called a language model.")
New:
```
The RC1 runs used a different build: the frozen release-candidate build, not `f30c9b8d`. **[RC1 SLOT B, empty:
candidate SHA, toolchain, run window and operator environment as recorded per run.]**
```
Reason: task item 3; plan 2.6 SLOT B. The freeze SHA is not written here; the slot is filled from the run records.

### E08. Method 4.5: later deviation items (lines 427-429)

Old: (none; inserted after "... Appendix F.2 lists all 22.")
New:
```
Later items, not part of X1-X8: items 23-25 record the regenerated recorded corpus (X38), a new sample, not a
restore. Items 26-31 (2026-12-08) and 32-34 (2026-12-09, on the main branch) concern the RC1 runs. Section 5.13
names each one beside the slot it touches.
```
Reason: the section said the file "has 22 entries"; `docs/lab/paper/deviations.md` on this branch now has 31, and items
32-34 are on main (plan section 7). The original sentence and its count are kept, because they describe X1-X8.

### E09. Results, opening note (lines 444-448)

Old:
```
**Reading the confirmatory set.** X1 and X4 confirm generic properties: a seeded generator repeats, and standard
revision, lock and schema checks refuse what they check. X2, X3 and X7 had a ceiling or a floor built into their
design that we did not see when the plan was written. Their informative findings are post hoc, labelled as such, and
carry no confirmatory claim. Section 5.9 lists each design limit with a planned rerun.
```
New:
```
**Reading the planned set.** All results below are exploratory and descriptive. X1 and X4 checked generic
properties: a seeded generator repeats, and standard revision, lock and schema checks refuse what they check. X2, X3
and X7 had a ceiling or a floor built into their design that we did not see when the plan was written. Their
informative findings are post hoc, labelled as such, and support no claim beyond description. Section 5.9 lists each
design limit with a planned rerun.
```
Reason: task item 3; plan 2.1 bans "confirmatory" in the paper.

### E10. Results 5.10: earlier negative result (lines 703-704)

Old: `(mean difference -0.152, r = -0.920, Holm-significant),`
New: `(mean difference -0.152, r = -0.920, Holm-significant in that study's own analysis; read here as exploratory),`
Reason: plan 2.1 forbids "significant" without "exploratory". Numbers unchanged.

### E11. Results 5.13: new subsection with RC1 slots C-H and the disclosure table (lines 730-765)

Old: (none; inserted after Section 5.12, before Section 6)
New:
```
### 5.13 RC1 exploratory runs (empty slots)

**No RC1 result is reported or predicted in this version.** The runs had not ended when this text was written. Each
slot below is filled only from verified result files, with its full denominator. Every RC1 result is exploratory. A
result is labelled as observed, product test or exploratory association, never as confirmation of a claim. Run
attempts, compositions, seeds, variants, tracks and files are counted apart. Registered grades are kept as a record
outside the main text.

- **[RC1 SLOT C, empty: run and coverage inventory.]** Planned, attempted, completed, valid, failed, skipped and
  not-run counts per entry and per arm; unique MIDI files; duplicates; seeds; models and versions; cost where known.
- **[RC1 SLOT D, empty: product tests and censuses.]** E01, E07, E26, E34, E35, E36, E41, E46, E49 and the other
  check, census and by-construction entries. Labelled product test or observed. These move no claim.
- **[RC1 SLOT E, empty: registered contrasts.]** The 17 entries registered as primaries. For each: estimate, interval,
  raw and Holm-adjusted p as computed, and the registered outcome category as a historical fact. Labelled exploratory
  association.
- **[RC1 SLOT F, empty: re-analyses of recorded X8 units.]** E56, E57, E58. Description only.
- **[RC1 SLOT G, empty: paid supplement and RP-031.]** Arms A+B, D and C as run under items 32-34; cost per arm;
  failures. Exploratory; RP-031 has no significance test by its protocol.
- **[RC1 SLOT H, empty: not run or not estimable.]** Every entry or part that did not run, with its reason. Already
  declared before the runs: E43 and E63 are not run (holdout sealed); E32 part 2 is not run (item 29). A part not run
  is not counted as an exclusion unless registered as one.

**Disclosures to report beside the RC1 slots** (short summaries; `deviations.md` keeps the full text and approvals):

| Item | What must be said | Beside |
|---|---|---|
| 26 | The move of the analyses from Python to C++ was compared old against new on development, synthetic, planted and intermediate inputs only; open comparisons are deviations for E04, E07, E13, E15, E17, E32, E44, E49, E50, E51, E56, E57 and E58 | each named entry |
| 27 | E32: the album near-duplicate guard was once run by hand on registered song main-01 with five planted copy types; no statistic computed | E32 |
| 28 | E04: from 2026-12-06 a product test planted one registered positive (main-01, transposed, registered seed) and checked its detection on every test run; one of 672 positives seen as pass or fail | E04 |
| 29 | E32 part 2 declared not run before the freeze; its secondaries are not estimable, not exclusions | E32; SLOT H |
| 30 | E31 and E32: the album loop ran 30 times on registered brief clean-4 during development; only exit codes were seen | E31, E32 |
| 31 | E47: a core test scored 2 of 288 registered pairs; its logs were left unread | E47 |
| 32 | Paid requests use a 600 s timeout; an unanswered request fails and is never resent | SLOT G |
| 33 | Stage 2's n uses the share balance less a 1.00 USD margin, capped at 30; it can only lower n | SLOT G |
| 34 | Arm C admitted on measured cost, not the per-cell worst case; results exploratory | SLOT G |
```
Reason: task item 3; plan 2.8 (slots C-H) and section 7 (disclosures). Placed as 5.13 rather than a new Section 6 so
that no section is renumbered. E43 and E63 not run: REV-18 G3 and rev11 (MAT:85, BRN:126). The disclosure rows
shorten plan section 7, which in turn summarises `deviations.md`; the "every entry also notes its deviation item"
rule of plan 2.8 is kept by the "Beside" column.

### E12. Section 7: RC1 SLOT I (lines 784-786)

Old: (none; inserted after "Appendix I.1 gives the full earlier list, and Section 5.8 the scope of X8.")
New:
```
**[RC1 SLOT I, empty: one sentence per pipeline step (plan, structure, tools, revision, metrics, re-execution) on
what RC1 adds, written only after slots C-H are filled.]**
```
Reason: task item 3; plan 2.9 SLOT I.

### E13. Section 7.1: review waves (line 812)

Old: `Before submission we ran two review waves and a fact audit,`
New: `Earlier, while a submission was still planned, we ran two review waves and a fact audit,`
Reason: the report is no longer headed for submission (task item 1). The facts about the waves are unchanged.

### E14. Section 8: limitations 15-17 (lines 935-945)

Old: (none; appended after limitation 14)
New:
```
15. **Thin direct literature for some claims** (REV-09 audit of the 392 counted links). By direct evidence, the
   weakest claims are C07, C09, C08, C19 and C03. C12's direct evidence all comes from outside music (general LLM
   systems and other fields). 8 of the 80 reasons have no direct work: C03-R4, C07-R3, C09-R1, C09-R4, C12-R2,
   C12-R3, C18-R3 and C19-R1; analogous or background sources fill their two-work minimum.
16. **Metric validity** (REV-12 audit). Only 8 of the 124 metrics in the current registry (110 in the unpinned
   inventory above) have any construct evidence (a known-groups or invariance check), from the earlier metric study
   and X6. Every metric check so far used the system's own outputs only, with no outside reference material. A
   standard MIDI file does not keep the chord map, motif records, planned section energy and tension, or track roles
   (Section 3.8), so metrics that read them lose or change their input after export and re-import. No metric has
   listener evidence; no listening study was run.
17. **[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**
```
Reason: task items 4 and 5; plan 2.10 SLOT J. Sources: rev09-evidence-separation.md summary, section 3 (weakest
claims, C12 all T3/T4) and section 5 (8 reasons with no direct work); rev12-metric-validity.md section 2 (124 metrics),
section 3 (SMF field table), section 7 gaps 1, 2 and 8. The 124 vs 110 difference is stated as an inventory
difference, as REV-12 section 2 does, so limitation 4's "71 of 110" stays correct for the inventory it cites. New
items are appended so that the existing "limitation 9/10/11/13/14" references stay valid.

### E15. Section 9: renamed "Claims not made", plan list added (lines 949-979)

Old: `## 9. Claims this paper does not make` (followed directly by the bullets)
New:
```
## 9. Claims not made

This internal report does not claim:

1. That MidiGenesis makes better music, or music of any stated quality, coherence or creativity, alone or against
   any other system.
2. That a plan language beats direct note writing by an LLM. No such arm ran at matched budget.
3. That a plan which validates or compiles is correct, faithful to the brief, or realised as written (79 of 183
   accepted X8 plans held constructs the compiler validates but does not generate).
4. That models write valid MGL unaided, or any success rate for the product. X8 is conditioned on earlier acceptance,
   with up to two repair turns where the product allows one.
5. That roles, tools, critics or several agents help. Those comparisons did not run at matched budget.
6. That Claude and Qwen, or any two models, differ in ability.
7. That any metric measures musical quality, or that Pareto or composite selection picks better pieces.
8. That the plan/engine split causes any result. No ablation isolates it.
9. That realised plans have long-range or album-level structure that a listener would perceive.
10. Determinism beyond one machine and build, or for the LLM step. LLM outputs are recorded, not reproducible.
11. Independent reproduction. Same-team reruns are repetitions, not reproduction.
12. Edit safety beyond the paths tested (one CLI principal in X4), or safety of AI-proposed edits in general.
13. A privacy guarantee, or that no data leaves the machine, beyond what a run observed.
14. Tamper-evident provenance, or note-level attribution of who wrote what.
15. Originality, freedom from memorised melodies, or legal non-infringement.
16. Novelty of the architecture as a whole, or that any component is "first". Prior art exists for each part.
17. That literature about other systems is evidence about this one.
18. That any RC1 result is confirmatory, or that a registered primary "supports" a claim beyond its exploratory
    estimate.
19. That simulated, AI-assisted reviews are peer review.
20. That RC1 data are a fresh test set for the $400 study. Data seen in RC1 are never reused as a holdout.

The "$400 study" is the later 400 USD study named in the abstract. The notes below give the evidence behind some of
these items; they are kept from the earlier text of this section.
```
Reason: task item 2; plan section 3 list, verbatim (plan 2.11). The section keeps number 9, so all "Section 9"
references stay valid. The earlier bullets are kept unchanged below the list, because they hold citations (Ding 2026;
Yin et al. 2022; Malandrino et al. 2022; Velardo et al. 2016) and numbers (137 of 183, 81.03%, 15.98%) that task
item 6 says to keep.

### E16. Section 10 Conclusion: deferred question (lines 1028-1029)

Old: `and LLM results remain recorded, not reproducible.`
New:
```
and LLM results remain recorded, not reproducible. The registered primary question stays unanswered here and passes
unchanged to the later 400 USD study, which cites this report only as design rationale.
```
Reason: task item 1 (answered and deferred questions apart, also at the end); REV-18 row 5.5-a context.

### E17. Reproducibility statement: repository URL (line 1048)

Old: `repository ([URL withheld for review]) at pinned commit`
New: `repository (internal; no public URL for this report) at pinned commit`
Reason: "withheld for review" belonged to a submission (task item 1).

### E18. Reproducibility statement: artifact gaps (line 1065)

Old: `Known gaps, to be closed before submission: no persistent`
New: `This report will not be submitted; the later 400 USD study needs its own artifact. Known gaps: no persistent`
Reason: task item 1; REV-18 row REV-15 (artifact manifest owed for the new study only). The list of gaps is unchanged.

### E19. Statement on AI assistance (line 1087)

Old: `[To be written by the authors to the target venue's policy.] Facts for it:`
New: `This internal report has no target venue. Facts:`
Reason: task item 1. The facts that follow are unchanged.

### E20. Appendix G.8: same-team repetition (line 2268)

Old: `equal to the run's); and confirmed the plan's commit order,`
New: `equal to the run's); and checked the plan's commit order,`
Reason: task item 3 (no confirmatory verbs).

### E21. Appendix I.4: future work item 5 (line 2562)

Old: `5. Re-run X3 at the declared integer levels as a confirmatory test, and report`
New: `5. Re-run X3 at the declared integer levels as a test fixed in a plan before the run, and report`
Reason: plan 2.1 bans "confirmatory" in the paper.

### E22. Appendix J.1: draft status note (lines 2616-2617)

Old: (none; appended after "Authors, affiliations, repository URL and the venue-required statement on AI assistance are left as placeholders.")
New:
```
(2026-12-09: superseded. The report is now internal RC1 exploratory research, not for submission; see the status
note at the top.)
```
Reason: the J.1 note described a submission draft; the historical note is kept and marked superseded.

## Not done, and why

- **No renumbering to the plan's 10-section outline.** The plan puts RC1 results in Section 6 and moves the current
  Sections 6-9. That would break many cross-references and the "limitation N" pointers. RC1 slots went into 5.13,
  Section 7 and Section 8 instead. The full restructure (Table 1 acceptance flow, Figure 1, evidence-label table,
  appendices to `technical-report.md`) is REV-16 and the Round 8 document cut, not this edit.
- **No evidence labels on every paragraph** (plan 2.1). That is a rewrite of the whole text, beyond the six edit types
  asked for. The banned-word check was done instead: "confirm", "confirmatory" and unqualified "significant" were
  removed from text about this project's runs. Remaining uses are in literature summaries (for example ComposerX's
  "significantly more often", Appendix D), in the claims-not-made list itself (item 18), and the negated
  "never as confirmation" in 5.13.
- **Section 6 (blocked and deferred arms)** is unchanged. Which of those arms the RC1 runs touch is a run result and
  belongs in the slots.
- **REV-17 leftovers** (the three unqualified "which MIDI cannot represent" phrasings, C17 years) were not touched;
  REV-18 schedules them for a rerun after the rewrite.
- **Items 32-34** are on main, not yet on this branch; E08 and E11 name them as such.

## REV-04

Added scope from the coordinator: the X8 disclosure sentences 4a-4i of
[rev04-x8-disclosure.md](rev04-x8-disclosure.md), section 4 (committed 6b2069231). They are applied after the REV-06
edits and matched on their anchor phrases. No number was changed. Line numbers below are for the file after these
edits. The REV-06 line numbers above were taken before these edits, so from line 583 on they are now off by up to 28
lines. Edits per section: 5.8 4 (R01-R04), Scope of X8 1 (R05), Abstract 1 (R06), Conclusion 1 (R07), 7.1 1 (R08),
Appendix G.8 1 (R09), Reproducibility statement 1 (R10), Section 8 Limitations 1 (R11). **Total: 11.**

### R01 (4a). Section 5.8, after "77 after one and 58 after two (42 Claude direct, 16 Qwen direct)." (lines 589-593)

Old: (none; inserted before "X8 therefore asks")
New:
```
These repair-turn counts and the tool-call counts
were read from the raw MG-286 cell file on 2026-12-03. The raw MG-286 record was found missing from disk on
2026-12-07 (deviation 23). No committed result file holds these counts, so they can no longer be re-verified. The
other X8 counts are kept in committed result files (`exp/x8-results.json` and the corpus census). Those cannot be
recomputed either, because their inputs are gone. Their 187 input hashes are committed and would verify a restore.
```
Reason: REV-04 4a, verbatim.

### R02 (4b). Section 5.8, Table 5a after the inputs paragraph (lines 599-607)

Old: (none; inserted after "... enter the other measures only.")
New:
```
**Table 5a.** X8 denominators.

| Step | Count | Source |
|---|---|---|
| Recorded cells | 229 | committed results |
| Failed, no plan (37 without diagnostics; 4 syntax, 3 names, 2 other) | 46 | committed results |
| Accepted (0, 1 or 2 repair turns: 48, 77, 58) | 183 | committed results; the split from the lost raw record only |
| Scored for stated attributes (seeds 2026 and 7) | 176 | committed results |
| Seed 99, measures 1-4 and 6 only | 7 | committed results |
```
Reason: REV-04 4b, verbatim (review request 1.2-3). The name "Table 5a" is kept as proposed; the existing Table 5 is X6.

### R03 (4i). Section 5.8, the regenerated corpus (lines 609-612)

Old: (none; inserted after Table 5a)
New:
```
A regenerated corpus (X38, deviations 23-25) reran the same prompts, settings, seeds and turn structure on two later
builds. It is a new sample, not the record: its plans have new bytes and hashes, and the Claude tools arm covers
seed 7 only. Figures measured on it are reported beside the originals and labelled as a new sample. They neither
confirm nor correct the 48, 77 and 58.
```
Reason: REV-04 4i, verbatim. Section 5.8 did not name the corpus before, so the sentence goes where X8's inputs are
described, right after the flow table. (Section 4.5 names X38 in one line, from REV-06 E08, without the detail.)

### R04 (4c). Section 5.8, the failure sentence (lines 583-584)

Old: `Of these 46, 37 failed on the output budget or the tool protocol, 4 on syntax`
New:
```
Of these 46, 37 failed with no compiler diagnostic (by their error strings, on the output budget or the tool protocol; those
strings were in the lost raw record), 4 on syntax
```
Reason: REV-04 4c, verbatim.

### R05 (4d). Scope of X8 (anchor "183 of 229 cells, 58 after") (lines 695-696)

Old: `(183 of 229 cells, 58 after a second repair turn the product does not allow)`
New: `(183 of 229 cells, 58 (a count from the raw record, which was lost and cannot be re-checked) after a second repair turn the product does not allow)`
Reason: REV-04 4d.

### R06 (4d, short form). Abstract (anchor "58 needed a second validator-guided") (line 30)

Old: `(of 229 recorded cells; 58 needed a second validator-guided repair, beyond the product's limit of one)`
New: `(of 229 recorded cells; 58 (Section 5.8) needed a second validator-guided repair, beyond the product's limit of one)`
Reason: REV-04 4d. The short form keeps the abstract tight, as the coordinator allowed; the full sentence is in 5.8
(R01) and the Scope paragraph (R05).

### R07 (4d). Conclusion (anchor "of 229 recorded cells, 58 after") (lines 1043-1044)

Old: `(of 229 recorded cells, 58 after a second repair turn) all`
New: `(of 229 recorded cells, 58 (a count from the raw record, which was lost and cannot be re-checked) after a second repair turn) all`
Reason: REV-04 4d.

### R08 (4e). Section 7.1, "Repair content" item (anchor "125 of 183 accepted within") (lines 905-906)

Old: `so the 125 of 183 accepted within one repair turn do not estimate the product (Section 5.8).`
New: `so the 125 of 183 accepted within one repair turn do not estimate the product; that count also rests on the lost raw record (Section 5.8).`
Reason: REV-04 4e. The disclosure file calls this item "Threats to validity"; it sits in 7.1 (second review wave).

### R09 (4f). Appendix G.8, first paragraph (anchor "except the repair-turn and code-distance") (line 2152)

Old: `` `real-run-meta.json` and git (post hoc, pass 3); the plan is ``
New:
```
`real-run-meta.json` and git (post hoc, pass 3). The repair-turn paragraph, the tool-call counts and the generation timestamps cannot be re-verified: their source
files were lost (deviation 23). The code-distance paragraph comes from git and can still be checked. The plan is
```
Reason: REV-04 4f, verbatim. The semicolon before "the plan is" became a full stop so the inserted sentences fit.

### R10 (4g). Reproducibility statement (anchor "X8's 187") (lines 1080-1082)

Old:
```
`x8_run.py` and `x8_analyze.py` regenerate its results, which a
same-team repetition by a second agent session (not an independent reproduction; its working note is not in the
repository) reproduced byte for byte.
```
New:
```
`x8_run.py` and `x8_analyze.py` regenerated its results until the inputs were lost (deviation 23); the hashes remain
and would verify a restore. Before the loss, a same-team repetition by a second agent session (not an independent
reproduction; its working note is not in the repository) reproduced those results byte for byte.
```
Reason: REV-04 4g. The proposed replacement ends in "a restore", so the old relative clause ("which a same-team
repetition ... reproduced") would have pointed at the restore. It became its own sentence, with "Before the loss" and
"those results" added. The facts are unchanged.

### R11 (4h). Section 8 Limitations, new item 17 (lines 968-971)

Old: `17. **[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**`
New:
```
17. **The X8 inputs are lost.** The raw MG-286 record, from which X8's plans came, was found missing on 2026-12-07.
   X8's committed counts stand as recorded but cannot be recomputed. The repair-turn split (48, 77, 58), the
   tool-call counts and the 125 within one turn came only from the raw file and cannot be re-verified. A regenerated
   corpus (X38) is a new sample, not a restore (Section 5.8, deviations 23-25).
18. **[RC1 SLOT J, empty: limitations that appear only in the RC1 run outputs.]**
```
Reason: REV-04 4h, verbatim. The disclosure file says "Section 9, Limitations list"; in the manuscript, Limitations
is Section 8. The empty SLOT J (REV-06 E14) moves from item 17 to 18 so that it stays last. No other text refers to
the slot by number.

### Not changed in REV-04

- The reproducibility statement still says every deterministic result, "X8 measures 1-4" included, "is a count the
  scripts recompute". With the inputs lost, that holds for X8 only after a restore. REV-04 section 4 proposes no
  change here, so it is left for the manuscript's next REV-04 or REV-17 pass.

## Research lead edit (after REV-04)

- L01, reproducibility statement: "Every deterministic result (X1, X4, X5 and X8 measures 1-4) is a count the scripts
  recompute;" became "Every deterministic result (X1, X4 and X5) is a count the scripts recompute; X8 measures 1-4
  were recomputed the same way until their inputs were lost (deviation 23), and can be recomputed again only from a
  hash-verified restore;". Reason: the open item the REV-04 pass left; the old sentence claimed a recompute that is
  no longer possible. No number changed.
- L02, Section 3.8 (anchor "MIDI export rewrites same-pitch overlaps without a count."): "A standard MIDI file also
  drops plan fields:" became "MIDI export also drops plan fields. A standard MIDI file has no event type for them, and
  our writer does not store them in text or sequencer-specific meta events or a sidecar file:". Reason: REV-17 leftover
  fix 4 (rev17-leftover-fixes.md); the loss is our writer's choice, not a format limit.
