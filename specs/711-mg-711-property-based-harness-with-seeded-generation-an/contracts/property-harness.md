# Contract: property-based harness (MG-711)

API (mg::analysis::pbt, Qt-free): caseSeed(seed, index); generateScore(caseSeed, GenSize); drawCase(relation, caseSeed,
score); applyCase(score, case) -> {outcome, reason, score}; judge(decl, before, after, case) -> verdict;
registryMetric(id, relation) -> MetricUnderTest?; runProperty(metric, relation, RunConfig) -> RunReport (shrinks the
first violation when RunConfig.shrink); shrinkCounterexample(...); reportJson(RunReport); counterexampleFiles(RunReport)
-> {mgl, smf, json}.

JSON schemas: `midigenesis.r6.property_run.v1` (report) and `midigenesis.r6.property_counterexample.v1` (record).
Inapplicable reasons are the MG-707 codes plus `section_reorder.needs_mgl_document`. No exit codes or diagnostic codes
are added (library only; the studio command is R6-139).
