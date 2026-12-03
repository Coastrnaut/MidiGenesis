# Contract: scout candidate merge (implementer → lead re-review)

A scout candidate is merged into C13-R3 only when all hold:
1. Identity resolved in Crossref or OpenAlex; title, authors, year and venue match or are corrected from the registry.
2. The cached PDF in `docs/pdf/` exists and its recomputed sha256 equals `cache_sha256`.
3. The implementer read the locator in the cached text and the paraphrased finding is accurate (else corrected).
4. The work is not already in either C13-R3 list or `removed_links`.
5. The item goes to `links` if its finding supports the reason as worded (including the finite-pool qualifier), else
   to `contrary` with a `bearing`; it keeps every candidate field and adds `revision: 3`, `merged_from` and
   `music_domain`.
6. One screening row per candidate and one search-log line per registry check (tagged RP-088) are written.

Failing any of 1-4 → dropped, screening row with the reason. Merged items carry no review verdict and count only after
the lead's independent re-review.
