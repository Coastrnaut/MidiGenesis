# Contract: candidate merge (implementer → lead re-review)

A scout candidate or missingness-search hit is merged into C13-R4 only when all hold:
1. Identity resolved in Crossref or OpenAlex; title, authors, year and venue match or are corrected from the registry.
2. A lawful open-access PDF is cached in `docs/pdf/` and its recomputed sha256 equals the recorded `cache_sha256`.
3. The implementer read the locator in the cached text and the paraphrased finding is accurate (else corrected).
4. The work is not already in either C13-R4 list.
5. The item keeps every candidate field and adds `revision: 3`, `merged_from`, `music_domain`.
6. One screening row per candidate and one search-log line per registry query (tagged RP-089) are written.

Failing any of 1-4 → dropped, screening row with the reason. The missingness search closes either with a merged hit or
with a one-line `missingness_gap` after at least 6 logged queries over 2 or more sources. Merged items count only after
the lead's independent re-review.
