# Research: MG-1874

- Decision: embed grammar v3's fixed content as constants and accept only its sha256. Rationale: the grammar file lives
  on research/paper (readable at 7986c1190), not on main; a product tool must not read research's working tree.
  Alternative: read grammar-v3.md at run time (rejected: the file is not on this branch and its bytes are frozen).
- Decision: the zero-seed k = 1 test vector of grammar section 3 is the oracle for the seed rule.
- Decision: V1-V8 implemented one by one with stable ids; V7 needs `--seed` and `--k`; V9 and the copying and
  artist-imitation checks are listed as reading checks not run.
- Decision: refusals `evidence.brief.grammar_unknown`, `evidence.brief.seed` (not 64 hex), `evidence.brief.k`
  (outside 1..8), exit 7; usage errors exit 2.
