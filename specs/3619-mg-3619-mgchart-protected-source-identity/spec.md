# MG-3619 · Protected source identity for chart writes (F12, rule 8 on MG-3605)

Programme row F12. Owner decision 115, 2026-12-16. This changes the passed MG-3605 writer under rule 8; MG-3605 is not reopened and its recorded results stay valid.

## Scenarios

1. (P1) A reviewer proposes a revision of one lane in one section occurrence. The request carries the parent digest, the exact authorized byte spans, the section occurrence, the lane, the original event indices and the protection manifest. The writer checks all of them again at write time.
2. (P1) The parent changes between validation and write (one byte, one protected event or one index). The write is refused with the exact reason and nothing is promoted.
3. (P2) Two revisions differ only in a comment or a blank line and compile to the same MIDI. Each keeps its own exact source receipt and branch provenance.

Edge cases: two authorized spans that overlap or touch ambiguously; a reference to a section occurrence that no longer exists; a same-count substitution that removes one attack and duplicates another (8C); an edit that moves an adjacent lane's protected response; a change to a return outside the declared occurrence.

## Requirements

- FR-1. Every write request binds parent digest, authorized byte spans, section occurrence, lane, original event indices and protection manifest. A request missing any of them is refused.
- FR-2. At write time the writer re-reads the parent and refuses when the digest, a protected event or an index differs from the request. No output is promoted after a refusal.
- FR-3. Overlapping or ambiguous spans and stale references are refused with a named cause.
- FR-4. Attack identity is compared per event, not by count: a removed attack plus a duplicated one is refused even when totals match.
- FR-5. Protected events of other lanes and returns outside the declared occurrence must be byte- and event-identical; any change refuses the whole proposal.
- FR-6. Comment-only and blank-line changes keep separate exact source receipts even when the MIDI is identical. Each receipt records its parent, so branch provenance is preserved.
- FR-7. Existing MG-3605 fixtures, CLI and MCP outputs and archival hashes stay valid; requests made the MG-3605 way get a clear refusal naming the missing fields, never a silent write.

## Success criteria

- SC-1. Each of the three mid-write mutations (parent byte, protected event, index) is refused with its own cause and produces no output.
- SC-2. The 8C substitution, the adjacent-lane move and the out-of-occurrence return each are refused.
- SC-3. A comment-only and a blank-line revision of the same parent produce two distinct source receipts with the same MIDI digest.
- SC-4. All MG-3605 archival tests pass unchanged.

## Assumptions

Dependencies: MG-3610 (F03 baseline) and MG-3616 (F09 matrix). Related: MG-3583 (pass) and MG-1102 (pending locked-material oracle; overlap to be checked during planning). MG-3620 (F13 lossless readback) builds on this.
