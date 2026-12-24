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
| i41200 published editions | fixed before | P25, P26 and P27 are in `C06.json` and `C19.json` in other words; the old text P25 and P26 still match is only in a change log and must stay. None of the 26 MS references marked "Preprint" has a published edition in the stored lookup (`archive/review-wave2/citation-health.json`). Four of the 26 are not in that lookup because they were added later (Khatchadourian and Franco, Laban et al., Rajesh et al., Rover et al.): **open**, needs a web lookup |
| i42351 X8 disclosure | fixed before; status rows fixed now | MS Section 5.8, Table 7, Section 8.2 item 17; TR Table T15. REV-04, 1.2-3 and 5.4-b in `rev18-reconciliation.md` are now "done" (P29 to P31) |
| i7521, i7534 reviewers' wording C12 to C20 | fixed before | Eight of the nine nodes carry a closed check line. The C13 node says "fixes applied (pending lead)", and `adversarial-review.md:436` keeps it open for the OpenAlex rerun under RP-150: **open** for the lead, not a wording fix. `integrate.py` rerun now |
| i7649 key `jr2016further` | fixed now | `C08.json` (P28); the key is `Hajic2016further`. `reviews.md` keeps the old key as history |
| i10724 patch queue and CS-12 | fixed before | CS-12 is in MS Section 10.3 and `candidate-studies.md` (P32, P33). Slots G, I and K belong to other agents and were not checked |

The Dai 2021 DOI question carried over from RP-269 is settled: the record, the bibliography and the source list all give
10.5281/zenodo.5574609.

**Proposed status: done.** Evidence: all seven findings answered, REV-04 closed, `integrate.py` rerun; two leftovers stay
open: the published editions of four newer preprints (web lookup) and the formal close of node C13 (lead).

## RP-588 Narrow the C19, C20 and validation claims

| Finding | State | Place and note |
|---|---|---|
| i21905 C19 | fixed before | `C19.json` claim, `argument-nodes/C19.md`, `argument-map.md` row C19, TR RQ19 note, MS Section 9 items 14 and 15. All say: recorded steps of the deterministic part, near-literal top-line overlap at an unmeasured error rate, licence labels are user declarations |
| i21910 C20 | fixed before | `C20.json` claim, `argument-nodes/C20.md`, `argument-map.md` row C20, MS Sections 5.1 and 7.2 and Section 9. All say: re-execution of the deterministic offline path on one machine and build, LLM results recorded but not shown to be reproducible, repetition is not replication |
| i22218 validation scope | fixed before in C05-R3, MS Section 3.2 and MS Section 9 item 3; fixed now in `argument-nodes/C05.md` (P05) | The node now says that a validator rejects proposals that break a checkable rule and does not show that accepted proposals are right |

README.md is slightly wider than the evidence on repeatability ("same build" without "same computer"). That is proposal
E1 in [engineering-wording.tsv](engineering-wording.tsv) and belongs to engineering; README.md was not touched.

**Proposed status: done.** Evidence: claims, nodes and the validation sentence all carry the narrowed wording; P05 was
the last missing place.

## RP-261 Citation keys and BibTeX author lists

| Finding | State | Place and note |
|---|---|---|
| i41312 duplicate keys | fixed before | All 124 references of the MS list (it also serves the TR) were parsed: no first author and year pair maps to two entries. Gao et al. 2023a and 2023b and Yang et al. 2026a and 2026b carry suffixes in both papers. The 313 keys in `bibliography.bib` are unique |
| i41501 author lists | fixed now for `bibliography.bib` | P13 to P23 applied in `C03`, `C05`, `C06`, `C11`, `C12`, `C16` and `C20.json` (11 works). Every author list in `bibliography.bib` now splits into separate people, with no "et al." and no surname-only entry |
| i41501, entries outside the bibliography | fixed now for 22 records, three **open** | Contrary and context entries in `C03`, `C05`, `C06`, `C08`, `C11`, `C12`, `C14`, `C15`, `C17`, `C19` and `C20.json` had the same faults. Sources of the names: the same names with other separators; another record of the same work; page 1 of the held PDF (arXiv 2402.18158, 2609.20812, 2505.12546, 2502.06876, 2607.11124, and the Shadbahr et al. 2023 article); or the OpenAlex answer stored in `sources.json` (arXiv 2409.03055, 2610.19525, 2511.05502 and doi:10.1371/journal.pone.0323964). Still short, because no PDF is held and no stored answer exists: arXiv 2409.12917, 2604.24890 and 2510.25506 |

Counts did not change: 392 counted links, 313 works, the same validation report and evidence matrix.

Display fault left **open** (tool change, not made here): `build_sources.py`, function `cite`, takes the last word of the
first author. Names written "Last, First" therefore show the first name in `SOURCES.md` (for example "Arpandeep et al.
(2026)" for Khatua et al., and "Jan et al. (2016)" for Hajic). The bibliography keys are right, because
`integrate.py` cuts at the comma.

**Proposed status: done.** Evidence: no key maps to two references, and all 313 author lists in `bibliography.bib` parse;
three uncounted records keep a short list until a source is at hand.

## RP-757, owner decision of 2026-12-12, about 13:05 EST (Neto and ScoreSpeak)

| Point | State | Place and note |
|---|---|---|
| `neto2026.pdf` unavailable | fixed now | Marked unavailable in `rev18-reconciliation.md` (two rows), `rev11-limitations-register.md` L03, `paper/reviews.md` REV-01 and `paper/findings-backlog.md` FB-040 (closed). The file in MG-doc still has 0 bytes and was not touched |
| Neto citations | nothing to remove | The empty file stands for a 2026 dissertation (`redteam-C18.json`). MS, TR, the claim files and the bibliography do not cite it. The two Neto et al. articles in C18-R3 (2024 and 2025) rest on their own held PDFs (`ax-2408.04383.pdf`, `neto2025.pdf`), so they stay. If the owner meant these too, C18-R3 loses two of its counted links: say so and it will be done |
| ScoreSpeak in the papers | fixed before | Neither MS nor TR cites it |
| ScoreSpeak in the claim files | fixed now | Taken out of C05-R2 (contrary entry, argument note) and of the C05 gaps. `removed_contrary`, the change log and the answer AB-02 keep the record. It was never counted, and no claim or reason text changed |
| Counts | fixed now | Contrary entries 535 to 534, works 694 to 693; counted links stay 392. MS Section 8.2 item 15 says so |
| Literature scope (XR-25) | fixed now | MS Section 8.2 item 18 still said that the owner had not accepted the narrower scope. The acceptance is in `xc28-owner-disposition-packet.md` ("Already decided") |

**Open:** line 19 of `SOURCES.md` says "all 540 contrary entries". The number is fixed text in `build_sources.py:719`, so
it needs a tool change. The other chores of RP-757 were not part of this task. **Proposed status of RP-757: partial.**

## RP-757, remaining chores (24 December 2026)

| Chore (finding) | State | Reason or place |
|---|---|---|
| `SOURCES.md` "all 540 contrary entries" (open above) | done before | `SOURCES.md` now says 534 contrary entries (lines 8 and 22); the fixed text in the tool is gone |
| Replace the empty `neto2026.pdf` in MG-doc (i7077) | owner | MG-doc is read-only for research; only the owner can replace the file. The paper already marks it unavailable |
| Narrowed literature-audit scope, XR-25 (i7588, i7593) | done before | The owner's acceptance is in `xc28-owner-disposition-packet.md`; MS Section 8.2 item 18 says so |
| Current-versus-historical engineering and cycle index from the ledger, CLEAN-05 (i7627) | engineering | Needs a generator over `.autonomy/ledger.json`; it is engineering-owned and outside the paper folders |
| Generate `sources.csv`, `SOURCES.md`, `assertionoutline.md` and the matrix on demand instead of tracking them (i7630) | waits for the cut | Tests, scripts and frozen records read these files by name (paper `README.md`, "What this package is"); untracking them belongs to the consolidation cut and the C++ rewrite of the two tools |
| Documentation header convention (i7636) | done now | Defined in paper `README.md`, "Header convention for research documents"; documents take it when next rewritten or merged, frozen records never |
| Refresh stale ledger baselines and the RP-105 title (i7711) | lead | Agents never edit `ledger.json`; the research lead does it with the next ledger commit |
| One paper artifact manifest from a committed generator for X1-X8, with exact commands and the unlogged X6/X7 analyze runs (i7793) | open | `artifact-manifest.json` is a record of the pinned run (`source_sha` f30c9b8df): it lists commands for X1-X3 and X5-X7 runs, X4 as "(pending)", no X8 and no post-hoc analyze commands. A generator is a new script, and the X6/X7 analyze runs cannot be logged without rerunning them; the record is not rewritten by hand |
| Back up `.autonomy/evidence` into MidiGenesis-out by robocopy (i6506) | engineering | An engineering heartbeat task outside the paper folders |

**Proposed status of RP-757: partial.** One chore done now, two done before, the other six listed with their owner.
