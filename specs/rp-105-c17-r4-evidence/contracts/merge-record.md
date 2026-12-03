# Contract: merged evidence record (RP-105 → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`. The merged item is acceptable for re-review when:
1. its work is not already in C17-R4 `links` or `contrary` (arXiv and LNCS versions count once);
2. `revision` = 3, `merged_from` = "scout-music", `music_domain` = true, all scout fields preserved;
3. `verification.identity` names Crossref and OpenAlex records; title, authors, year and venue match;
4. `docs/pdf/arxiv-2202.05528.pdf` sha256 equals `cache_sha256`;
5. `locator` read by the implementer; `finding` at most 2 sentences, quotes < 15 words;
6. `directness` = `indirect`; `review_status` = `"awaiting re-review"`.

The reason is complete for this feature when: 1 of 1 candidate decided; `argument_note` <= 4 sentences with the round-2
numbers unchanged, group dependence named and entanglement conceded; reason `note` corrected by appending; screening
row written; `trace.md` complete. Status reported as "counted 3 + merged pending M".
