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

## Results (round-4 review fixes, 2026-12-03)

- R4 directness per its stated rule (mechanism tested in LLM agents): Valmeekam 2023, Huang 2024, Valmeekam-Marquez, Gundawar, Guan direct; Kamoi indirect (survey); lead_fix 'directness per C02-R4 rule (round-4 review)'.
- StruSpec access set to exactly 'full_text'; licence 'CC BY 4.0' in its own field, so it counts: R4 7 counted, 6 direct, 1 in music.
- SIMMER rewritten and conceded: frontier self-checks (Self-Refine >40% fewer failures; foresight 69-72% fewer latent failures) beat execution-feedback loops, which increased latent failures (Table 5).
- Stechly: call-matched k=15 (feedback beat resampling in Game of 24 36-38% vs 28% and Blocksworld; matched only at k=25); self-critique lowered accuracy in 3 of 4 domains. Banayeeanzade: oracle best-of-N, 10 hard of 40 problems, gpt-oss-120b.
- C02-R4 revised_text rewritten per reason_tests (acceptance test with retries; GPT-4-era scope; frontier self-checks; encoded errors only); argument_note, redteam_response R4-F3/F4/F5/F6/F7 and must_answer updated.
- Reviewer's five music-resampling queries (3 Crossref, 2 arXiv) logged tagged RP-045; no_direct_search updated and the unbacked red-team parenthesis dropped.
- Search-log entries tagged round-4; reviewer checklists stay open.
