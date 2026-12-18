# Research: MG-3692

## R1 How chart-write learns the generator

- **Decision**: an explicit, catalogue-checked declaration (`generated`), recorded with `basis: "declared"`.
- **Rationale**: chart-write receives finished notes; the fitted generator output depends on the full `preview` /
  `generate --fit-parent` context (seed, parameters, bars, fit moves). The preview manifest's fingerprint is taken before
  the fit, so it cannot be compared with written notes.
- **Alternatives**: regenerate inside chart-write (needs the whole fit pipeline in the writer; rejected for scope);
  compare against the manifest fingerprint (pre-fit, does not match written notes; rejected).

## R2 Catalogue version

- **Decision**: the strategy's registered version plus `catalogue_sha256` = sha256 of `id@version;` over the registry
  list, the key `reproducibilityManifest` already hashes. Factor it into one function so both agree.
- **Alternatives**: catalog-metadata snapshot hash (covers parameter metadata, changes for unrelated edits; rejected).

## R3 Keeping old traces identical

- **Decision**: fields are added only when a directive has a generator; nothing else in the trace changes.
- **Rationale**: MG-3691 and Music bind trace files by sha256; new requests without a declaration must hash the same.

## R4 MG-3691 compatibility

- **Decision**: generator directive op = strategy id. MG-3691's `gen171_provenance` (ea5743f84) treats every op outside
  `write, replace, changes, policy, input_policy` as a generator and reads occurrences by directive index, so it labels
  a declared write gen171 unchanged. Extra keys are ignored by its `trace_objects`/`read_traces` (they check required
  keys only).
- **Note**: a partially declared write keeps a `write` directive; MG-3691's conservative "mixed" rule then counts the
  write directive's removals of earlier notes as post edits. That is the reader's rule and stays as it is.

## R5 Directive assignment for written notes

- **Decision**: pass the declared notes as section-relative rows to the trace; an added or changed occurrence whose after
  row equals a declared row (each declared row used once) takes that entry's directive. Unmatched declared rows reduce
  `traced_notes`.
