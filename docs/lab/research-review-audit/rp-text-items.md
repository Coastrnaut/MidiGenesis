# Text and citation items RP-293, RP-588, RP-261 (2026-12-12, EST)

Each finding was checked again against the files after the paper edits of 2026-12-12. MS is `docs/lab/paper/manuscript.md`,
TR is `docs/lab/paper/technical-report.md`, EV is `docs/lab/paper/evidence/literature/`. P numbers are rows of
[manuscript-patches.tsv](manuscript-patches.tsv). "Fixed before" means the text was already right when this check
started. No web lookup was made. `integrate.py` ran without any difference before the first edit and was run again after
each item.

`SOURCES.md`, `sources.csv` and `sources.json` were rebuilt offline with `build_sources.py`. The PDF folder is not
present in this worktree, so the build used the file names and hashes already recorded in `sources.json`. Run that way
on the unchanged records, it gave the committed files byte for byte. The PDFs were not hashed again.

## RP-293 Manuscript wording and citation patch queue

| Finding | State | Place and note |
|---|---|---|
| i4130 C18, node, RQ18 | fixed before: `C18.json` claim, `argument-map.md`, `deviations.md` item 17, MS 10.1. Fixed now: the C18 node and TR Section 4, row "album layer" | Both still said that the layer has no palette or near-duplicate check. They now name the later evidence build 3190b5597 and say that none of this has a result (source: `C18.json`) |
| i41122, i41128 metrics and typicality | typicality sentence (P24) and Lattner in C02-R1: fixed before. Fixed now: Ritchie (2007) in TR Section 10 "Typicality", Lattner, Grachten and Widmer (2018) in TR Section 3.1, both added to the MS reference list | Both are counted links that were read in full text (C19-R4, C02-R1). The finding's wording "every metric is a typicality measure" is refused: the reviewer rejected it (P24 note) |
| i41200 published editions | fixed before | P25, P26 and P27 are in `C06.json` and `C19.json` in other words; the old text P25 and P26 still match is only in a change log and must stay. None of the 26 MS references marked "Preprint" has a published edition in the stored lookup (`archive/review-wave2/citation-health.json`). Six of the 26 are not in that lookup (added later), and two have no arXiv number to match: **open**, needs a web lookup |
| i42351 X8 disclosure | fixed before; status rows fixed now | MS Section 5.8, Table 7, Section 8.2 item 17; TR Table T15. REV-04, 1.2-3 and 5.4-b in `rev18-reconciliation.md` are now "done" (P29 to P31) |
| i7521, i7534 reviewers' wording C12 to C20 | fixed before | All nine nodes carry a closed check line. `integrate.py` rerun now |
| i7649 key `jr2016further` | fixed now | `C08.json` (P28); the key is `Hajic2016further`. `reviews.md` keeps the old key as history |
| i10724 patch queue and CS-12 | fixed before | CS-12 is in MS Section 10.3 and `candidate-studies.md` (P32, P33). Slots G, I and K belong to other agents and were not checked |

The Dai 2021 DOI question carried over from RP-269 is settled: the record, the bibliography and the source list all give
10.5281/zenodo.5574609.

**Proposed status: done.** Evidence: all seven findings answered, REV-04 closed, `integrate.py` rerun; one leftover check
(published editions of eight newer preprints) needs a web lookup.
