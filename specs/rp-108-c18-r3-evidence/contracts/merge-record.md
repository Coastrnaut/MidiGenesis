# Contract: scout candidate merge (implementer → lead re-review), C18-R3

A scout candidate is merged into C18-R3 only when all hold:
1. Identity resolved in Crossref (or OpenAlex); title, authors, year and venue match or are corrected from the
   registry record.
2. The cached PDF in `docs/pdf/` exists and its recomputed sha256 equals `cache_sha256`.
3. The implementer read the locator in the cached text and the paraphrased finding or bearing is accurate (else
   corrected).
4. The work is not already in either list of C18-R3; a work offered by two scouts is merged once, in the list its
   bearing decides, with `also_offered_by` naming the other scout.
5. The merged item keeps every field of the kept entry and adds `revision: 3`, `merged_from` and `music_domain`.
6. One screening row per distinct work and one search-log line per registry check are written.

Failing any of 1-3 → dropped, screening row with `decision=exclude` and the reason. Merged items carry no review
verdict; they count only after the lead's independent re-review ("counted N + merged pending M"). The umbrella
contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md` still defines when the reason is complete.
