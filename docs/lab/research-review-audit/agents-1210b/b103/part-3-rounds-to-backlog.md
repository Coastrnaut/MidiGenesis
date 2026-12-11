# b103 part 3: "Round N" in research docs, and what a living backlog changes

Owner, PM session 14:45 EST (relayed verbatim): "... we need to move away from using the term rounds and move into
using a traditional ever changin backlog of features". Research lead, 2026-12-10 ~14:50 EST.

**Counting method (V):** `git ls-files docs/lab`, excluding docs/lab/engineering and the PDF cache, then grep for
`Round [0-9]`. 569 files match. Most of these hits are a different sense of the word: literature "review round N"
passes (paper/evidence/literature/*.json, the redteam and evidence registers, search logs), which are review-pass
numbers, not engineering rounds.

## A. Keep the round name (frozen or dated records; never rewritten)

| Record | Why it is kept |
|---|---|
| experiments-r6.md, frozen.json, multiplicity_registry.json, claim-table-rules.md, v2/decision-rules.md | registered and hashed; the freeze checks read them |
| paper/deviations.md, v2/deviation-log.md | append-only; items quote the words of their time |
| round6/prompts.md, round6/ledger-proposal.json, round6/round6-plan.md, round6/tools/*.py | generated plan records on the 23-path registration list (tools/ledger/repath.cpp) |
| Protocols cited by sha (t1b, rr, O febea772, midi-lane-studies, p1-protocol), rc1-supplement plans, study400-funding-triggers and amendments 001-004 | the sha would break |
| rulings-*.md, agents-1210b/* outputs (b1..b103), steering inputs b85/b98/b102/b103 | dated research records |
| paper/ledger.json RP history, redteam-register, evidence-register, claim-evidence-matrix, literature review-round files | history and literature "review round" passes (a different meaning) |
| process/cleanup-2026-12 inventories | dated snapshots |

**Rule:** a frozen or dated record is never edited. A living doc that cites one keeps the record's own name in the
link text, for example "Round 6 plan (archived record)".

## B. Living research docs that change to backlog terms

| File | Round mentions (V) | Change |
|---|---|---|
| paper/manuscript.md | 8 (Round 6 ×1, Round 8 ×7) | "Round 8" as future work becomes "the engineering backlog (items …)", citing backlog ids. "Round 6" stays as a past-tense name for the frozen plan, with one glossary line: "rounds were the project's former planning batches; work is now tracked in one living backlog". |
| paper/technical-report.md | 1 (Round 2) | past tense, kept with the same glossary line |
| paper/findings-backlog.md | 58 (R5 21, R6 6, R7 3, R8 34) | becomes the research section of the living backlog: one row per finding, with backlog id, status and owner, and no round grouping. Past round tags move to a "first raised in" column. |
| eng-support/opportunities.md | 81 (R5 1, R6 43, R7 37) | each opportunity becomes a backlog row (id, status, owner); round tags go to a "first raised in" column |
| research-review-audit/rc1-disclosure-register.md | 18 (Round 8) | "Round 8 fix" becomes "backlog item <id>"; the register stays living |
| paper/candidate-studies.md | 11 (Round 8) | "after Round 8" becomes "after backlog items <ids> pass" |
| CLAUDE.md research section | 3 (Round 6 ×2, Round 7 ×1) | research edits its own section in one small commit after steer.md is rewritten: "new Round 6 MG id" becomes "new backlog id"; "Round 7 draft" is dropped |
| b98 design v5 and the 400 USD study drafts | several "Round 8 engineering" prerequisites | name backlog ids (MG-1101, MG-1141, …) instead of a round, in v6 |

**Order:** after R12 and 13.9 and the steer.md rewrite, one research commit per file, each a terminology change only
with no change of substance. The governance and docs ctest runs through the build token before any merge request,
because the manuscript and plan-generator paths are governed.

**Risk (I):** the plan generator and the governance tests may assert round-named paths (round6/…). Those paths stay;
only prose changes. Research does not rename any folder.
