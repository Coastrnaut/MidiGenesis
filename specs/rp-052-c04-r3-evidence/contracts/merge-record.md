# Contract: scout candidate merge (implementer → lead re-review)

A scout candidate is merged into C04-R3 only when all hold:
1. Identity resolved in Crossref or OpenAlex; title, authors, year and venue match or are corrected from the registry
   record (a preprint PDF for a published DOI is recorded with both IDs).
2. The cached PDF in `docs/pdf/` exists and its recomputed sha256 equals `cache_sha256`.
3. The implementer read the locator in the cached text and the paraphrased finding is accurate (else corrected).
4. The work is not already in either list of C04-R3; a work offered by two scouts is merged once.
5. The merged item keeps every candidate field and adds `revision: 3` and `merged_from: "scout-<name>"`.
6. One screening row per candidate and one search-log line per registry check are written.

Failing any of 1-3 → dropped, screening row with `decision=exclude` and the reason. Merged items carry no review
verdict; the integration step counts them only after the lead's independent re-review. The umbrella contract
`specs/rp-001-evidence-round2/contracts/reason-evidence.md` still defines when the reason is complete.
