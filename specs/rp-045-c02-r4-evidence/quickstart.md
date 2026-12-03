# Quickstart: validate RP-045 (C02-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `python -I -c "import json;r=json.load(open('lit/C02.json',encoding='utf-8'))['reasons'][3];print(r['id'],[(l['work_key'],l['directness'],l.get('merged_from')) for l in r['links']]);n=r.get('no_direct_search');print(len(n['queries']) if n else None,{q['source'] for q in n['queries']} if n else None)"`
   should show the merged links as indirect, at least 6 queries and at least 2 sources.
2. Each merged `cache_sha256` equals the sha256 of its `docs/pdf` file.
3. `argument_note` has 4 or fewer sentences and contains the concessions.
4. `grep C02-R4 lit/screening-C02.csv` shows 3 new rows; `grep "RP-045" lit/search-log-C02.jsonl` shows at least 3
   new queries.

## Results (2026-12-03)

- C02-R4: counted 3 (all indirect), merged links 4 (3 scout-llm indirect; StruSpec direct, music), merged contrary 1 (DJustify), partial 1 (Dai 2026), dropped 0; 2 search hits excluded.
- no_direct_search present (one line). Status: implemented, awaiting re-review.

## Results (round-3 fixes, 2026-12-03)

Applied review-round3-C02 to C02-R4 in lit/C02.json (T021-T025):
- argument_note: four of the six non-music links come from one group (Kambhampati, ASU), and Kamoi partly restates Huang; the travel contrast is GPT-4-Turbo with critics against GPT-3.5-Turbo self-reflection, with the benchmark's own checks as critics; StruSpec is counted and direct ("provisional" dropped) but compares localized with generic verifier feedback and has no self-check arm; DJustify is a ceiling case (98% already renderable).
- Limitations added: Gundawar (mismatched models, benchmark-evaluator critics), Guan (no self-critique arm; VAL against an expert-corrected model), Valmeekam-Marquez (not independent; one-group count).
- DJustify contrary bearing: ceiling point added.
- no_direct_search: reviewer text (no music study compares an external validator with self-critique).
- Counts after round 3: 7 counted (StruSpec direct; six non-music indirect); Dai 2026 partial; contrary Self-Refine, Dai 2026 App. G, DJustify.
- Search-log entry "RP-045 round-3 fix". The reviewer checklist stays open.
- T019/T020 (lead decisions) resolved by review-round3-C02 and the lead's round-3 message: StruSpec confirmed as a counted direct link (feedback half only, no self-critique arm), DJustify accepted as contrary; no_direct_search kept (rewritten), not retired, because the self-critique half still has no music evidence.

## Results (red team RP-139, 2026-12-03)

- Verdict concede: C02-R4 reworded to the proposed wording (validator more reliable than self-critique; self-critique fixes some errors, 40% to 55%; gain largely acceptance plus retries; a validator detects only encoded errors).
- Merged as R4 contrary (revision 3, redteam-RP-139), verified: Stechly et al. 2024 (Table 1), Banayeeanzade et al. 2026 (abstract), Lu et al. 2026 SIMMER (abstract).
- argument_note and no_direct_search updated (no music study compares a validator with self-critique or budget-matched resampling).
- reasons[C02-R4].redteam_response: 10 findings plus the must_answer (c).
