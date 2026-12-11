# Matched audit packet v2: design

Codex 11.7.69 item 1, now joint work. This replaces the design of the first blind packet (`../audit-40x40/`), which had two flaws (`../audit-40x40/unblind.md`):

- the arm and the verdict were confounded (all Codex rows were b, all research rows were a);
- each block showed only one candidate item.

## Readers and verdicts

| Reader | Rows read from | Verdict used |
|---|---|---|
| research Claude | `merged/ideas.tsv` (`crosswalk`) | the a-recheck verdict (`a-recheck/result-0*.tsv`, column `new`) where the row was rechecked; otherwise the crosswalk verdict. For c rows the subtype comes from `c-subtypes.tsv` and is kept in the key. |
| engineering Claude | `claude-ledger-crosswalk-eng.tsv` and `claude-ledger-crosswalk-001.tsv` (origin/review/discovery, reader-receipts) | first letter of `binding_status`. Rows whose `case` names a Codex reader are left out. |
| Codex | `claude-ledger-crosswalk-codex*.tsv` (6 files) | first letter of `binding_status`. This is Claude's crosswalk of the rows Codex found, so the "Codex" arm means Codex's findings as mapped there. 16 `pending-codex-reread` rows have no verdict and are left out. |

## Exclusions

- Paths containing `holdout`, any `steer.md`, `docs/lab/owner/`, `codex-exchange`, or `idea-inventory` (inventory files would show verdicts).
- The 80 rows of the first 40+40 sample, so the two packets do not overlap.
- Sources that could not be parsed into path and lines, or whose file or cited lines could not be read.

| Reader | Rows | Eligible | Restricted path | In first sample | Not parseable |
|---|---|---|---|---|---|
| research Claude | 7,637 | 7,559 | 12 | 40 | 26 |
| engineering Claude | 1,142 | 1,110 | 32 | 0 | 0 |
| Codex | 3,092 | 3,024 | 2 | 40 | 26 |

## Strata

A stratum is workflow × evidence type, taken from the first cited path.

- **Workflow** (source folder group):
  - `eng-plans-records`: docs/lab/engineering/ except research/;
  - `eng-research-register`: docs/lab/engineering/research/;
  - `eng-support`: docs/lab/eng-support/;
  - `paper`: docs/lab/paper/;
  - `research-review`: docs/lab/research-review-audit/, agents/, process/, ep-pilot/;
  - `experiment-rounds`: docs/lab/round6/, round7/, round8/, cycles/;
  - `reference-design`: docs/lab/reference/, design/ and other docs/.
- **Evidence type** (path rules, checked in this order):
  - `literature`: the engineering research register, `/literature/`, `/review-wave*`, sources.json, search-log.jsonl, source-register.md, citation-health.json;
  - `code-tool`: code and script extensions, `/tools/`, src/, tests/, scripts/, cmake/, the reference CLI, MCP and MGL pages, grammar, metric registry;
  - `run-record`: runs, results, reports, benchmarks, cycles, deviations, exp/, evidence/, equivalence, .jsonl/.log/.csv, manifests, rereads, bug audits, disclosure registers, after-t6, readiness and audit files;
  - `spec-plan`: everything else.

These rules work on paths only, so they are approximate. For example, `freeze-readiness-template.md` counts as a run record. Each rule applies the same way to every reader, so a misclassification does not unbalance a comparison.

## Matching method

- **Seed:** 20261211. Rows are sorted by file and line, then shuffled with `Random(20261211)`.
- **Strata used:** strata where all nine reader × verdict cells have eligible rows. There are three: `paper/spec-plan`, `research-review/spec-plan` and `research-review/run-record`.
- **Allocation:** one common allocation, filled round-robin up to the smallest cell's availability: `research-review/spec-plan` 4, `paper/spec-plan` 3, `research-review/run-record` 1.
- **Same allocation for every cell:** all nine cells use this allocation. Reader and verdict are therefore each balanced on the stratum, and neither is confounded with the other.
- **Drawing:** each draw takes one readable row per reader at the same stratum and verdict.
- **Fallback (not needed):** fill up to 8 from the other strata the three readers share for that verdict.

## Cell counts (target 8)

| Verdict | research Claude | engineering Claude | Codex |
|---|---|---|---|
| a | 8 | 8 | 8 |
| b | 8 | 8 | 8 |
| c | 8 | 8 | 8 |

There are 72 blocks, M01..M72, in shuffled order. Every cell has the same mix: 4 from research-review/spec-plan, 3 from paper/spec-plan and 1 from research-review/run-record.

## Unmatched cells

All nine reader × verdict cells are filled. The cells that cannot be matched are at stratum level: the readers mostly read different folders, so most strata have at least one empty reader × verdict cell. Matching on stratum therefore limits the packet to three strata, and the result does not generalise to these unmatched strata:

| Stratum | Eligible rows (res a/b/c; eng a/b/c; Codex a/b/c) | Why unmatched |
|---|---|---|
| eng-research-register/literature | 0/0/0; 11/66/9; 165/407/99 | research read no engineering register files |
| eng-plans-records/spec-plan | 0/0/0; 230/327/9; 135/523/38 | no research rows |
| eng-plans-records/run-record | 0/0/0; 11/45/2; 9/63/17 | no research rows |
| eng-support/* (all types) | 0/0/0; up to 31/102/13; up to 3/28/12 | no research rows; Codex a in run-record 0 |
| experiment-rounds/* (all types) | 630/301/191 (spec-plan) | engineering Claude read no experiment-round files |
| paper/literature | 222/903/380; 0/0/0; 13/428/37 | no engineering Claude rows |
| paper/run-record | 115/237/146; 0/1/1; 8/43/10 | engineering Claude a 0 |
| paper/code-tool | 12/5/16; 0/0/0; 2/25/6 | no engineering Claude rows |
| reference-design/code-tool | 72/45/45; 1/5/0; 3/33/4 | engineering Claude c 0 |
| reference-design/spec-plan | 176/220/143; 0/10/0; 1/126/31 | engineering Claude a and c 0 |
| research-review/code-tool | 2/11/4; 0/0/0; 0/25/8 | no engineering Claude rows |

The evidence types `literature` and `code-tool` are absent from the matched packet: no literature or code-tool stratum has rows in all nine cells.

## Candidates per block

A block lists every credible candidate, in an order shuffled with the same seed. The reader and the verdict are not shown.

- **Named by the row's own reader:**
  - research rows: ids in the crosswalk, the a-recheck `old`/`new`/`scope` columns and the c-subtypes route;
  - engineering and Codex rows: ids in the destination, binding and candidates_checked columns.
- **Named by another reader:** another reader's row on the same file whose cited or anchor lines overlap. The ids in that row's verdict are added.
- **Title search:** up to 2 more items from main's ledger and docs/lab/paper/ledger.json, chosen by word overlap with the title. The query is the row's summary text; if that gives fewer than 3 words, the cited lines are used instead. Every block got 2.

| Candidates by origin | Count |
|---|---|
| own reader only | 60 |
| own reader and another reader | 21 |
| another reader only | 66 |
| title search | 144 |
| total | 291 (2 to 14 per block) |

Every candidate had ledger text. MG text is from main at df11201c3; RP text is from research/paper at 6924d668c.

## Abstention and answers

The reviewer may answer `abstain` with a reason. The answer columns and the verdict definitions are in packet.md.

## Seal

- key.tsv records, for each block: neutral id, reader, verdict (with its text), stratum, source table, line and row id, the files and revisions read, and each candidate letter with its id and origin.
- Its sha256 is in SEAL.txt.
- Give a reviewer packet.md only, never key.tsv or this file's per-block details.

## Limits

- Three strata only (see the unmatched table).
- Cues that could hint at the reader remain:
  - research rows often cite several paths, so their blocks show several passages;
  - the number of candidates differs by cell: Codex b 52 in total, research c 20.
- The verdicts on Codex rows are Claude's crosswalk of Codex's findings, not Codex's own crosswalk.
- One builder pass. The script was run from a scratch folder and is not committed (repository Python is limited to the experiments folder). This file states the method in full.
