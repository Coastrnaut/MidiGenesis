# Contract: scout candidate merge (implementer → lead re-review)

A scout candidate is merged into C13-R1 only when all hold:
1. Identity resolved in Crossref or OpenAlex; title, authors, year and venue match or are corrected from the registry
   record (an accepted manuscript or preprint for a published DOI is recorded with both IDs).
2. The cached PDF in `docs/pdf/` exists and its recomputed sha256 equals `cache_sha256`.
3. The implementer read the locator in the cached text and the paraphrased finding is accurate (else corrected).
4. The work is not already in either list of C13-R1.
5. The merged item keeps every candidate field and adds `revision: 3`, `merged_from: "scout-eval"` and
   `music_domain`.
6. One screening row per candidate and one search-log line per registry check (tagged RP-086) are written.

Failing any of 1-3 → dropped, screening row with `decision=exclude` and the reason. Merged items carry no review
verdict; closure counts them only after the lead's independent re-review ("merged, awaiting re-review"). The umbrella
contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md` still defines when the reason is complete.
