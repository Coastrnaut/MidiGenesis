# Contract: merged evidence record (RP-082 → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`. A merged item is acceptable for re-review when:
1. its `work_key` is not already in C12-R1 `links` or `contrary` (preprint and published counted once);
2. `revision` = 3, `merged_from` names the scout, all scout fields preserved;
3. `verification.identity` names the registry record checked; title, authors and year match it;
4. the PDF exists in `docs/pdf/` and its sha256 equals `cache_sha256`;
5. `locator` was read by the implementer; `finding` is a paraphrase of at most 2 sentences, quotes < 15 words;
6. `directness` follows the round-2 review label or else the LLM-application definition; a differing scout label is in
   `scout_directness`; `music_domain` is set;
7. `review_status` = `"awaiting re-review"`.

The reason is complete for this feature when: counted links stay >= 3 with >= 1 direct; every candidate is merged or
dropped with a screening row; `argument_note` <= 4 sentences follows only from counted or merged links and names the
strongest contrary work; status reported as "implemented, awaiting re-review".
