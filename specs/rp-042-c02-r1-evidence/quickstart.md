# Quickstart: validate RP-042 (C02-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C02.json',encoding='utf-8'));r=d['reasons'][0];print(r['id'],len(r['links']),[l.get('merged_from') for l in r['links']])"`
   should print C02-R1 with at least 3 links, merged entries marked `scout-music`.
2. For each merged link, compare `cache_sha256` with `sha256sum ../../pdf/<cache_file>`. They must be equal.
3. Count the sentences in `argument_note`. There must be 4 or fewer.
4. Check for `any(l['directness']=='direct' for l in links)`, or for a `no_direct_search` entry with at least 6
   queries.
5. `grep C02-R1 lit/screening-C02.csv` should show one row per candidate.
6. Optional, lead only: `python -I tools/integrate.py`, then read `validation-report.md` after the re-review.

## Results (2026-12-03)

- C02-R1 links: counted 2 (Wang 2024, MELONS; both indirect), merged 1 (CAST, Sci Rep 2026, indirect, music_domain true, merged_from search-RP-042, found by the no-direct trail), partial 1 (Compose & Embellish, direct), dropped 2 scout candidates (MusicFrameworks, CM-HRNN).
- no_direct_search: present (10 queries, OpenAlex and Crossref). CAST was read in full after converge (T018) and merged.
- JSON parses; screening CSV keeps 7 columns; other reasons unchanged by RP-042.
- Status: implemented, awaiting re-review.

## Results after round-3 fixes (2026-12-03)

- Per review-round3-C02 and the lead's music-claim rule: Wang 2024 and MELONS relabelled direct (lead_fix); Compose & Embellish counted direct with caveats (one flat baseline, shared 8-bar prompt, SI rewards repetition, listener ratings carry the result); CAST direct by domain but partial, so not counted; its protocol problems are recorded as limitations.
- C02-R1: 3 counted links, all direct under the rule; CAST partial. The note follows only from the three counted links; CAST appears as a concession only.
- no_direct_search rewritten with the reviewer's text. T019 resolved by the review.

## Results (red team RP-139, 2026-12-03)

- Verdict narrow: C02-R1 revised_text adapted from the red-team proposed wording (trained generators; lead sheet or copied structure; one or two flat baselines per study; one 15-listener study; Schön & Tompits; unvalidated indicators; no LLM-written form plan); wording_log entry added.
- Merged as R1 contrary (revision 3, merged_from "redteam-RP-139"), verified from cached PDFs with matching sha256 and identity via DataCite/Crossref (OpenAlex not used): Kader & Karmaker 2025; Bhandari & Colton 2024 (earlier secondary-survey exclusion revised on lead instruction).
- Wang 2024: fidelity to a copied form. MELONS: PopMNet 2.31 vs 2.41 (Table 3 verified).
- reasons[C02-R1].redteam_response: 11 findings answered (b or c) plus the must_answer (c: no transfer claimed). Search-log entry tagged RP-042..RP-045 red-team RP-139.
