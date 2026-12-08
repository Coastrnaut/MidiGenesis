# MidiGenesis paper: reader guide

This folder holds the MidiGenesis research paper and the full record behind it: the argument, the sources, the experiments, the reviews and the rules fixed before the Round 6 evidence was run. Start here; every file below stays at its current path, because tools, tests and frozen records read them by name.

**Status (2026-12-07).** `manuscript.md` is a draft preprint, not submitted and not peer reviewed. It describes the system at one pinned build (`f30c9b8d`, see manuscript section 3) and reports an offline audit on one machine. Paper v2 will add the Round 6 evidence (42 preregistered offline experiments). Their rules and pre-run notes are fixed in [v2/](v2/README.md); none of their results exists yet. There is no human-participant study and no listening claim. All reviews in this folder are simulated, AI-assisted review passes, not independent human peer review.

## Six ways in

| You want to | Start with | Then |
|---|---|---|
| Read the paper | [manuscript.md](manuscript.md) | [scope.md](scope.md), [researchquestions.md](researchquestions.md) |
| Understand the argument | [argument-map.md](argument-map.md) (20 claims, 80 reasons) | one file per claim in [argument-nodes/](argument-nodes/); the full outline with every evidence slot in [assertionoutline.md](assertionoutline.md) |
| Inspect the experiments and results | [experiments.md](experiments.md) | [preregistration.json](preregistration.json), [deviations.md](deviations.md), [artifact-manifest.json](artifact-manifest.json), scripts in [exp/](exp/) |
| Check the sources | [SOURCES.md](SOURCES.md) (human-readable view of the source register) | [bibliography.bib](bibliography.bib), [sources.json](sources.json), [evidence-register.json](evidence-register.json), [claim-evidence-matrix.csv](claim-evidence-matrix.csv) |
| Reproduce | [v2/reproduction-plan.md](v2/reproduction-plan.md) and [v2/reproduction-rules.md](v2/reproduction-rules.md) | tools in [tools/](tools/); experiment runners under `scripts/experiments/` |
| See the criticism and the limits | [../research-review.md](../research-review.md) (advisory review, 2026-12-07) | the review history below; [counterarguments.md](counterarguments.md); [v2/limitations-prerun.md](v2/limitations-prerun.md) |

## What is measured, what is design, what is not tested

- **Measured** (with run records): the offline audit in `manuscript.md` (seven preregistered experiments and the replay of 183 recorded LLM plans), and the source audit (reread records and fixes per claim in `archive/reread-audit/`).
- **Design rationale**: the 20 claims and their literature support (`argument-map.md`, `assertionoutline.md`). Literature support is not evidence about MidiGenesis itself.
- **Fixed but not yet run**: the Round 6 experiments and their grading rules (`v2/decision-rules.md`, `v2/deviation-log.md`, `v2/regrade-worksheet.md`), and the paid supplement (`v2/paid-supplement-draft.md`).
- **Not tested**: musical quality as judged by people, a matched live comparison of agents or models (limitation L17), general superiority over other systems, and reproduction on a second host (planned, `v2/reproduction-plan.md`).

## Review history (oldest first; every wave is kept as written)

| Record | What it is |
|---|---|
| [adversarial-review.md](adversarial-review.md), [validation-report.md](validation-report.md), [final-audit.md](final-audit.md) | first program-committee style review, validation pass and citation audit (2026-12-03) |
| [manuscript-node-audit.md](manuscript-node-audit.md), [novelty-matrix.md](novelty-matrix.md) | alignment of the manuscript to the 20 claims; closest-work comparison |
| [archive/review-wave1/](archive/review-wave1/) | first simulated referee wave (six reviewer roles), answers G1-G6 and grade decisions |
| [archive/review-wave2/](archive/review-wave2/) | second simulated referee wave (five roles), fact audits A-E, citation health, answers H1-H6 |
| [archive/reread-audit/](archive/reread-audit/) | per-claim reread and fix dossiers; `archive/reread-audit/manifest.json` records what was reread |
| [evidence/literature/](evidence/literature/) | per-claim literature records, opposing (red-team) literature reviews and review rounds; the candidate searches are kept, including empty ones |
| [redteam-register.md](redteam-register.md) | every red-team finding and its disposition |
| [../research-review.md](../research-review.md) | adversarial review and full-text audit plan, 2026-12-07 (advisory) |

## Data, sources and privacy

- The cached PDFs are not in this repository. `docs/lab/pdf/` is a local, gitignored cache, and a private copy is kept outside this repository. Public records cite DOIs, arXiv ids and official URLs.
- Raw run outputs live in the gitignored `out/` tree. This repository keeps their paths and sha256 values only.
- The sealed Round 6 holdout is never read, listed or copied for any paper work until its runs of record are done.

## Which file is authoritative

| Topic | Authoritative | Derived views (do not edit by hand) |
|---|---|---|
| Evidence links and their review verdicts | `evidence/literature/C##.json` (worker records) and `evidence/literature/review-*.json` (independent reviews) | `evidence-register.json`, `claim-evidence-matrix.csv`, `bibliography.bib`, `assertionoutline.md`, `counterarguments.md`, `validation-report.md`, `redteam-register.*`, `search-log.jsonl`, `screening.csv`, all written by `tools/integrate.py` |
| Source register | the same `evidence/literature/` records plus `novelty-matrix.md` | `sources.json`, `sources.csv`, `SOURCES.md`, written by `tools/build_sources.py` |
| Argument | `argument-nodes/C01..C20.md` (per claim) and `argument-map.md` (combined thesis) | none; `assertionoutline.md` lists the evidence slots |
| Experiment plan (paper v1) | `preregistration.json` | `experiments.md` narrative |
| Round 6 grading rules and pre-run notes | `v2/decision-rules.md`, `v2/deviation-log.md`, `v2/regrade-worksheet.*` (all fixed before any result) | `v2/sections-5-7-draft.md` (placeholders) |
| Research work items | `ledger.json` | none |

A file inventory of the whole lab, with sizes, content hashes, owners and reference counts, is kept in [../process/cleanup-2026-12/lab-inventory.csv](../process/cleanup-2026-12/lab-inventory.csv).
