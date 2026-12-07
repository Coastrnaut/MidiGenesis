# Contract: reason check without scout candidates (implementer → lead re-review)

For a reason with no scout candidate, the implementer:
1. Lists every `docs/lab/paper/evidence/literature/candidates/scout-*/` folder and logs that none targets the reason (RP-tagged
   search-log line).
2. Compares each counted link's `directness` with the matrix label; a mismatch is fixed by writing the review label to
   `directness` and keeping the worker value in `directness_worker`.
3. Recomputes each counted link's cached PDF hash in `docs/pdf/` (fallback `out/paper-cache`); a mismatch is logged and
   escalated, not silently fixed.
4. Checks the `argument_note` (<= 4 sentences; names only counted links or listed contrary items; follows the review
   verdict); changes it only where the verdict or a newly merged contrary item requires, raising
   `argument_note_revision`.
5. Adds `no_direct_search` (one line) only if the reason has no direct link.

Changed fields stay unreviewed until the lead's independent re-review.
