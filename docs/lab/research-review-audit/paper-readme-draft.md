# Draft: `docs/lab/paper/README.md` for the 11-file research set

Research, 2026-12-09 (EST). Draft of file 1 of the 11 files in section 6.1 of
[rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md). It does not replace the current
`docs/lab/paper/README.md`. The text between the two rules below becomes that file at the documentation cut, after the
owner decides decisions 4 and 5 of [doc-cut-decision-packet.md](doc-cut-decision-packet.md). Links in the draft are
written as they will resolve from `docs/lab/paper/`.

## What changes from the current README

The current README (last changed before the cut) is a reader guide for the 556-file paper folder. This draft:

- **Status.** Replaces "draft preprint" and "Paper v2 will add the Round 6 evidence" with the owner's label: internal
  RC1 exploratory research, not for submission. Results of the RC1 runs are exploratory. A later study is the only
  route to a peer-reviewed paper.
- **Evidence labels.** New section. Copies the six labels of plan section 2.1 so a reader can decode the manuscript.
- **File map.** Replaces "Six ways in", the review-history table and the "authoritative file" table with one table of
  the 11 files and a short list of the registered files kept beside them (packet decision 4, option A).
- **History.** New locator table: each deleted path, its last commit and where its content now lives (packet decision
  5, option A). It replaces the pointer to `process/cleanup-2026-12/lab-inventory.csv`, which the cut deletes.
- **Data and privacy.** Keeps the PDF-cache and `out/` rules. Adds the private results repository and the rule that no
  prompt or answer text is committed. Cuts the holdout line to one fact: it is sealed.
- **Rebuild.** New section on `tools/integrate.py` and `tools/build_sources.py --offline`, valid until Round 8 replaces
  them.
- **RC1 closeout record.** New slot, filled at X06 (plan section 6.1, file 1).
- **Dropped.** The "measured / design / fixed but not run / not tested" list (now covered by the labels and by
  manuscript sections 7-9) and links to files the cut deletes.

Open before this draft can land:

1. The SHAs in the locator table are the last commits on `research/paper` at 51932a979. Re-take each one from the
   parent of the deletion commit, just before that commit. Check every row before the first named file is deleted
   (packet decision 5, risks).
2. The `sources.md` row assumes `SOURCES.md` is renamed. Code and tests still read some old paths; those deletions wait
   for Round 8 (plan section 6.2).
3. The rebuild section holds only while `tools/*.py` exist. Round 8 replaces them with C++; update the section then.

---

# MidiGenesis research: reader guide

> **Status: internal RC1 exploratory research. Not for submission.**
> This folder records exploratory work on one release-candidate build (RC1) of MidiGenesis. It is not peer reviewed
> and will not be submitted. A later study, designed in [candidate-studies.md](candidate-studies.md), is the only
> route to a peer-reviewed paper. That paper may cite this work as design rationale, never as evidence.
> All reviews recorded here are simulated, AI-assisted review passes. None is an independent human review.
> There is no human-participant study and no listening claim.

## How to read a claim: evidence labels

Every paragraph of the manuscript carries one of these labels in its text.

| Label | Meaning | What it can say | What it never says |
|---|---|---|---|
| **Observed** | A run record or log shows it happened, with a count and a denominator. | ran, produced, refused, matched, failed | that the design works |
| **Product test** | A repository test, gate or by-construction check passes. The property holds by the code's design. | passes, enforces, rejects by construction | that it is evidence of benefit |
| **Exploratory association** | A comparison, correlation or contrast in exploratory data, with an estimate and an interval. | was associated with, differed by, was higher in this sample | confirms, proves, causes, improves; "significant" without "exploratory, unadjusted" or "Holm-adjusted, exploratory" |
| **Literature** | Another work's finding, with a locator and its directness (direct or indirect). | reports, found, in [setting] | that it supports MidiGenesis |
| **Post-hoc explanation** | A reason offered after the result was seen. | may explain, is consistent with | "because" as a fact |
| **Untested hypothesis** | A claim no run has tested. | we expect, is untested, would be tested by | any result verb |

Registered entries keep their registered names, such as "primary" or "family". Those names are facts about the
registration. Their RC1 results are still exploratory associations.

## The 11 files

| # | File | What it holds |
|---|---|---|
| 1 | `README.md` | This guide: status, labels, file map, history locators, data rules, rebuild steps, RC1 closeout record. |
| 2 | [manuscript.md](manuscript.md) | The internal RC1 paper, main text only. |
| 3 | [technical-report.md](technical-report.md) | Everything the main text points to: system and method detail, per-experiment detail, full related work, historical grades, verification notes. |
| 4 | [assertionoutline.md](assertionoutline.md) | The claim appendix: 20 claims and 80 reasons, with Toulmin fields, counted links and their review verdicts, counterarguments and red-team dispositions. |
| 5 | [experiments.md](experiments.md) | Run and coverage inventory: X1-X8 and every RC1 entry, with denominators, artifact paths and sha256, and the registration chronology. |
| 6 | [deviations.md](deviations.md) | The disclosure log. Append-only. |
| 7 | [sources.md](sources.md) | Source register and bibliography, and the literature method. |
| 8 | [reviews.md](reviews.md) | Every review wave and audit, with findings and their actual dispositions. |
| 9 | [candidate-studies.md](candidate-studies.md) | Designs for the later study, kept and rejected, with reasons; reproduction principles. |
| 10 | [findings-backlog.md](findings-backlog.md) | Findings handed to engineering, with evidence, acceptance tests and current disposition. |
| 11 | [../songwriter-guide.md](../songwriter-guide.md) | How an AI makes songs and albums with MidiGenesis; measured engine notes. |

**Registered files, kept beside the 11.** These are registration or frozen files. They are never edited (the
deviation logs only take appended rows) and never deleted. They are listed here and do not count as topic files.

| File | Why it stays |
|---|---|
| [../round6/experiments-r6.md](../round6/experiments-r6.md) | The Round 6 registration of 42 entries. Hashed by a frozen pin. |
| [v2/deviation-log.md](v2/deviation-log.md) | Registered deviation log of Round 6. |
| [v2/decision-rules.md](v2/decision-rules.md) | Grading rules fixed before any result. Cited by sha256. |
| [v2/rp031-protocol.md](v2/rp031-protocol.md) | RP-031 protocol. Cited by sha256 in deviation items 32-34. |
| [v2/paid-supplement-draft.md](v2/paid-supplement-draft.md) | Paid supplement protocol. Cited by sha256 in deviation items 32-34. |

[deviations.md](deviations.md) is registered too; it is file 6 above. If the later study gets its own frozen protocol
file (packet decision 6), it joins this list.

## Where history lives

The cut deletes files instead of archiving them. Git keeps every one. To read a deleted file, check out its path at
the commit in the table:

```
git show <commit>:<path>
```

**Paths named inside frozen records.** These records are never edited, so the paths they name stay as written. This
table resolves them.

| Deleted path | Last commit | Named in | Content now in |
|---|---|---|---|
| `docs/lab/round7/equivalence-review-2026-12-08.md` | 7528259ff | `deviations.md` (item 26 approval), `v2/deviation-log.md` | `reviews.md` |
| `docs/lab/round6/prompts.md` | 9b6750ccc | `v2/decision-rules.md`, a pinned engineering record | none; the prompts live on in the engineering specs |
| `docs/lab/round6/experiments-path-map.md` | d07abb3f7 | `v2/deviation-log.md`, `experiments-r6.md` | `experiments.md` (old-to-new path table) |
| `docs/lab/round6/tools/r6_experiments.py` | 02bec5b29 | `experiments-r6.md` | none; the frozen output keeps its bytes |
| `docs/lab/round6/inventory.md` | 9b6750ccc | a pinned engineering record | `findings-backlog.md` (open gaps) |
| `docs/lab/eng-support/redteam-verification.md` | f4d673234 | `v2/deviation-log.md` | `reviews.md` |

**Other deleted research files.** For folders, the commit is the last one that touched any file in it.

| Deleted path | Last commit | Content now in |
|---|---|---|
| `docs/lab/paper/SOURCES.md` | 6ebfbb92d | `sources.md` (renamed) |
| `docs/lab/paper/scope.md` | f84b7340b | `manuscript.md` Section 1, this guide |
| `docs/lab/paper/researchquestions.md` | 6e4672ae2 | `candidate-studies.md` |
| `docs/lab/paper/argument-map.md` | 9c03fd8f5 | `assertionoutline.md` |
| `docs/lab/paper/argument-nodes/` | ce69d9197 | `assertionoutline.md` |
| `docs/lab/paper/evidence/literature/` | 7e01158d3 | `assertionoutline.md` (verified links), `sources.md` (method, counts) |
| `docs/lab/paper/archive/` (review waves 1-2, reread audit) | 9b6750ccc | `reviews.md` |
| `docs/lab/paper/handoff.md` | 9b6750ccc | `findings-backlog.md`, this guide |
| `docs/lab/paper/ledger.json` | 9b6750ccc | RC1 closeout record below |
| `docs/lab/paper/preregistration.json` | 1af4e2482 | `experiments.md` (registration chronology) |
| `docs/lab/paper/artifact-manifest.json` | 1af4e2482 | `experiments.md` (paths and sha256) |
| `docs/lab/paper/exp/` (X1-X8 scripts and data) | 1af4e2482 | `experiments.md`, `technical-report.md` (X8 detail) |
| `docs/lab/paper/tools/` | 222bde1bd | replaced by C++ in Round 8 |
| `docs/lab/paper/v2/README.md` | fe59cd5bf | this guide |
| `docs/lab/paper/v2/reproduction-plan.md` | 80f226257 | `candidate-studies.md` |
| `docs/lab/paper/v2/limitations-prerun.md` | 6894a4a52 | `manuscript.md` Section 8 |
| `docs/lab/research-review.md` | a620862bd | `reviews.md` (quoted in full, dated) |
| `docs/lab/research-review-audit/` | 06a54d5ad | `reviews.md`, `assertionoutline.md`, `sources.md` |
| `docs/lab/round6/round6-plan.md` | 1af4e2482 | none; engineering keeps its own copy |
| `docs/lab/round7/run-readiness-matrix-2026-12-08.md` | 7640c35b6 | `experiments.md` (per-entry status) |
| `docs/lab/round7/x38-verification-2026-12-08.md` | ed57f6ae1 | `experiments.md` (deviation items 23-25) |
| `docs/lab/p1/RESULTS.md` | 78cd3859a | `experiments.md` (pilot P1a) |

## Data, privacy and the source cache

- **Source PDFs.** The PDF cache is private and is not distributed. `docs/lab/pdf` is gitignored and points to a
  private repository. No PDF, full text or text extract is committed or shared, even when a source's licence would
  allow it. Records cite DOIs, arXiv ids and official URLs. The `cache_file` names in `sources.md` reveal no content.
- **Paid-run results.** Outputs and logs of the paid runs are kept in a private results repository, not here.
- **Run outputs.** Raw outputs of offline runs stay in the gitignored `out/` tree. This repository keeps only their
  paths and sha256 values.
- **No prompt or answer text.** No prompt text or model answer text from any run is committed. Records hold counts,
  hashes, costs and status codes.
- **Holdout.** The Round 6 holdout is sealed.
- **Licence.** The repository is MIT. No copied music, corpora or source text is included.

## Rebuilding the generated files

Two scripts write the generated files. Both run with `python -I` from `docs/lab/paper`. Round 8 replaces both with
C++; until then they are the only correct way to rebuild these files. Do not edit their outputs by hand.

| Command | Reads | Writes |
|---|---|---|
| `python -I tools/integrate.py` | the per-claim literature records and their independent reviews | the evidence register, claim-evidence matrix, bibliography, search log, screening table, counterarguments, validation report, red-team register |
| `python -I tools/build_sources.py --offline` | the same records, the novelty matrix, the bibliography | the source register views |

`--offline` forbids every network request; the script uses the resolution cache already stored in the register. It
looks up cached PDFs in `docs/lab/pdf` and stops if that folder is missing. A reader without the private cache can
read the register but cannot rerun this step.

After the cut, `assertionoutline.md` is no longer generated. It is maintained by hand until a Round 8 tool renders it.

## RC1 closeout record

Filled at the X06 closeout. It replaces the research work-item ledger.

| Item | Value |
|---|---|
| Sign-off (who, EST time, words relayed) | *to fill at X06* |
| Candidate and frozen build SHA | *to fill* |
| Entries planned / attempted / completed / failed / not run | *to fill from `experiments.md`* |
| Deviation items at close | *to fill from `deviations.md`* |
| Paid spend at close, against the cap | *to fill* |
| Commit of the last state before the cut | *to fill* |
