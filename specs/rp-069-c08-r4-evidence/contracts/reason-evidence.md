# Contract: C08-R4 evidence record (worker -> lead)

Complete when all hold:
1. C08-R4 has >= 3 counted links with access full_text; >= 1 direct (reviewer labels unchanged).
2. Each of the three scout-repro candidates is in `links` with revision 3, merged_from "scout-repro", its sha256 equal
   to the recomputed hash and its identity check logged; or a screening row records why it was dropped.
3. `argument_note` <= 4 sentences, cites only counted or newly merged works, keeps the poor-agreement and
   no-generator-roundtrip concessions.
4. No other reason of `lit/C08.json` changed by this feature; JSON still parses.
