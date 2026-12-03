# Contract: scout candidate merge (implementer → lead re-review)

A scout candidate is merged into a C11 reason only when all hold:
1. Identity resolved in Crossref, DataCite or OpenAlex; title, authors, year and venue match or are corrected from
   the registry record.
2. The cached PDF in `docs/pdf/` exists and its recomputed sha256 equals `cache_sha256`.
3. The implementer read the locator in the cached text and the paraphrased finding is accurate (else corrected).
4. The work is not already in the same list of the same reason.
5. The merged item keeps every candidate field and adds `revision: 3`, `merged_from: "scout-<name>"`,
   `music_domain: true|false`; a changed directness keeps the scout value in `directness_scout`.
6. One screening row per candidate and one search-log line per registry call are written, tagged with the RP id.

Failing any of 1-3 → dropped, screening row with `decision=exclude` and the reason. Merged items carry no review
verdict; the integration step counts them only after the lead's independent re-review. The umbrella contract
`specs/rp-001-evidence-round2/contracts/reason-evidence.md` still defines when the reason is complete.

Cross-reason placement (RP-079): a verified candidate whose finding fails the "because" test for its target reason
but passes it for another reason of the same claim is merged there, with `target_reason_original` set and a screening
row tagged with both RP ids (here: CoIn → C11-R3 contrary). It is never placed in two reasons.
