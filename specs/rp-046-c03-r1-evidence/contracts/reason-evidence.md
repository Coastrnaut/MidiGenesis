# Contract: C03-R1 evidence record (worker -> lead)

Complete when all hold:
1. C03-R1 has >= 3 links with access full_text and cache_sha256.
2. Every link's directness follows the strict definition; >= 1 direct.
3. The Yeh et al. candidate is in `contrary` with revision 3 and merged_from "scout-contra", its sha256 equals the
   recomputed hash of its cached PDF, and its identity check is logged; or a screening row records why it was dropped.
4. `argument_note` <= 4 sentences, cites only counted or newly merged works, names the strongest counterevidence.
5. No other reason of `lit/C03.json` changed by this feature; JSON still parses.
