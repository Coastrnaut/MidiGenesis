# Contract: variant binding (MG-1458)
- `variantBinding(BindingInput) -> std::vector<NearPair>`: only near-identical pairs, ascending (a, b).
- `VariantJobService::binding(job) -> Result<std::vector<NearPair>>`: errors from `load` / `loadCandidate`; stores nothing.
- Text: `variants 1 and 3 are nearly identical (5% of notes differ); bound by lock (14 of 16 notes in bars 5-8 are locked)`; none: `variants 2 and 4 are nearly identical (0% of notes differ); no lock, plan field or range explains it`. The text numbers variants from 1, the JSON from 0.
- JSON: `[{"a":1,"b":3,"share":0.05,"bound":[{"kind":"lock","detail":"...","fromBar":5,"toBar":8}]}]`.
