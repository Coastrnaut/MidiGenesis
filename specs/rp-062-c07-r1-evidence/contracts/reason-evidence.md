# Contract: C07-R1 evidence record (worker -> lead)

Complete when all hold:
1. C07-R1 has >= 3 counted links with access full_text and cache_sha256.
2. Every link's directness follows the strict definition; >= 1 direct (SeraEdit); MOODS not counted for R1.
3. The Bailis et al. candidate is in `contrary` with revision 3 and merged_from "scout-contra", its sha256 equals the
   recomputed hash of `docs/pdf/arxiv-1402.2237.pdf`, and its identity check is logged; or a screening row records why
   it was dropped.
4. `argument_note` <= 4 sentences, cites only counted or newly merged works, names the strongest counterevidence and
   no repository experiment.
5. No other reason of `lit/C07.json` changed by this feature; JSON still parses.
