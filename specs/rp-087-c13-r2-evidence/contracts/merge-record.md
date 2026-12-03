# Contract: scout candidate merge (implementer → lead re-review)

A scout candidate is merged into C13-R2 only when all hold:
1. Identity resolved in Crossref or OpenAlex; title, authors, year and venue match or are corrected from the registry.
2. The cached PDF in `docs/pdf/` exists and its recomputed sha256 equals `cache_sha256`.
3. The implementer read the locator in the cached text and the paraphrased finding is accurate (else corrected).
4. The work is not already in C13-R2 `links`, `contrary` or `removed_links`; a work removed by a reviewer verdict is
   re-merged only if the candidate answers the recorded objection.
5. The merged item keeps every candidate field and adds `revision: 3`, `merged_from: "scout-eval"`, `music_domain`.
6. One screening row per candidate and one search-log line per registry check (tagged RP-087) are written.

Failing any of 1-4 → excluded, screening row with the reason. Merged items carry no review verdict and count only
after the lead's independent re-review. Directness of existing links follows the round-2 review file.
