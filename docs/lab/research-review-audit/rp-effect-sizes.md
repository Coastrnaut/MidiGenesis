# Effect sizes, stale reviews and citation checks

Research, 2026-12-22 (EST). Branch `research-effects`. No build, no model call, no web query, no PDF fetched. The papers and
the ledger were not edited. Counted links stay at 392, works at 692 and contrary entries at 533 in the committed registers.

| Item | State | In one line |
|---|---|---|
| RP-662 | met, except where no copy exists | 36 rows in `rp-effect-sizes.tsv`: 29 checked, 7 have no archived copy |
| RP-387 | partly met | 86 of 94 stale entries closed; 8 are left, all without a copy (see below) |
| RP-395 | partly met | The research tools find both faults; engineering's `check_opportunities.py` finds neither |
| Three missing source records | not done | The builder has no place for a work that is only cited |

## RP-662: wording to change

In `literature-llm-composition.md`:

- 1.2, old: "32.2% of pieces judged human vs 55.4% for human-written". New: "32.2% of its pre-selected good pieces were judged
  human, against 55.4% of human-written ones".
- 1.9, old: "gains uneven (6 of 16 full-piece rows improved)". New: "only the 6 of 16 pieces that failed the gate were revised,
  and 5 of those 6 then passed". Rule 3 repeats the error: "Libretto saw 6/16" becomes "in Libretto 1 of 6 still failed".
- 3.1 and rule 10, old: "strong-but-calmer closer". New: "closer near the set average in brightness and loudness, and calmer
  than the opener (weak tendency)". `production-strategy.md` 4.2 has the same error: "The closer is calmer but strong."

The other rows marked "narrow" have their wording in the table; most only add the sample or say how weak the effect is. No wrong figure was found in the three papers.

## RP-387: what was read

`review-round20-wrap.json` holds 62 contrary entries and 8 links. For each, the archived text was searched for the cited passage
and for the numbers of the finding, and the passage was read. The papers were **not** read from cover to cover, so the ledger's
"full-read verdict" is not claimed. Bearings, limitations and directness were not judged again. All findings hold; small remarks
are in the notes. Sixteen more links already had a later review (nine in review 17, seven in review 19); only their status changed.

Left as "unreviewed", because no copy is archived:

- C01-R1: doi 10.1145/3839592.3839710 and arXiv 2608.03999
- C04-R1: arXiv 2604.25737
- C06-R4 and C13-R3: doi 10.1109/access.2026.3751322
- C20-R1: doi 10.21203/rs.3.rs-9096283/v1, arXiv 2511.07585 and doi 10.1145/3830418.3843901 (cited in the main paper)

Not touched: 136 rows of `screening.csv` that still say awaiting, pending or unreviewed.

## RP-395

- Two ids for one work: `build_sources.py --check-duplicates` already did this. It finds 0. A planted pair now tests it.
- A locator that does not fit its finding: new `--check-locators CLAIM`. It says when none of a finding's numbers is printed on
  the pages named. A planted pair tests it. All 20 claim
  records were run (952 entries): 7 hits, and none is an unrelated locator. Four are rounding (the paper prints 9.174%, we say
  9.2%): C13-R2, C14-R1, C17-R4 and C20-R2. In the other three the numbers are in the paper but on another page than named:
  arXiv 2303.11366 (PDF p. 22) and arXiv 2304.05128 (p. 10) in C06-R3, and the judge numbers of Collins in C17-R2 (p. 54).
- It cannot judge a finding with fewer than two numbers, and it does not understand meaning.
- `docs/lab/eng-support/tools/check_opportunities.py` only compares id strings and the form of a path. Changing it is open.

## Problems for the lead

1. **Two counted links would be lost at the next rebuild.** `review-round21-missed.json` lists its proposals under `links`, so
   the integrator uses them instead of the earlier reviews of arXiv 2304.08953 (C13-R2) and doi 10.1080/09298215.2024.2423610
   (C18-R3). The count falls from 392 to 390. Renaming that list to `proposed_links` restores 392 (tried on a copy). The file
   is another reader's, so it was not changed. The registers here were rebuilt with the list renamed in the copy.
2. **Source records.** `build_sources.py` makes a record only for a work in a claim file or in the novelty table of compared
   systems. None of these three fits either without a new claim entry or a new comparison. The builder needs a short list of
   works that are only cited. The hashes were recomputed from the archived files:

   | Key | arXiv | Version read | sha256 |
   |---|---|---|---|
   | Li2024music | 2406.15885 | v1 | 1c19b064cb5c9ad31a4c1410b0442c23e6f3f5ff1b2fe035ad1f7abdb6ad49c7 |
   | Zhang2023loop | 2310.12404 | v2 | 0732a5c7b0d537bf75360d9f9725ac363c9198bfc3e918157039d7fff6df2e76 |
   | Zhao2026failure | 2607.09510 | v2 | 46b37edda3fea4390cece98d2a0c664cf5aa7ea198273815fc5ee04781ab0b3e |

   The bibliography entry for Zhao2026failure was added. `--check-release` reports 4 problems: these three keys and the count
   in point 1.
3. The 44 PDFs that were missing from the archive are there now, with the right hashes. A rebuild of `sources.json` would raise the
   verified copies from 626 to 670. That rebuild was not committed.
