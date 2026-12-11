# dd-s41: missing and partly-done ideas by theme

## Generation controls
- R-IDEA-44102 (partly done): prose genre words reach few presets; MG-634 announces the fallback, but no test runs every preset name through prose.
- R-IDEA-44103 (missing): `generate` has no duration or metre option (src/cli/main.cpp:59), so a requested length becomes the preset default with no warning.
- R-IDEA-44117 (partly done): the discovery lab scores repeated seeds that give identical candidates; only the shortlist removes near-duplicates.
- R-IDEA-44118 (missing): bass candidates are judged against one genre band set with no role field.

## Albums
- R-IDEA-44111 (partly done): no studio command gives the held-out cross-track motif links that E31 needs (MG-1137/1138 cover only the log).

## Analysis, statistics and oracles
- R-IDEA-44110 (missing): the composite's weights were never varied, and Pareto filtering on small pools is untested.
- R-IDEA-44113 (partly done): multiverse covers only some registered primaries.
- R-IDEA-44124 (missing): the T1b/RR paired verdict logic exists only in research Python.
- R-IDEA-44132 (partly done): interval level and method are defaults, not required tested parameters (hlExactInterval default 0.90).
- R-IDEA-44134 (partly done): the independent oracle lacks BCa, the percentile fallback and Pratt zeros.
- R-IDEA-44135 (partly done): mg_evidence tolerances depend on a research document path.

## Paid-run records
- R-IDEA-44123 (partly done): cells carry error strings rather than an outcome class, and a wrong-model cell is not flagged.
- R-IDEA-44125 (missing): synthetic fixture rows are marked real true; no loader guard refuses this.

## Process and records
- R-IDEA-44108 (partly done): no check that a study harness's repair limit equals the product's.
- R-IDEA-44114 (missing): MG-963's ledger entry does not cite the gate on the freeze commit; the equivalence report hash was not pinned.
- R-IDEA-44130 (missing): no separate research ledger with its own checks (waits for owner D-10).
- R-IDEA-44131 (missing): no RP holds the mapping from failure class to lesson to MG id.
- R-IDEA-44140 (partly done): the lab lessons on register, texture and chords are not traced to prompt text.
- R-IDEA-44141 (partly done): the regrade worksheet's outcome and after-grade columns are empty until T6, and the unmapped reasons have no evidence plan.
