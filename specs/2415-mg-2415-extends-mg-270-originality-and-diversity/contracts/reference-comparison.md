# Contract: reference comparison in the batch diversity report

- `analyzeBatchDiversity(batch, references, options)` returns the MG-270 report unchanged plus `referenceComparison` (data-model.md).
- Errors unchanged: `originality.unapproved_reference`, `originality.bad_options`.
- The disclaimer is unchanged: a similarity measurement, never a legal determination.
