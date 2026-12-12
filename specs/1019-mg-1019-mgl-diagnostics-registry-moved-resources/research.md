# Research: MG-1019

- Decision: mode `data` in the manifest. Rationale: the registry is neither embedded nor installed but must be
  digest-checked; `install` would promise a packaging rule that does not exist. Alternative: no manifest row (rejected:
  F07 wants one list of resources).
- Decision: the freshness test reads the manifest with mg_core `Json` and compares the row's `sha256` with SHA-256 of
  the generated text (LF, no folding needed). Alternative: a separate CMake test (rejected: two checks for one file).
- Decision: registry shape check before use; not-JSON becomes `corpus.registry` (was `corpus.parse` with only the file
  name). The CLI mapping gives `studio.validation.corpus.registry`, exit 5, same class as `corpus.source`.
- Decision: the refusal test uses the committed r7 corpus fixture (synthetic) with `--p1 none`; never the holdout.
