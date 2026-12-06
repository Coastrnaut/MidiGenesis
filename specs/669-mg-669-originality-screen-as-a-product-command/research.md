# Research: MG-669 originality screen

- Decision: reuse `screenOriginality` unchanged and wrap it. Rationale: the paper cites the shipped detector; RP-168
  item 8 asks for a product caller, not a new detector. Alternative (new detector): out of scope.
- Decision: keep provenance in a parallel table in the new builder. Rationale: `ReferenceCorpus::add` validates the
  label but `Fingerprint` stores only a source key; changing the engine struct would touch analysis.cpp, which other
  slots edit. Alternative: add a field to `Fingerprint` (rejected for conflict risk).
- Decision: transposition rule = invariant. Rationale: the fingerprint hashes pitch intervals and duration-ratio
  classes, never absolute pitch, so a transposed copy has identical n-grams. The report states it.
- Decision: manifest file for sources (CLI). Rationale: studio options are single-valued; JSON keeps labels with
  files. Alternative: `--reference` per source (needs a repeated-option parser change).
- Decision: GUI via the bundle exporter option. Rationale: Qt-free, testable in core; GUI change is one line.
