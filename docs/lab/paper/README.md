# MidiGenesis research: reader guide

> **Status: internal RC1 exploratory research. Not for submission.**
> This folder records exploratory work on one release-candidate build (RC1) of MidiGenesis. The owner set this label
> on 2026-12-09: RC1 is exploratory. The RC1 results are not yet filled in. This work is not peer reviewed and will
> not be submitted. A later study, designed in [candidate-studies.md](candidate-studies.md), is the only route to a
> peer-reviewed paper. That paper may cite this work as design rationale, never as evidence.
> All reviews recorded here are simulated, AI-assisted review passes. None is an independent human review.
> There is no human-participant study and no listening claim.

## What this package is

The paper package is a small set of plain Markdown files. Together they hold the internal RC1 paper, the claims and
their literature, the run inventory, the disclosure log, the reviews, the findings handed to engineering and the
design of the later study. The set has 11 files, listed below. Registered and frozen records sit beside them and
are read-only.

The folder is in transition. The consolidation plan (section 6 of
[../research-review-audit/rev06-16-internal-paper-plan.md](../research-review-audit/rev06-16-internal-paper-plan.md),
with [../research-review-audit/consolidation-map-addendum.md](../research-review-audit/consolidation-map-addendum.md))
merges the older files into the 11 and then deletes them. Until that cut, the older files stay at their paths,
because tests, scripts and frozen records read them by name. Do not move or rename any of them by hand.

## How to read a claim: evidence labels

Every paragraph of the manuscript carries one of these labels in its text.

| Label | Meaning | It can say | It never says |
|---|---|---|---|
| **Observed** | A run record or log shows it happened, with a count and a denominator. | ran, produced, refused, matched, failed | that the design works |
| **Product test** | A repository test, gate or by-construction check passes. | passes, enforces, rejects by construction | that it is evidence of benefit |
| **Exploratory association** | A comparison or contrast in exploratory data, with an estimate and an interval. | was associated with, differed by, was higher in this sample | confirms, proves, causes, improves; "significant" without "exploratory, unadjusted" or "Holm-adjusted, exploratory" |
| **Literature** | Another work's finding, with a locator and its directness (direct or indirect). | reports, found, in [setting] | that it supports MidiGenesis |
| **Post-hoc explanation** | A reason offered after the result was seen. | may explain, is consistent with | "because" as a fact |
| **Untested hypothesis** | A claim no run has tested. | we expect, is untested, would be tested by | any result verb |

Registered entries keep their registered names, such as "primary" or "family". Those names are facts about the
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

Files 8, 9 and 10 are marked as drafts for the consolidation. They become final at the cut.

## Frozen and registered records (read-only)

These files are registration or frozen records. **Do not edit them.** The two deviation logs take appended rows
only. None is deleted. Several are cited by sha256, so any byte change breaks a recorded hash.

| File | Why it is read-only |
|---|---|
| [../round6/experiments-r6.md](../round6/experiments-r6.md) | The Round 6 registration of 42 entries. Each entry is frozen by its sha256. |
| [deviations.md](deviations.md) | The disclosure log (file 6). Append-only. |
| [v2/deviation-log.md](v2/deviation-log.md) | The registered Round 6 deviation log. Append-only. |
| [v2/decision-rules.md](v2/decision-rules.md) | Grading rules fixed before any result. Cited by sha256. |
| [v2/rp031-protocol.md](v2/rp031-protocol.md) | RP-031 protocol, stage 1 of the paid supplement. Cited by sha256. |
| [v2/paid-supplement-draft.md](v2/paid-supplement-draft.md) | Paid supplement protocol. Cited by sha256. |
| [v2/paid-supplement-row-draft.md](v2/paid-supplement-row-draft.md) | Registration row text of the paid supplement, approved by the owner. |
| [v2/rp031-stage1-commands.md](v2/rp031-stage1-commands.md) | RP-031 stage 1 commands, fixed before any paid call. |

Engineering keeps its own frozen contracts under `../engineering/` (for example
`../engineering/rounds/round6/contracts/*.frozen.json`). Research does not edit them.

## Data, privacy and the source cache

- **Source PDFs.** The PDF cache is private and is not distributed. `docs/lab/pdf` is a gitignored local folder; a
  private copy is kept outside this repository. No PDF or text extract is committed. Records cite DOIs, arXiv ids and
  official URLs. The `cache_file` names in the source register reveal no content.
- **Paid-run results.** Outputs and logs of paid runs are kept in a private results repository, not here.
- **Run outputs.** Raw outputs of offline runs stay in the gitignored `out/` tree. This repository keeps only their
  paths and sha256 values.
- **No prompt or answer text.** No prompt text or model answer text from any run is committed. Records hold counts,
  hashes, costs and status codes.
- **Holdout.** The Round 6 holdout is sealed.
- **Licence.** The repository is MIT. No copied music, corpora or source text is included.

## Rebuilding the generated files

Two scripts write the generated files. Run both with `python -I` from `docs/lab/paper`. Do not edit their outputs by
hand. A C++ port in the feature backlog replaces both scripts; update this section then.

| Command | Reads | Writes |
|---|---|---|
| `python -I tools/integrate.py` | the per-claim literature records `evidence/literature/C##.json` and their independent reviews `evidence/literature/review-*.json` | `evidence-register.json`, `claim-evidence-matrix.csv`, `bibliography.bib`, `search-log.jsonl`, `screening.csv`, `counterarguments.md`, `validation-report.md`, `assertionoutline.md`, `redteam-register.md`, `redteam-register.json` |
| `python -I tools/build_sources.py --offline` | the same records, `novelty-matrix.md`, `bibliography.bib`, `evidence-register.json` | `sources.json`, `sources.csv`, `SOURCES.md` |

Run `integrate.py` first. A link counts only if its independent reviewer verified it; unreviewed links never count.

`--offline` forbids every network request. The script uses the resolution cache already stored in `sources.json`. It
looks up cached PDFs in `docs/lab/pdf` and stops if that folder is missing. A reader without the private cache can
read the register but cannot rerun this step.

`assertionoutline.md` is still regenerated by `integrate.py` today. After the cut it is kept by hand until a C++ tool
from the feature backlog renders it.

## RC1 closeout record

This section is a placeholder. It is filled at the X06 closeout and replaces the research work-item ledger
(`ledger.json`).

Two working files will merge into this section later:

- [../research-review-audit/x06-research-closeout-checklist.md](../research-review-audit/x06-research-closeout-checklist.md):
  the sign-off, counts and locators.
- [../research-review-audit/doc-cut-decision-packet.md](../research-review-audit/doc-cut-decision-packet.md): the
  owner's documentation-cut decisions and the history locator table (deleted path, last commit, where its content
  now lives).

Both are still in use. Their merge waits until X06 ends and the owner has ruled on the packet. Until then, read them
at those paths.
