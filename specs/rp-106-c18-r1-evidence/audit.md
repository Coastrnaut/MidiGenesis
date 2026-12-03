# Audit: RP-106 (C18-R1) implementation trace

Date: 2026-12-03. Worker: RP-106 implement. Merged items stay unreviewed until the lead's independent re-review.

## Candidate verification

| Check | Candidate | Source | Result |
|---|---|---|---|
| Identity | Flexer and Schnitzer 2009 | OpenAlex W2170096380 | Title, authors (Flexer; Schnitzer), 2009 and DOI 10.5281/zenodo.849592 match |
| Identity | same | DOI resolution and Zenodo API | 10.5281/zenodo.849592 and 849593 both resolve to record 849593 (concept 849592); meeting SMC2009, Porto, 23-25 July 2009 |
| Hash | same | `docs/pdf/smc2009-flexer-album-artist-effects.pdf` | sha256 recomputed, equals `3fb51fc5...7294e22` |
| Locator | same | cached text, Sec 4.1 Table 4, Sec 5 | G1: 27.87% same album, 35.76% other albums of artist, album precision 13.86%, artist precision 8.14%; FP: 2.24% same album (no album effect) |
| Duplicate | same | C18-R1 links and contrary | Not present; Flexer 2007 (`ismir:2007-341`) is a different study and dataset |
| Outcome | same | `lit/C18.json` C18-R1.links | Merged: direct (audio), `music_domain: true`, `revision: 3`, `merged_from: scout-music` |

Corrections to the scout entry: the rhythm (fluctuation pattern) feature showed no album effect (scout: "almost no"); the
authors' production and mastering attribution (Sec 5) was added to `counterevidence`; the shared first author with
Flexer 2007 was added to `limitations`; locator extended with Sec 5.

## Round-2 wording check (T009)

| Round-2 comment (independent-rereview-round2-c) | Current note before RP-106 | Result |
|---|---|---|
| Say classifiers do markedly better when test songs share albums with training songs (album effect), attributed largely to production | Present verbatim in sentence 1 | Kept unchanged |
| Same-album conditions also change training composition | Present in sentence 1 | Kept |
| Kim et al. hypothesise with one example rather than show it | Present in the concession sentence | Kept; Flexer and Schnitzer's own production attribution added |
| MIDI palette analogue untested | Present | Kept |

The review-fix pass (f274dff4) had applied the edits; RP-106 only added the merged study (4 sentences).

## Closure

C18-R1: counted 4 (2 direct) + merged pending 1 (direct, audio). Status: implemented, awaiting re-review.
Ledger baseline 2/0 is below the counted 4/2 (reported to the lead; ledger not edited).
Reviewer checklist `checklists/evidence.md` left open for the independent reviewer (noted, proceeded per standing decision).
