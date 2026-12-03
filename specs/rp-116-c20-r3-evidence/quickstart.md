# Quickstart: validate RP-116 (C20-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C20.json',encoding='utf-8'));r=d['reasons'][2];print(r['id'],[(e['work_key'],e.get('merged_from'),e.get('music_domain')) for e in r['links']],len(r['contrary']))"`
   shows the merged Sturm entry (if it passed) with `music_domain` true.
2. `sha256sum ../../pdf/repro-sturm-gtzan-1306.1461.pdf` equals its `cache_sha256`.
3. `argument_note` at most 4 sentences; `argument_note_revision` 2.
4. `grep RP-116 lit/search-log-C20.jsonl | grep -c "contrary search"` is at least 6, over at least 2 sources; or the
   note has no "no contrary" statement.
5. `grep RP-116 lit/screening-C20.csv` shows the candidate's row and any screened contrary hits.
6. Other reasons and claim-level fields equal the pre-edit snapshot; `verification.md` has the candidate's row.

## Results (2026-12-03, RP-116 implement)

- C20-R3 links: the 3 existing entries plus 2 merged.
  - Sturm: scout-repro, direct, music, preprint.
  - Clark et al.: rp-116-search, indirect.
- C20-R3 contrary: 0 existing plus 2 merged from rp-116-search (Serra-Garcia and Gneezy; von Hippel), both indirect.
- The contrary search ran 7 queries over Crossref and Europe PMC (OpenAlex quota exhausted; DBLP refused automated
  access). All are logged and tagged RP-116.
- There are 6 RP-116 screening rows. The note has 4 sentences; `argument_note_revision` is 2. "No contrary study" is
  removed.
- Other reasons and the claim-level fields equal `before-rp116.json`.
- Status: counted 3 + merged pending 4 (links 2, contrary 2). 1 music link (Sturm). Implemented, awaiting re-review.

### Results - T017 and red team RP-157 (Phases 7-8, 2026-12-03)

- T017: OpenAlex W3102568015 confirms Sturm arXiv 1306.1461 (title, author, 2013). The OpenAlex title search hit the
  daily budget (no funds added); Crossref found no published version (Sturm 2012, ACM, is a different earlier paper).
- Counted links unchanged: Dacrema, Melis, Musgrave (3, direct). Sturm (music) and Clark (indirect, now labelled uptake)
  provisional.
- Merged contrary, awaiting re-review (redteam-RP-157, revision 3): Pawel et al. 2023 (indirect; eLife version
  recorded), Henderson 2018 and Bouthillier 2021 (direct; same verified copies as RP-115). Excluded: Aczel 2018 (no OA
  copy), Lakens 2017 (method primer).
- Status supported -> conceded; revised_text adopted verbatim; argument_note revision 3 (4 sentences, 184 words).
- redteam_response: 15 items (c 12, b 2, plus verdict c). Must-answers give configuration and runs for MG-286, MG-287,
  the Qwen tool-loop runs and the P1a refusals; only the MG-286 A2 vs A1 null has an interval (r -0.33 to +0.34);
  none had a preregistered equivalence bound.
- Validation: C20.json parses; C20-R1, R2, R4 and claim fields unchanged by this feature; CSV 7 columns.

### Results - round-3 re-review fixes (Phase 9, 2026-12-03)

- Expected after review: C20-R3 4 counted / 4 direct (Dacrema, Melis, Musgrave, Sturm GTZAN preprint).
- argument_note revision 4: "(provisional, preprint)" -> "(preprint)"; "(merged, provisional)" removed; favourable-subset
  concession and Pawel design condition kept.
- Clark et al. 2023: count_status not counted (uptake). Bouthillier R3 verification note corrected to R3.
- `round3_review_response` (6 items). Validation: C20.json parses; R1, R2, R4 equal fix-c20b/C20.before-r3.json;
  revision-3 links keep source_url, full_text, cache_sha256 (revision<3 Dacrema, Melis, Musgrave lack a source_url field,
  pre-existing).
- Checklist gate: evidence.md 16 unchecked reviewer items; continued under the lead's standing proceed.
