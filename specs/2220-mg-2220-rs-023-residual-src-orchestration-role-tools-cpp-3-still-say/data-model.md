# Data Model: MG-2220

No stored data. The check's inputs and output:

- **Scan root**: a folder (the repository root, or the planted copy); subfolders `src/` and `include/` are read.
- **Forbidden phrase**: "measured a benefit", compared after lowercasing each line.
- **Finding**: `<relative path>:<line number>` for each hit.
- **Result line**: `no_benefit_claim: OK <N> files` (no hit), `no_benefit_claim: FAIL <findings>` (hit), or
  `no_benefit_claim: OK planted rejected <finding>` (planted mode, hit found as expected).
