# Contract: merged evidence record (RP-102 → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`. A merged item is acceptable for re-review when:
1. its `work_key` (or preprint/published twin) is not already in C17-R1 `links` or `contrary`;
2. `revision` = 3, `merged_from` names the scout, `music_domain` set, all scout fields preserved;
3. `verification.identity` names the registry record checked; title, authors, year and venue match it;
4. the PDF exists in `docs/pdf/` and its sha256 equals `cache_sha256`;
5. `locator` was read by the implementer; `finding` paraphrased in at most 2 sentences, quotes < 15 words;
6. support items sit in `links` with `directness` by the umbrella definition; limiting items in `contrary` with `bearing`;
7. `review_status` = `"awaiting re-review"`.

The reason is complete for this feature when: 3 counted links kept; existing directness equals the matrix labels;
`argument_note` <= 4 sentences crediting de Berardinis et al. with multi-level structure only and conceding Museformer
and NotaGen; `no_direct_search` one-line string with >= 6 tagged queries over >= 2 sources; every decision in
screening; `trace.md` lists every field change. Status reported as "counted 3 + merged pending M".
