# Research: MG-778 (E13)

- Decision: read records only via `corpus.load(ctx.root)`. Rationale: R6-220 single-reader rule and Q2. Alternative
  (parse wire logs again) rejected: two parsers can disagree.
- Decision: call class = record kind plus arm (`call:<arm>`, `cell:<arm>`, `stage:<lane>`, `session:<arm>`), `-` when
  absent. Rationale: the loader's fields; no record is dropped. Alternative (arm only) mixes cells and calls.
- Decision (reversible): malformed reply = loader grade reason stage_unusable/stage_file_mismatch or status
  invalid*/malformed*/parse*. Rationale: the wire logs record no parse result; the stop-reason table shows raw values
  so nothing is hidden.
- Decision (reversible): refusal = stop reason `refusal` or status `refused`.
- Decision: the primary pools call records with a result; tables per provider and class. Rationale: the result
  validator needs one numeric estimate; the entry asks for per provider and class tables, which are given.
- Decision: audit export uses `--dry-run` (nothing written) on a committed transcript-free fixture derived from the
  MG-677 check's in-process mock audit. Rationale: E13 asks for the R6-043 export on its mock fixtures; the build-tree
  copy holds planted transcript text and is not committed.
- Decision: paper figures compared only when provided; otherwise stated as not made.
