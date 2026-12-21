# Contract: approved references and error rates (MG-3807)

Schema `midigenesis.originality_screen/1`, additive. Fields: [data-model.md](../data-model.md).

- Every report of every mode has `error_rates`, also without references.
- Every entry of `sources` has `version`, `version_source`, `approval` and `approved_by`.
- An unapproved reference: error `screen.provenance`, which names the reference; no report.
- A bad `version` or `approved_by`: error `screen.reference_record`, which names the reference.
- Reference list `midigenesis.screen_references/1`: optional string fields `version` and `approved_by` per entry.
- Tool `score.screen`: the same two optional fields per reference.
- `matches`, `threshold`, `outcome` and all other fields are unchanged.
