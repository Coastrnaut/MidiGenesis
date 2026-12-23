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

## RP-392: method and related-work sources

[doc3-method-sources.tsv](doc3-method-sources.tsv) lists the 61 sources and rules the item names, each with its id, how much was read,
the note that says so, its key in the source register and its use in the paper.

- **In the register:** 9. CSyMR, four edit-fidelity works, and the four conceded findings (Barkley and van der Merwe, CooperBench,
  Tran and Kiela, OneFlow). All four conceded findings have a full-text record: CooperBench is counted under C04-R4, the other
  three are contrary entries, which is their right place because they argue against the claim.
- **Not in the register:** 52, of which 3 are the study's own rules and need no source. No source was added. The register is built
  from claim links, and none of these works has a locator and an entailment for a claim reason. Adding them needs either a
  "method source" list in the tool or a claim link written from a reading of the work.
- **Used in the paper but not cited:** the McNemar test and the Wilson interval. Their original papers were checked by
  bibliographic record only, so a citation should wait until the cited page is read. Newcombe 1998 and Hudak 2012 are in the
  manuscript's reference list but not in the register.
- **The study's own rules, no outside source:** show the exact McNemar test when min(f, g) <= 2; the bound by the larger stop share;
  how refused or interrupted paid calls count.
- **BS.1770-5:** read in full (b43). The older note b25 still says "record only". libebur128 is MIT by its licence file.
- **C05 and CSyMR:** already narrowed. The counterargument names CSyMR and what it measures. ScoreSpeak stays out (RP-757).
- **C04 study without an id:** it has two now, RP-331 and RP-560, which ask the same question. The lead may merge them.
- **Versions of record:** SeraEdit was read as the author's R1 manuscript because the publisher page refused access, and M6(GPT)3
  as arXiv v3. The manuscript says this for SeraEdit. Neither was compared with the version of record.
- **Comparisons not done:** constrained decoding against repair (one patch row adds this as a limit), and earlier music
  languages against MGL.

## RP-374: licence cells

**Since 2026-12-23 (RP-735)** [doc3-licences.tsv](doc3-licences.tsv) has one row for each licence statement, with the copy, the origin and the day, and no "unknown" rows:
see "Applied (group R66)" in [rp392-method-sources.md](rp392-method-sources.md). The text below describes the table as it was before.

`sources.csv` has 344 empty licence cells of 693 works. [doc3-licences.tsv](doc3-licences.tsv) has one row for each:

- **13 filled from records on disk.** Each row names the record. Three of them hold for the arXiv or deposit copy that was read, not
  for the published version, and say so.
- **330 "unknown (2026-12-12)" with a reason:** 195 have an OpenAlex record that gives no licence, 15 more have register data
  with an access status but no licence, 98 have no lookup on disk, 22 lookups found no record.
- **1 not applicable:** the project's own experiment X7, which is not literature.

Since 2026-12-13 `build_sources.py` reads this table (rulings §249). Before that: the cells in `sources.csv` were empty. `build_sources.py` filled them only from the OpenAlex cache, so it must learn to
read this table. An access status such as "green" is not a licence, so none was guessed from it.

**Corpus fingerprints:** not recorded. The owner approved OpenEWLD and Mutopia with conditions, and timed the download for when the
overlap audit needs them. The outcomes file of RP-245 records that nothing has been fetched.

**GM percussion table:** checked against two public lists on 2026-12-13 (rulings §249). Before that: not checked. The General MIDI 1 document is a member download that nobody has fetched. The "not
document-verified" mark stays. It is an owner question in `findings/RP-245-outcomes.tsv`.

## RP-189: one list of living documents

**The list of 22 in [lab-dispositions.md](../idea-inventory/lab-dispositions.md) wins.** It is the newest. A new section there shows how the
19 of the merge map becomes 22: nine shared, ten records or generated files counted apart, seven not merged yet, six shared
or new. The two older notes now point to it. The brief placed the 19 in `doc-count-40.md`; that note says 17, and the 19 is in
`rp-189/merge-map.md`.

**The count depends on what is counted.** 37 living documents with the planning figures for engineering and the root. 47 if records and
the generated outline are counted as well.

**Checked against the tables:**

- Every tracked file in the paper, audit and idea-inventory folders now has a row (93 added, readers not counted).
- No registration path is in a merge, trim or delete row.
- The parked documentation-system record is `keep-main`.
- 20 hash-pinned reread files are marked for deletion from main, against the older inventory. Flagged in the list; rows unchanged.
- `reviews.md` item 22 is closed (each file has a disposition) and item 21 is carried (the owner adds the PDF).

**Not checked:** files of `docs/lab` outside the three folders, code readers, the spec folders, and the engineering and root figures,
which are planning numbers of 2026-12-09. The acceptance text still says "research target = 19"; the lead has to change it to 22.
