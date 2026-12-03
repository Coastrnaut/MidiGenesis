# Contract: scout candidate merge (implementer → lead re-review)

A scout candidate is merged into C16-R4 only when all hold:
1. Identity resolved in Crossref or OpenAlex; title, authors, year and venue match or are corrected from the registry
   record (Crossref wins on online vs issue year; both noted).
2. The cached PDF in `docs/pdf/` exists and its recomputed sha256 equals `cache_sha256`.
3. The implementer read the locator in the cached text and the paraphrased finding is accurate (else corrected).
4. The work is not already in C16-R4 `links` or `contrary`.
5. The merged item keeps every candidate field and adds `revision: 3`, `merged_from: "scout-theory"` and
   `music_domain: true`; directness per the umbrella definition, scout label kept in a note when it differs.
6. One screening row per candidate and one search-log line per registry check are written (tag RP-101).

Failing any of 1-3 → dropped, screening row with `decision=exclude` and the reason. Merged items carry no review
verdict; they count only after the lead's independent re-review. The umbrella contract
`specs/rp-001-evidence-round2/contracts/reason-evidence.md` still defines when the reason is complete.
