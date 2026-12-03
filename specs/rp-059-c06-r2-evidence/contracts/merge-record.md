# Contract: merged evidence record (RP-059 → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`. A merged item is acceptable for re-review when:
1. its `work_key` is not already in C06-R2 `links` or `contrary` (preprint and published counted once);
2. `revision` = 3, `merged_from` names the scout, all scout fields preserved;
3. `verification.identity` names the registry record checked; title, authors and year match it;
4. the PDF exists in `docs/pdf/` and its sha256 equals `cache_sha256`;
5. `locator` was read by the implementer; `finding` is a paraphrase of at most 2 sentences, quotes < 15 words;
6. `directness` follows the umbrella definition; differing scout label is in `scout_directness`;
7. `review_status` = `"awaiting re-review"`.

The reason is complete for this feature when: >= 3 full-text links; `argument_note` <= 4 sentences naming the strongest
contrary work; `no_direct_search` with >= 6 queries over >= 2 sources (no music link); every drop in screening.

RP-059 variation: `no_direct_search` is required only if no merged link is direct by the umbrella definition; a direct
music link must cite a locator with a measured result. Each merged link states the half of the reason it supports.
A candidate from this repository or its authors' MidiGenesis work is rejected.
