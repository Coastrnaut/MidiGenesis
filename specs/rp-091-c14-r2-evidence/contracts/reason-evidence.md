# Contract: C14-R2 evidence record (worker -> lead)

Complete ("implemented, awaiting re-review") when all hold:
1. C14-R2 keeps its 3 counted full-text links (direct count 1 as reviewed).
2. Chen and Li and Emmerich and Deutz are in `links`, and Xin et al. and Golovin and Zhang in `contrary`, each with
   revision 3, `merged_from`, `music_domain`, a sha256 equal to the recomputed hash of its `docs/pdf/` file and a logged
   identity check; or a screening row records why it was dropped.
3. `argument_note` <= 4 sentences, cites as support only counted or newly merged works, keeps Kapoor's
   first-conjunct-only caveat, answers the scalarization objections by scope, and states X7 (median 8 of 10
   nondominated; 0.68 vs random 0.70) as the paper's own counterevidence.
4. No other reason of `lit/C14.json` changed by this feature; JSON still parses.
