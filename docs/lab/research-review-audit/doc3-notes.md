# Document-only items, batch doc3 (2026-12-12)

Items: RP-589, RP-590, RP-384, RP-392, RP-374, RP-189. Status per item: [doc3-items.tsv](doc3-items.tsv).
Text changes for files other people are editing: [doc3-patches.tsv](doc3-patches.tsv).

## RP-589 and RP-590: claim nodes C01 to C18 against their records

How: each correction named in the two items was looked up in its claim record (link status, directness, contrary entry,
reason text). Counts come from `claim-evidence-matrix.csv`. Claim and reason wording of each node was read against
`revised_claim` and `revised_text`. `tools/integrate.py` (it has no network code) was rerun.

**Corrections in the records.** All corrections in the 18 lists are in the records, or were replaced by a later review.
Nothing had to be added. The cases that no longer read as the item words them:

- C01: Music Atelier now supports repeatability (moved to C20 with the old C01-R3), so its C01 locator is gone.
- C05: StruSpec was screened and is a counted C05-R3 link. C12: "PBS" is Persistent Billable State (arXiv
  2609.28585); its figure is worded as contained in offline replay, as asked.
- C10: PAPILLON and C15: the MPB Corpus are counted, but the 2026-12-07 source audit made them indirect.
- C13: the duplicate Sequence Tutor entry left C13-R3 only. The C13-R1 contrary entry is a different reason and stays.
- C14: Emmerich and Bussemaker are counted, as asked. C16: Makris 2022 is counted for rated fit.
- C17: Van Balen 2013 is context, Van Balen 2015 stays a counted indirect link.

**Counts.** The matrix rebuilt from the records equals the committed one. Wrong counts stood in nodes C05, C10, C11 and C17
(all older than the source audit) and are corrected. C16 was right (18 counted, 11 direct). C02 now states its counts.

**Wording.** Seventeen places in the nodes said more than their record. They now use the weaker wording of the record: C01 (validated,
not typed), C05-R2, C07 (can keep; who locks bind), C10-R2 to R4, C11-R2, C12 (money is only estimated; resend below the
application untested), C13-R3, C15 (settable), C17-R1 and R2, C18-R1 and R2. No claim became stronger.

**Where the exact old and new text is:** [doc3-node-edits.tsv](doc3-node-edits.tsv) (31 rows, `\n` for a line break). It covers
12 nodes and five short rows of `argument-map.md`, so the edits can be carried to the shortened nodes.
In the records, only dated count sentences changed (C03-R1 note, C09 and C17 gaps), each with a wording_log entry.

Not changed: the seven uncounted links whose record and matrix directness differ. They do not affect a count and are
listed in [directness-disagreements.md](directness-disagreements.md). Nodes C19 and C20 are outside both items.

## RP-384: register lint leftovers

Every RP-384 row of `lit-register-left.tsv`, plus the rows the lint had left open, has a state and a reason in
[doc3-register-state.tsv](doc3-register-state.tsv): 28 fixed, 5 kept as right, 101 left.

- **Fixed now from records on disk:** the edition read for 44 works that had none (15 of them read as abstract
  only), the published version of 5 preprints (named in the venue field and marked "not read"), one full author list.
  Each change is in the `wording_log` of its claim file.
- **Already fixed by RP-261:** 15 author lists.
- **Left, tool work:** 83 venue types, the second SeraEdit row, two compared systems and the citing-data flags of
  i41207. All four come from code in `docs/lab/paper/tools`.
- **Left, not known from disk:** the edition of 7 works, the SCoRe author list, one Zenodo name and year, one name order.
- The C05 node no longer says that three OpenAlex ids are pending.

`integrate.py` was rerun. `build_sources.py` was not: it hashes the whole PDF folder, which this worktree does not have.
So `sources.json`, `sources.csv` and `SOURCES.md` still show the old values until its next offline run.
