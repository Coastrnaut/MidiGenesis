# Contract: scout candidate merge (implementer → lead re-review), C18-R2

A scout candidate is merged into C18-R2 only when all hold:
1. Identity resolved in Crossref, OpenAlex or by DOI resolution (Zenodo/DataCite); title, authors, year and venue match or are
   corrected from the registry record.
2. The cached PDF in `docs/pdf/` exists and its recomputed sha256 equals `cache_sha256`.
3. The implementer read the locator in the cached text and the paraphrased finding is accurate (else corrected).
4. The work is not already in either list of C18-R2.
5. The merged item keeps every candidate field and adds `revision: 3`, `merged_from: "scout-theory"` and
   `music_domain`.
6. One screening row per candidate and one search-log line per registry check are written.

Failing any of 1-3 → dropped, screening row with `decision=exclude` and the reason. Merged items carry no review
verdict; the integration step counts them only after the lead's independent re-review ("counted N + merged pending
M"). The umbrella contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md` still defines when the reason is
complete.
