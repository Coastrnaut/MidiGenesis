# Deviations E59

- E59 D1: the entry names scripts/r6/controls/trivial.py; the generators live in scripts/experiments/e59/analysis.py (lead decision, reversible; owner few-files rule).
- E59 D2: the composite is read from the studio analysis result; a build whose `studio analyze` reports none (the MG-086 composite is printed only by the legacy `midigenesis analyze`, which the runner does not call) ends not_estimable.
- E59 D3: the entry lists no headline metric besides the composite; the research ruling of 2026-12-06 fixes the list (the composite and 10 manuscript metrics, HEADLINE); a headline metric unknown after the SMF import is reported not_estimable with its count and stays in the list.
- E59 D4: the permutation test of AUC = 0.5 is a two-sample label permutation; the validated permutation_test is a paired sign-flip test, so that secondary is reported as not computed (the bootstrap AUC intervals carry the same information; research ruling 2026-12-06).
- E59 D7: the composite is never computed by the analysis: without a studio composite on the evidence build the primary is not_estimable and the secondaries are still reported (research ruling 2026-12-06).
- E59 D8: the prompt-cluster counts are the prompts actually present per provider in the R6-220 corpus; the result names each provider whose count differs from the planned 30.
- E59 D5: secondaries carry raw p with ids; Holm within the entry runs in R6-090 (the runner records raw p only).
- E59 D6: the entry cites scripts/r6/corpus/loader.py; the R6-220 loader lives at scripts/experiments/corpus.py.
- E59 D9: research ruling 2026-12-07 (a runner fix, not a protocol change): the runner calls `studio analyze --all --composite --input`, so the composite is the MG-895 studio composite, equal to the legacy MG-086 composite (cli.r6_studio_analyze_composite; research.r7_equiv_e59 on SMF inputs); it is read only from result.composite.score, and a missing required key of studio output fails the run (not_run with a technical-failure record) instead of ending not_estimable (MG-934, equivalence condition 10).

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E59 sha256 f6f839ce2afdd5ba7ab4709a3afddda5f4966452e6fcfd29c6bc2bebf2d6de40 is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-10T18:30:05Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
