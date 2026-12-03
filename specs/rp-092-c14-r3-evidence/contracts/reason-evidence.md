# Contract: C14-R3 evidence record (worker -> lead)

Complete ("implemented, awaiting re-review") when all hold:
1. C14-R3 keeps its 3 counted full-text links; Jonsson et al. stays partial and is not used as support.
2. Kulesza and Taskar and Neumann et al. are in `links` with revision 3, `merged_from` "scout-eval",
   `music_domain` false, a sha256 equal to the recomputed hash and a logged identity check; or dropped rows exist.
3. Either a verified direct link exists, or `no_direct_search` is one line and `lit/search-log-C14.jsonl` holds >= 6
   RP-092 queries across >= 2 sources.
4. `argument_note` <= 4 sentences, cites only counted or newly merged works, states the author overlap, concedes the
   behaviour-measure dependence and says X7 did not test this filter.
5. No other reason of `lit/C14.json` changed by this feature; JSON still parses.
