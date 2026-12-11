# w4-s09 missing and partly-done ideas (docs/lab/paper/evidence/literature/C11.json, pin f91f77541)

## Recording what ran
- R-IDEA-20900 (partly done): runtime, weight format and quantisation are recorded as declared, but the sampling values sent, a weights-file checksum and the runtime version are not, so a local song cannot be traced to exactly what ran.

## Capability checks and reply reading
- R-IDEA-20903 (partly done): the pre-send capability check exists, but no probe is ever sent; unreported structured-output and tool-use support is assumed until the server rejects a request mid-run.
- R-IDEA-20906 (partly done): song generation and the benchmark arms use two different MGL reply readers with small separate tests; one shared reader with a shared list of reply shapes and an unreadable count per arm would stop a reader gap looking like a model effect.
- R-IDEA-20911 (missing): on third-party compatible endpoints the served model name is the endpoint's own claim; nothing marks it as unverified.

## Cost records
- R-IDEA-20910 (missing): token counts are not labelled provider-reported and usage is not compared per song, though counts differ across tokenizers.

## Comparison studies
- R-IDEA-20907 (partly done): paraphrase templates exist, but matched provider runs use one wording per cell, so no spread over wordings is reported.
- R-IDEA-20908 (missing): no crossed model-by-harness design has been run, so what the layer adds is untested.
- R-IDEA-20909 (missing): locality is confounded with model identity; only the same open weights served locally and hosted would separate them.
