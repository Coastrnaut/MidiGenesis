# Draft: `paper/sources.md` (file 7 of the final research documentation set)

Research draft, 2026-12-09. Plan: [rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md), section 6.1
row 7 and the `sources.md` rows of section 6.2. Status: proposal. No paper file, tool or generated register was
changed.

This draft has two parts:
- **Design note** (this part). How `sources.md` is built, the generator change for Round 8, and the count check.
- **Method section** (from "Part A" down). The hand-written text that will open `sources.md`, in full.

---

## Design note

### Shape of the file

`sources.md` is one file in two parts:

| Part | Content | Who writes it |
|---|---|---|
| A. Literature method | protocol, search design, access, screening, verification and counting rule, the directness rule (REV-02), red teams and reviews, the archive check (REV-01), the 2026-12 currency sweep, limits | hand-written (this draft) |
| B. Source register | summary counts, works by claim, compared systems, works without an open PDF, recorded hashes not found | generated, today written to `SOURCES.md` by `docs/lab/paper/tools/build_sources.py` |

A fixed marker line separates the two parts:

```
<!-- generated register below: written by the source-register tool; do not edit by hand -->
```

The generator rewrites only what follows the marker. Part A is never touched by a tool. The 707 rows are not
copied by hand.

`sources.json` and `sources.csv` stay as data until their readers move (plan section 6.2). They are not
documentation and are not counted in the 11 files. `bibliography.bib` is written by `tools/integrate.py` and stays as
data for the same reason (`scripts/experiments/citations.py` reads it).

### Round 8 note: the generator change

Tool changes are not tonight's work. This is the exact change for Round 8. Line numbers are those of
`docs/lab/paper/tools/build_sources.py` at the current research/paper head (769 lines).

| Where | Today | Change |
|---|---|---|
| line 5 (docstring) | "Writes ... sources.json, sources.csv, SOURCES.md." | name `sources.md` and the marker rule |
| line 690 | `L = ["# Source register (generated)", "",` | first line becomes the marker, then `"## Part B. Source register (generated)"` |
| line 696 | `"## Summary"` | `"### Summary"` (one level down, under Part B) |
| line 719 | `"## Works by claim"` | `"### Works by claim"` |
| line 727 | `f"### {c}"` | `f"#### {c}"` |
| lines 745, 750, 758 | `"## Compared systems ..."`, `"## Works without ..."`, `"## Recorded hashes ..."` | `"### ..."` each |
| line 765 | `open("SOURCES.md", "w", ...).write(...)` | read `sources.md`; stop with an error if it is missing or holds no marker line, or holds it twice; keep every byte up to and including the marker; replace the rest with the generated lines; write back |

Rules for the new write (line 765):
- Never create `sources.md` and never write Part A. A missing marker is an error, not a reason to rebuild the file.
- A run that changes nothing leaves the file byte-identical.
- `--offline` behaviour and the flat `docs/lab/pdf` rule are unchanged.

Readers that must move in the same change:
- `scripts/experiments/citations.py` line 212 reads `SOURCES.md` and takes the **first** match of
  `counted links:\s*(\d+)`. Lines 5, 392 and 441 also name `SOURCES.md`. Change the file name to `sources.md` and
  search only after the marker line. Part A must never contain the lower-case text "counted links" followed by a
  colon and a number. This draft avoids it.
- `tests/r6/paper/citations/test_citations.py` lines 213-214 edit the fixture's summary line. Its fixture
  `tests/r6/paper/citations/fixtures/paper/SOURCES.md` is renamed to `sources.md`, with a Part A stub and the marker
  added, and `tests/fixtures/pins-manifest.json` is updated for it.
- Links to `SOURCES.md` in `docs/lab/paper/README.md` (lines 14 and 49) and `docs/lab/paper/reviews.md` (line 84).
- After the change: delete `SOURCES.md` (history stays in git).

If the Round 8 port lands first, the same behaviour goes into `mg_paper sources build` (R8-27 in
`docs/lab/engineering/rounds/round8/round8-master-plan.md`, which replaces `build_sources.py`). The marker rule, the
first-match rule in the citation check and the fixture rename then apply to the C++ tool and its tests.

### Count check

Read-only, `python -I`, run from `docs/lab/paper/` on 2026-12-09. Inputs: `sources.json` (generated 2026-12-09)
and `evidence-register.json`.

```
python -I -c "import json,collections as C
s=json.load(open('sources.json',encoding='utf-8')); e=json.load(open('evidence-register.json',encoding='utf-8'))
c=[l for l in e['links'] if l['counted']]
d=lambda l:(l.get('review') or {}).get('directness') or l.get('directness_worker')
print(len(s['works']),len(c),len({l['work_key'] for l in c}),C.Counter(d(l) for l in c))"
```

| Measure | sources.json | evidence-register.json | Expected |
|---|---|---|---|
| Works in the register | 707 (`works` list and summary) | - | 707 |
| Counted links | 392 (summary; 392 uses with verdict `counted`) | 392 (`counted` true; `verifiedLinks` 392) | 392 |
| Distinct works with a counted link | 317 (summary; 317 works with a counted use) | 317 | 317 |
| Indirect counted links | 196 (directness of the counted uses) | 196 (review directness, else worker) | 196 |
| Direct counted links | 196 | 196 | - |
| Reasons with 2 or more counted links | - | 80 of 80 | - |

All four required counts match.

---

# Part A. Literature method

*(Hand-written. Everything from here to the marker line is the opening of `paper/sources.md`.)*

## A.1 What this file is

This file is the paper's source register and bibliography in one. It has two parts:
- **Part A** says how the literature was found, read, checked and counted. It is written by hand.
- **Part B** lists every work. A tool writes it from the claim records; it is never edited by hand.

Each work in Part B has:
- its **identity**: authors, title, year, venue, DOI, arXiv id, OpenAlex id;
- its **edition**: which version was read (preprint or published, and the arXiv version where known);
- its **directness** for each reason it serves: direct or indirect;
- its **access class**: whether the full text was read, whether a lawful open PDF exists, and whether a cached copy
  matches the recorded hash.

All reviews and audits named here were AI-assisted passes. None is a human expert review.

## A.2 Counts

As of 2026-12-09. Part B carries the same numbers in its summary.

| Measure | Count |
|---|---|
| Works in the register | 707 |
| Works with at least one counted link | 317 |
| Works used only as contrary evidence | 311 |
| Compared systems (novelty matrix) | 16 (17 records: SeraEdit has two editions) |
| Proposed links (claim, reason, work) | 495 |
| Counted links | 392 |
| Counted links rated direct | 196 |
| Counted links rated indirect | 196 |
| Contrary entries (never counted) | 537 |
| Claims / reasons | 20 / 80 |
| Reasons with 2 or more counted links | 80 |
| Works read in full text | 663 |
| Works read from the abstract only | 44 |

Verdicts per use: 392 counted, 98 partial, 4 unreviewed, 1 not counted, 537 contrary.

## A.3 Protocol

The protocol was set before the searches (`protocol.md`, 2026-12-03). In short:
- Each claim has four reasons. Each reason needs two or three distinct works whose findings support it.
- A work must be peer-reviewed or a clearly marked preprint.
- The full text must be read lawfully. The locator (page, section, table or figure) and a short paraphrase are
  recorded.
- An abstract-only reading stays provisional and does not count.
- An independent reviewer checks identity, the locator, the finding and the entailment.
- Contrary findings are sought for every claim and recorded, not just support.
- If a reason cannot be supported honestly, it is narrowed, replaced or blocked. Counts are never padded.

Every link must pass two tests:
- **Because test.** "Claim, because Reason" is a sensible argument.
- **Why test.** The finding answers "why should a reader believe this reason?". Topical relevance alone fails.

What is not literature:
- This repository's own documents, tests and experiments. Their results go to `experiments.md` only.
- Marketing, blogs, documentation pages, opinion-only pieces and generated citations.
- Standards (MIDI 1.0, MusicXML, W3C PROV). They are kept as `standard` and never fill a scholarly slot.

## A.4 Search design

Registered 2026-12-03 before screening (RP-004, `search-design.md`).

**Sources.** Access was probed first (`access-probes.jsonl`, 8 probes):
- OpenAlex works search, with the owner's key sent only as a bearer header. No keyless call, also not after a 429.
- Crossref for DOI identity. DataCite and Europe PMC as fallbacks.
- The arXiv API (https, at least 3 s between calls), the ACL Anthology, ISMIR proceedings pages and publisher open
  access pages.
- Web search and page fetches through the agent tools.
- Semantic Scholar was blocked (429, no key). Citation chaining used OpenAlex `cites:` and `referenced_works` instead.

**Cutoff and coverage.**
- First search date 2026-12-03. No lower year bound.
- Foundational work is included on purpose, as is recent work from 2023-2026.
- Coverage is not claimed to be exhaustive. It is bounded by the sources above, query budgets (at most 60 OpenAlex
  searches per worker) and lawful full-text access.

**Unit of search.**
- One query family per reason: the reason's key terms, synonyms and a domain term (music, symbolic, MIDI, LLM,
  software).
- Each family has at least one query aimed at contrary or null results ("fails", "does not improve", "limitations",
  "negative result").
- Backward and forward chaining from each included work, one hop per reason unless coverage is thin.

**Deduplication.**
- Key order: DOI, then arXiv id, then ACL id, then normalised title plus first author plus year.
- A preprint and its published version share one work key and count once. The published DOI is preferred.

**Exclusion.** Duplicate versions, off-topic works, opinion-only pieces, marketing, documentation pages, generated
citations, this repository's own material, and retracted works (checked through Crossref update and relation
fields).

## A.5 Searches and screening

Two kinds of search ran: claim workers looking for support and contrary findings, and red teams looking only for
evidence against each claim.

| Record | Count |
|---|---|
| Claim-worker queries (`search-log.jsonl`) | 1,392 lines, 2026-12-02 to 2026-12-09 |
| Claim-worker screening decisions (`screening.csv`) | 1,200 rows on 866 distinct works |
| of which include / exclude / contrary / defer | 856 / 323 / 15 / 6 |
| by stage: full text / title / title and abstract / abstract / not screened | 979 / 101 / 62 / 55 / 3 |
| Red-team queries (`search-log-redteam-*.jsonl`, 23 files) | 2,701 lines |
| Red-team screening decisions (`screening-redteam-*.csv`, 23 files) | 20,852 rows: 377 include, 20,475 exclude |
| Scout searches by topic (`candidates/`) | 8 files, kept with their empty results |

The most used discovery sources in the claim-worker log were OpenAlex (about 490 queries), Crossref (about 310) and
arXiv (147). The rest were DataCite, web search, Europe PMC and local cache lookups.

Screening counts decisions, not works. One work can be screened under several reasons.

## A.6 Verification and the counting rule

A link counts only if all of these hold (the `countable` rule of `tools/integrate.py`):
- the full text was read (`access = full_text`);
- the locator and the finding are recorded;
- an independent review records identity ok, locator checked, finding accurate and verdict `supports`;
- for links added in round 2 and later, a cached source hash (`cache_sha256`) and its source URL are recorded;
- it is not a duplicate of the same study within the reason.

Directness plays no part in whether a link counts.

Contrary entries are never counted. Abstract-only links and links with a `partial` or missing review are listed in
Part B with their verdict, apart from the counted ones.

Identity was resolved through Crossref, the arXiv record, the ACL Anthology or the publisher page. A DOI or OpenAlex
id establishes identity, not support.

## A.7 Edition and access class

**Edition.** The work key joins a preprint and its published version. The record says which one was read: for
example "published (arXiv v2 read)" or "accepted manuscript; page numbers are manuscript pages". Locators refer to
the edition that was read. 358 works carry both a DOI and an arXiv id. Where an arXiv PDF link is given, its version
is pinned when known (199 of 462 arXiv links), from the cache file name, the worker's note or the cached bytes.

**Access class.** Part B shows three things per work:
- **Read:** full text (663 works) or abstract only (44).
- **Open PDF:** how a lawful direct PDF link was found. `cache-match` (the link's bytes hash to the cached copy),
  `arxiv`, `acl`, `manual` (a recorded direct PDF link), `openalex-oa`, or `none` (60 works, no lawful direct PDF
  found). Licence is known for 360 works.
- **Cache:** `hash-verified` (a cached file has the recorded sha256; 619 works), `name-only` (cached under the
  expected name, no recorded hash; 23), `hash-not-found` (recorded hash, no cached file has it; 20), `not-cached` (45).

The source of every one of the 392 counted links has a hash-verified cached copy. 374 counted links also have an
open PDF link.

Cached copies live in the gitignored flat folder `docs/lab/pdf/`. They are not redistributed. A private copy is kept
in the owner's private archive repository. Paywalls were never bypassed.

## A.8 Directness rule (REV-02)

The rule, from the round 2 addendum of the worker brief, as REV-02 applied it:
- A link is **direct** if the study itself tests the reason's mechanism on symbolic music or LLM-driven music, or
  tests the exact property the reason names.
- Analogues from other domains (databases, code agents, privacy) are **indirect**.
- For the LLM claims (C04-C06, C10-C12), a study is direct when it tests the mechanism in an LLM setting.
- Surveys and position papers with no test of their own are indirect.
- A per-claim rule may narrow this. The reason is then recorded in `directness_note`.
- Borderline cases are rated indirect.
- Directness is a question of mechanism and domain. A gap in scope or support belongs to the verdict (`partial`), not
  to directness.

A reason may close without a counted direct link only after a logged no-direct trail: at least 6 queries across at
least 2 sources (synonyms, older and 2023-2026 work, one chaining step) that found none.

**How it was applied.**
- **REV-02 (2026-12-07).** One audit pass per claim read each of the 392 counted links at its source, with one lead
  spot-check per claim (20 checks, all agreed). 50 directness ratings changed, nearly all direct to indirect. Result:
  196 direct, 196 indirect. 258 links support their reason only in narrower wording. No link failed to support its
  reason, and no reason lost all its support.
- **Directness disagreements (2026-12-09).** Every link's directness in the claim records was compared with REV-02.
  On counted links there were 0 disagreements of 392. Three flagged cases were all uncounted links.
- **Uncounted direct ratings (2026-12-09).** The 45 uncounted links marked direct that REV-02 had not rated were rated
  by the same rule. 10 changed (8 direct to indirect, 2 indirect to direct). No count moved, because none of them is
  counted.

## A.9 Red teams and independent reviews

**Red teams.** Each claim had a blind opposing literature review (RP-138..157), plus follow-up rounds: 23 red-team
files. Each red-team finding gets an answer with one of four types:
- a: rebuttal with verified evidence;
- b: narrower wording;
- c: stated concession;
- d: drop or replace the reason.

Across the 20 claims the red-team register records 1,257 answered red-team items: 52 a, 435 b, 749 c, 28 d (a few
items carry two types). The answers and the wording changes they caused are in each claim's record and in
`assertionoutline.md`.

**Independent reviews.** 125 review files, rounds 2 to 17, re-reviews included. Rounds 15 and 16 were two referee
waves by discipline (agents, ethics, HCI, MIR, statistics, systems; computational creativity, DAW, law, programming
languages, research software). Round 17 records the REV-02 audit. The review verdict per link is what Part B shows.

## A.10 Source archive check (REV-01)

REV-01 (2026-12-07) checked that every counted link points at real, matching bytes.
- Both repositories were pinned: this repository's research branch and the owner's private PDF archive.
- The archive's 868 PDFs match their index on the actual bytes. They hold 807 distinct contents (58 groups of
  byte-identical files under different names) and one empty file.
- All 392 counted links were located: 363 exact in the archive, 18 exact outside it (non-PDF full texts or earlier
  audit copies), and 11 by a single-edition check. None was unavailable.
- Follow-ups done: the 11 missing hashes were recorded, the 22 works held only locally were backed up to the archive,
  and the register's cache summary was regenerated.
- Open: the empty file in the private archive (owner).
- Rule kept: archive coverage is reported in distinct hashes, not file names.

## A.11 Currency sweep, 2026-12

A last sweep (2026-12-09) looked for primary works dated 2025-10-01 to 2026-12-09 not yet in the register. It covered
five areas: LLM symbolic-music generation with plans; LLM tools and agents for music; scoped and locked-region
editing; evaluation of symbolic music; and reproducibility of LLM experiments.

**Search.** 27 OpenAlex queries (dated from 2025-10-01, 25 results each) and 16 arXiv queries sorted by date. Then
one record retrieval per candidate. Candidates already in the register were dropped by DOI, arXiv id and title.

**Result.** 56 new works were tabled from their abstracts: 27 peer-reviewed or venue-accepted, 29 preprints, theses or
reports.

**Integration.** The research lead picked 10 of them for C01, C04, C05, C06, C07, C13 and C20. Each was checked
against its own record (arXiv, Crossref, OpenAlex) and read in HTML full text where one exists.
- They entered as 12 entries: 10 contrary entries (qualifiers or partial contradictions, stance mixed) and 2
  supporting links for C07-R4.
- The 2 links are unreviewed and have no cached hash, so they do not count.
- Directness follows the REV-02 rule.
- Red-team answers were recorded (round "lit sweep 2026-12", ids LS-nn).
- C05 and C20 were narrowed. C05 now says that tool access by itself is not enough. C20 now says LLM results are
  recorded but not shown to be reproducible: the hosted API path often fails to repeat, and local repeatability is
  untested here.

**Effect on counts.** Works went from 697 to 707, proposed links from 493 to 495 and contrary entries from 527 to 537.
Counted links (392), works with a counted link (317) and indirect counted links (196) did not move.

## A.12 Limits

- Coverage is bounded by the sources, query budgets and lawful access. It is not exhaustive.
- Semantic Scholar was not used.
- Every reading, review and audit was an AI-assisted pass. There was no independent double reading and no human
  expert review.
- 44 works were read from the abstract only. None of them carries a counted link.
- Preprints are 33.5% of all works (237 of 707). Part B marks them by venue type.
- Directness ratings of uncounted links rest mostly on the record. Only 8 had a cached text extract.
- Counted links support their reason. Most support it only in narrower wording (258 of 392, REV-02). The claim
  wording in `assertionoutline.md` is the narrowed form.

## A.13 Records this file replaces

The method above merges `protocol.md`, `search-design.md`, the counts of `screening.csv`, `search-log.jsonl` and
`access-probes.jsonl`, the method and counts of `evidence/literature/`, and the summaries of
`rev01-archive-reconciliation.md`, `rev01-link-ledger.csv`, `directness-disagreements.md`,
`uncounted-direct-ratings.md`, `lit-sweep-2026-12.md` and `lit-sweep-integration.md`. Each removed file stays in git
history; `README.md` lists the commit of each.

<!-- generated register below: written by the source-register tool; do not edit by hand -->

*(Part B: the current `SOURCES.md` body, written here by the generator after the Round 8 change.)*
