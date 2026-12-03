# Contract: scout candidate merge (implementer → lead re-review)

A scout candidate is merged into C16-R3 only when all hold:
1. Identity resolved in Crossref or OpenAlex; title, authors, year and venue match or are corrected from the registry
   record.
2. The cached PDF in `docs/pdf/` exists and its recomputed sha256 equals `cache_sha256`.
3. The implementer read the locator in the cached text and the paraphrased finding is accurate (else corrected).
4. The work is not already in C16-R3 `links` or `contrary`; a work offered by two scouts is merged once, with one
   `merged_from` value and a note naming the other scout.
5. The merged item keeps every candidate field, fills empty entailment/bearing/limitations from the text, and adds
   `revision: 3`, `merged_from` and `music_domain: true`.
6. One screening row per work and one search-log line per registry check are written (tag RP-100).

Failing any of 1-3 → dropped, screening row with `decision=exclude` and the reason. Merged items carry no review
verdict; they count only after the lead's independent re-review. The umbrella contract
`specs/rp-001-evidence-round2/contracts/reason-evidence.md` still defines when the reason is complete.
