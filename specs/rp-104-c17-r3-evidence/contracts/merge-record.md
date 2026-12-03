# Contract: merged evidence record (RP-104 → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`. A merged item is acceptable for re-review when:
1. its work is not already in C17-R3 `links`, `contrary` or `dropped_links` (preprint and published once);
2. `revision` = 3, `merged_from` names the scout, `music_domain` set, all scout fields preserved;
3. `verification.identity` names the registry record checked; title, authors, year and venue match it;
4. the PDF exists in `docs/pdf/` and its sha256 equals `cache_sha256`;
5. `locator` read by the implementer; `finding` at most 2 sentences, quotes < 15 words;
6. `directness` follows research D2; any override of the scout label has a trace row;
7. limiting items sit in `contrary` with `bearing`; `review_status` = `"awaiting re-review"`.

The reason is complete for this feature when: 7 of 7 entries decided; Chang et al. reads `indirect`; Dai et al. 2021
key resolved and the C01 mismatch reported; `argument_note` <= 4 sentences conceding the null listener result and
boundary ambiguity; every decision in screening; `trace.md` complete. Status reported as "counted 3 + merged pending M".
