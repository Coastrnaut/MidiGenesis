# Contract: C08-R1 evidence record (worker -> lead)

Complete when all hold:
1. C08-R1 has >= 3 links with access full_text; >= 1 direct (reviewer labels unchanged).
2. The Polfreman et al. candidate is in `links` with revision 3, merged_from "scout-repro", directness indirect, and
   its sha256 equals the recomputed hash of its cached PDF, with identity check logged; or a screening row records why
   it was dropped.
3. `argument_note` <= 4 sentences, cites only counted or newly merged works, concedes the metadata counterevidence.
4. No other reason of `lit/C08.json` changed by this feature; JSON still parses.
