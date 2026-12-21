# Contract: album motif rule

`midigenesis_ws album check DIR --motifs [--json]`. With `--json` the result has one more field, `motif_rule` (see the
data model). Without `--motifs` the output is unchanged. The exit code is 0 in both cases, as for the arc report.
