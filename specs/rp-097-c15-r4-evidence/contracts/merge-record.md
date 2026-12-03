# Contract: scout candidate merge (implementer → lead re-review)

A scout candidate is merged into C15-R4 only when all hold:
1. Identity resolved in Crossref or OpenAlex; title, authors, year and venue match or are corrected from the
   registry record.
2. The cached PDF in `docs/pdf/` exists and its recomputed sha256 equals `cache_sha256`.
3. The implementer read the locator in the cached text, the paraphrased finding is accurate (else corrected), and
   the support comes from the work's own results or analysis, not its summary of other literature.
4. The work is not already in the same list of C15-R4.
5. The merged item keeps every candidate field and adds `revision: 3`, `merged_from: "scout-theory"` and
   `music_domain: true`; a supporting link's directness follows the clarified rule (scout label noted).
6. One screening row per candidate and one search-log line per registry call (tagged RP-097) are written.

Failing any of 1-3 → dropped, screening row with `decision=exclude` and the reason. Merged items carry no review
verdict and do not raise the counted total; the reason closes on counted links only and the feature ends
"implemented, awaiting re-review". The umbrella contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`
still defines when the reason is complete.
