# Contract: scout candidate merge (implementer → lead re-review)

A scout candidate is merged into C16-R1 only when all hold:
1. Identity resolved in OpenAlex, Crossref or the arXiv/PMLR record; title, authors, year and venue match or are
   corrected from the registry record (published record preferred; both IDs kept).
2. The cached PDF in `docs/pdf/` exists and its recomputed sha256 equals `cache_sha256`.
3. The implementer read the locator in the cached text and the paraphrased finding is accurate (else corrected).
4. The work is not already in C16-R1 `links` or `contrary`.
5. The merged item keeps every candidate field and adds `revision: 3`, `merged_from: "scout-music"` and
   `music_domain: true`.
6. One screening row and one search-log line per registry check are written (tag RP-098).

Failing any of 1-3 → dropped, screening row with `decision=exclude` and the reason. Merged items carry no review
verdict; they count only after the lead's independent re-review. The umbrella contract
`specs/rp-001-evidence-round2/contracts/reason-evidence.md` still defines when the reason is complete.
