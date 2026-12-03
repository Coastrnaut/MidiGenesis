# Contract: merged evidence record (RP-070 → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`. A merged item is acceptable for re-review when:
1. its `work_key` is not already in C09-R1 `links` or `contrary` (preprint and published counted once);
2. `revision` = 3, `merged_from` names the scout, all scout fields preserved;
3. `verification.identity` names the registry record or proceedings page checked; title, authors, year match it;
4. the PDF exists in `docs/pdf/` and its sha256 equals `cache_sha256`;
5. `locator` was read by the implementer; `finding` paraphrased in at most 2 sentences, quotes < 15 words;
6. it sits in `contrary` with a `bearing` (both C09-R1 candidates limit rather than support the reason);
7. `review_status` = `"awaiting re-review"`.

The reason is complete for this feature when: >= 3 full-text links (unchanged); `argument_note` <= 4 sentences naming
Zheng et al. and keeping the NTFS and WAL corrections; `no_direct_search` one-line string with >= 6 tagged queries over
>= 2 sources; every decision in screening.
