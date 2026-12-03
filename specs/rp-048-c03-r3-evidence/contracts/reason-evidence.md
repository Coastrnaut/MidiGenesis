# Contract: C03-R3 evidence record (worker -> lead)

Complete when all hold:
1. C03-R3 has >= 3 full-text links with cache_sha256; >= 1 is a direct primary comparison.
2. Each of the 3 scout candidates is merged (revision 3, merged_from "scout-music", recomputed sha256 equal, identity
   logged, locator read) or has a screening row with the drop reason.
3. Narrative reviews are labelled indirect.
4. `argument_note` <= 4 sentences, cites only counted or merged works, concedes the strongest limit.
5. No other reason changed; JSON parses.
