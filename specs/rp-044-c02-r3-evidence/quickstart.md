# Quickstart: validate RP-044 (C02-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. `python -I -c "import json;r=json.load(open('lit/C02.json',encoding='utf-8'))['reasons'][2];print(r['id'],[(l['work_key'],l.get('merged_from'),l['entailment'][:9]) for l in r['links']])"`
   shows the merged links tagged "Clause a:".
2. Each merged `cache_sha256` equals the sha256 of its `docs/pdf` file.
3. `argument_note` has 4 or fewer sentences, and clause c names only Naruse et al.
4. `grep C02-R3 lit/screening-C02.csv` shows 3 new rows.

## Results (2026-12-03)

- C02-R3: counted 3 (Dai 2020 direct, Naruse 2022, Dai 2022), merged 3 (van Kranenburg 2020 direct-a, Sears 2017 direct-a, Sears 2014 indirect), dropped 0.
- Clauses (b) and (c) gain nothing new; (c) still rests on Naruse et al. alone.
- Status: implemented, awaiting re-review.

## Results (round-3 fixes, 2026-12-03)

Applied review-round3-C02 to C02-R3 in lit/C02.json (T018-T023):
- Naruse 2022 and Dai, Yu and Dannenberg 2022: directness direct (music-claim rule, lead, round 3).
- Sears et al. 2017: partial, context only, not counted; counterevidence now records the cello reversal and that half cadences were no more predictable than any root-position dominant.
- van Kranenburg 2020: quoted rules are the MTC (Dutch folk) set; long notes only; rests explain about 30% of boundaries in MTC and ESSEN.
- Sears 2014: musicians and nonmusicians differed for half and evaded cadences (40 listeners, 50 Mozart excerpts).
- argument_note: reviewer wording replaces "three merged studies ... beyond pop"; clause (b) rests on Dai 2022 alone, clause (c) on Naruse alone.
- Counts after round 3: 5 counted (Dai 2020, Naruse 2022, Dai 2022, van Kranenburg 2020 direct; Sears 2014 indirect); Sears 2017 partial.
- Search-log entry "RP-044 round-3 fix". The reviewer checklist (checklists/evidence.md) stays open for the independent reviewer.

## Results (red team RP-139, 2026-12-03)

- Verdict stands with one overstatement: clause (b) now "one VAE generator without position information did not reproduce this marking" (Dai 2022 Sec 4.1.1 verified: 4- and 8-bar phrases); clause (a) limits cadential harmony to pop and says long notes are corroborated in folk melodies.
- Dai 2022 link limitation rewritten; argument_note concedes (b) and (c) are unreplicated POP909 studies.
- reasons[C02-R3].redteam_response: 5 findings plus the must_answer (c: no replication found). Cenkerová 2018 not merged (no lead instruction; van Kranenburg already corroborates clause a).

## Results (round-4 review fixes, 2026-12-03)

- Dai, Yu and Dannenberg 2022: entailment and limitation now state the measured melodic tonic and that fixed-length VAE outputs were treated as phrases.
- C02-R3 clause (b): 'one VAE generator, whose fixed-length outputs were treated as phrases, placed the melodic tonic at phrase ends no more often than elsewhere (20-21% vs 35% in real phrases)'; note updated.
- redteam_response R3-F1 updated; R3-F5 recoded a -> c. Counts: R3 5 counted.
- Search-log entries tagged round-4; reviewer checklists stay open.
