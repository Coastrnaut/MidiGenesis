# Contract: merged evidence record (RP-073 → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`. Each merged item:
1. not already present under C09-R4;
2. `revision` 3, `merged_from` "scout-repro", all scout fields kept;
3. identity matches Crossref (title, authors, year, venue);
4. PDF in `docs/pdf/` with sha256 equal to `cache_sha256`;
5. locator read by the implementer; finding <= 2 sentences; quotes < 15 words;
6. `directness` per umbrella definition; scout label in `scout_directness` when different;
7. placement per research D2-D4 (support in `links`, limits in `contrary` with `bearing`);
8. `review_status` "awaiting re-review".

Reason complete when: >= 3 full-text links (counted plus merged, pending re-review); note <= 4 sentences with a named
contrary work and no supporting ReproZip citation; >= 6 tagged queries over >= 2 sources; `no_direct_search` present iff
no direct link survived.
