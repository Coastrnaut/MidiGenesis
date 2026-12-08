# Data model: MG-914

- Entry: id `^E\d+$`; text; sha256 = sha256(text UTF-8); index_sha256 (nullable); fields map; weight; family (nullable,
  first word; none when empty, `none...` or `-`); moves, methods (comma lists, `none` -> empty); fallback, support_rule
  (nullable); configurations ⊆ {release, core-release, fp-fast-probe} (default [release]); paper {supported, null,
  contrary}; margin (nullable positive number); confirmatory = weight == "contrast".
- Frozen record (`midigenesis.r6.runner_frozen.v1`): runner_version `r6-runner/1.0.0`, entries, claim_table_rules
  {path, sha256|null}, multiplicity_registry {path, sha256, deviations}.
- Registry (`midigenesis.r6.multiplicity_registry.v1`): source; families {Cxx-Rn: {kind confirmatory, correction holm,
  alpha 0.05, members}, Exx:exploratory: {kind exploratory, correction bh, q 0.05, member_prefix}}; entries {Exx:
  {weight, family, moves, methods, fallback, support_rule, keys}}.
- State: write is add-only: absent -> recorded; recorded never changes (refused, exit 7).
