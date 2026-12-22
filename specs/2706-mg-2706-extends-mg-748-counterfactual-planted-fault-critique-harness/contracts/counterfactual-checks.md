# Contract: mg.critique.counterfactual_checks/1 (MG-2706)

`Result<Json> runCounterfactualChecks(const Composition& song, const CounterfactualChecksOptions& o)`
(o.songId, o.seed, o.expectationText = frozen text by default, o.checker = MG-084 promptAdherence by default)

```
{schema, song, seed, fault_list_version: 1, mapping_sha256, expectation_version: 1, expectation_sha256,
 overlaps: [Overlap], pairs: [PairRow], matrix: [MatrixRow], preservation: [PreservationRow], tolerance: 0.05,
 mutations: {status: scored|baseline_not_met, rows: [MutationRow]},
 audibility: {status: scored|not_applicable, reason: null|no_melody, gap: 3, findings: [AudibilityFinding]},
 cost_usd: 0, basis: "sensitivity and specificity of checks to planted edits; not musical judgement"}
```

Errors: `counterfactual_checks.expectation_changed` (hash differs; nothing scored), `counterfactual_checks.expectation_invalid`
(row for an unmapped metric or a mapped metric without a row), and the MG-748 mapping errors.
The MG-748 `mg.critique.counterfactual/1` document and `studio critique counterfactual` output are unchanged.
