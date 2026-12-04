# Research: Preregistered experiment runner (MG-666, R6-002)

## R1 Entry hashing on Windows checkouts
- Decision: decode the file as UTF-8, normalise CRLF to LF, take `## Exx` up to the next `## ` line, strip trailing
  newlines, sha256. Verified: all 42 Index hashes of docs/lab/round6/experiments-r6.md match on a CRLF working copy.
- Rationale: the committed file is LF; autocrlf checkouts must not produce false freeze mismatches.
- Alternatives: hash raw bytes (fails on CRLF checkouts).

## R2 Where the registered hash lives
- Decision: two records, the Index table and the runner's frozen file; both must equal the recomputed hash.
- Rationale: an edit of entry plus Index together is still caught by the frozen file (add-only writer).
- Alternatives: Index only (one edit defeats it); whole-file hash (breaks when entries are appended).

## R3 Build identity
- Decision: compare `--version --json` fields (sourceCommit, buildType, fpMode, qt, compiler) of every CLI per
  configuration against evidence-build.json; never binary sha256.
- Rationale: MSVC binaries embed paths and link timestamps (P6); MG-645 prints the same provenance object from every CLI.

## R4 Statistics reference and bootstrap parity
- Decision: port paired_stats.cpp line by line (double DP for the exact null, erfc normal approximation) and the core
  RandomStream (xoshiro256**, splitmix64 seeding, rejection `below`), so the seeded bootstrap is bit-identical.
- Rationale: parity tolerance 1e-12 and exact bootstrap equality become achievable; R6-090 and later features share
  one implementation.
- Alternatives: integer-count exact p (differs in the last ulp); Python `random` (no parity possible).

## R5 Published worked examples
- Decision: R `wilcox.test` help example (Hollander and Wolfe 1973 depression data, paired, greater: V = 40,
  p = 0.01953); standard exact Wilcoxon signed-rank critical values n = 10; the worked Holm-Bonferroni example
  (p = 0.01, 0.04, 0.03, 0.005 at alpha 0.05: rejects the first and fourth; the example publishes decisions only, so adjusted p values are checked by C++/Python parity, not against a published value);
  quantile type 7 of 1..10 (R `quantile` help; Hyndman and Fan 1996, doi:10.2307/2684934): 1, 3.25, 5.5, 7.75, 10;
  Wilson score intervals of Newcombe 1998 (doi:10.1002/(SICI)1097-0258(19980430)17:8<857::AID-SIM777>3.0.CO;2-E)
  Table I. Each value is checked by the test; a value that the implementation cannot reproduce is reported, never
  edited to fit.

## R6 Outcome exit codes
- Decision: not_run exits 7 (refused) with all result files written; analysis outcomes exit 0.
- Rationale: R6-061 table has no new codes; scripts test result.outcome, and a refusal is still visible to a shell.

## R7 Evidence folder naming
- Decision: the runner takes `--evidence-dir`; it never names the .autonomy tree in scripts/r6 (MG-664 scan).
