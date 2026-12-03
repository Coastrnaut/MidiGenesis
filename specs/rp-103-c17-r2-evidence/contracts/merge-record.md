# Contract: merged evidence record (RP-103 → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`. A merged item is acceptable for re-review when:
1. its work is not already in C17-R2 `links`, `contrary` or `dropped_links` (any key; preprint and published once);
2. `revision` = 3, `merged_from` names the scout, `music_domain` set, all scout fields preserved;
3. `verification.identity` names the registry record checked; title, authors, year and venue match it;
4. the PDF exists in `docs/pdf/` and its sha256 equals `cache_sha256`;
5. `locator` read by the implementer; `finding` at most 2 sentences, quotes < 15 words;
6. `directness` = `indirect` unless the umbrella definition is met (symbolic music or LLM music generation);
7. `review_status` = `"awaiting re-review"`.

The reason is complete for this feature when: 5 of 5 scout entries decided; `argument_note` <= 4 sentences keeping the
Huron corrections and conceding the non-monotonic preference; every decision in screening; `trace.md` lists every
field change. Status reported as "counted 2 + merged pending M".
