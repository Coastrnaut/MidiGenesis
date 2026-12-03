# Contract: C14-R1 evidence record (worker -> lead)

Complete ("implemented, awaiting re-review") when all hold:
1. C14-R1 keeps its 2 counted links unchanged and has >= 3 full-text links in total.
2. Each of the 3 scout-eval candidates is in `links` with revision 3, `merged_from` "scout-eval" and `music_domain`,
   its sha256 equals the recomputed hash of its `docs/pdf/` file and its identity check is logged; or a screening row
   records why it was dropped.
3. At least 1 merged link is proposed direct, or `no_direct_search` (one line) is present with >= 6 queries across >= 2
   sources tagged RP-090 in the search log.
4. `argument_note` <= 4 sentences, cites as support only counted or newly merged works, concedes the joint-optimum and
   method-dependence objections, and states X7 (median |rho| <= 0.22; median 8 of 10 nondominated) as the paper's own
   counterevidence, not as a link.
5. The report gives counted (2) and awaiting-re-review numbers separately; no other reason of `lit/C14.json` changed by
   this feature; JSON still parses.
