# Ask-vs-record: final counts after the re-read and anchor corrections (2026-12-11)

Rule (Codex 11.7.77): `ask` if the source passage asks for a behaviour or check; `record` if it records a historical
event (a run, a result, a decision, a landed fix).

Inputs: askrec-out-0/1/2.tsv (shard outputs), overridden by askrec-reread-328.tsv (Task 1), askrec-reread-126.tsv
(shard-1 ledger-proposal rows) and anchor-corrections-2.tsv (Task 2).

## Final counts over the 2,252 kept a-rows

| Class | Rows |
|---|---|
| ask | 1,785 |
| record | 467 |
| unsupported | 0 |
| **total** | **2,252** |

- R-IDEA-8001 appears twice (once in shard 1 and once in shard 2, both `ask`), so there are 2,251 distinct ids: 1,784 ask
  and 467 record.
- Before this pass the shard outputs gave 1,787 ask and 465 record. (The shard tables summed to 1,787 + 465 = 2,252, but
  recounting the files gives 1,786 ask on 2,251 lines plus the duplicate.)

## What changed

**Task 1 (askrec-reread-328.tsv): 329 rows, 0 changed.** These are 228 R6 prompt sections and 101 ledger-proposal
entries, each read in full. Every one is a forward-looking feature or experiment brief, with a behaviour or question,
acceptance scenarios and a detectable failure. None records a past event, so all stay `ask`. The evidence column now
cites the full section or entry range. R-IDEA-1115 cites prompts.md:61, not an R6 heading, so it is not in this set.

**Shard-1 ledger-proposal rows (askrec-reread-126.tsv): 126 rows, 0 changed.** These are R-IDEA-3101..3225 and 31702,
which shard 1 classed from the entry's "name" line alone. Each entry is now read in full: 96 build, 21 experiment and 9
research-only. Every entry gives a scope and acceptance for future work, and none records a past event. All stay `ask`,
the R6-to-MG mapping matches id-map.json, and the evidence column cites the full entry range.

**Task 2 (anchor-corrections-2.tsv): 37 rows, 6 class changes.**

| id | was | now | why |
|---|---|---|---|
| R-IDEA-41732 | record | ask | definitions.md:504-511 says "MG-736 must verify the values ... before entering them" |
| R-IDEA-7855 | record | ask | ethics.md:37 asks the system to warn rather than generate for genres it cannot represent |
| R-IDEA-43603 | ask | record | rp031-report.md:119-121 only records the ruling that truncated answers are kept and counted |
| R-IDEA-43604 | ask | record | rp031-report.md:105-106 and 334-336 record arm B hitting the loop limit in 6 of 6 cells |
| R-IDEA-6358 | ask | record | the command catalogue records shipped behaviour: `--profile as` is refused |
| R-IDEA-6387 | ask | record | the audit row records a status, "planned under R6-174" |

- **Partial support.** For R-IDEA-43603 and R-IDEA-5305, the new anchor supports only part of the summary (see the
  new_anchor notes).
- **Support in another file.**
  - R-IDEA-6375: the summary is not supported by studio-cli.md. It is supported by findings-backlog.md:266-273 (FB-018).
  - R-IDEA-43604: the ask half of the summary is supported there too.
- **The 14 ledger-proposal rows** now cite the full entry ranges. Their ideas.tsv detail ranges were off by one line.

## Inference lines for the four new records

| id | improvement | item | counterexample |
|---|---|---|---|
| R-IDEA-43603 | count truncated role answers per role and announce the offline fill | MG-1141 | a song with a max_tokens role answer that reports all roles as written by the model |
| R-IDEA-43604 | at the tool-loop limit, send one final request with tools withheld | MG-1101 | an arm B cell at --tool-iterations 2 still ends with no answer |
| R-IDEA-6358 | keep `as` refused until its values are verified | MG-876 | `--profile as` exits 0 before verified values are entered |
| R-IDEA-6387 | ship the E49 MGL grammar-fuzz census command | MG-805 | the E49 row still reads "planned" after MG-805 passes |
