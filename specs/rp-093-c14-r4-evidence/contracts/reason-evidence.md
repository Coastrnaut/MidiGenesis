# Contract: C14-R4 evidence record (worker -> lead)

Complete ("implemented, awaiting re-review") when all hold:
1. C14-R4 keeps its 3 counted full-text links unchanged.
2. Each of the 3 candidates is in `links` with revision 3, `merged_from` "scout-eval", `music_domain` false, a sha256
   equal to the recomputed hash and a logged identity check; or a screening row records why it was dropped (failed
   check or redundant survey).
3. Either a verified direct link exists, or `no_direct_search` is one line and the search log holds >= 6 RP-093 queries
   across >= 2 sources, at least 1 of them a contrary query.
4. `argument_note` <= 4 sentences, cites only counted or newly merged works, keeps Gelbart's method-versus-baseline
   caveat, and states that no work ranks music candidates and no X experiment tested unknown values.
5. No other reason of `lit/C14.json` changed by this feature; JSON still parses.
