# Data model: MG-975

- **No-peek allow-list** (tests/r6/r7/no-peek-intermediates.json, schema `mg.r7.no_peek_intermediates/1`): `files[]`
  of {path, entry, reason, equals}; all four non-empty. `equals` is a tests/fixtures/r6 manifest path (fixture copy) or
  a corpus-census path or source id with the same sha256 (recorded-source record). Sealed matches are never listed.
- **Regeneration registry** (tests/r6/r7/regeneration.json, `mg.r7.regeneration/1`): `captures[]` of {folder,
  regenerate[] | not_regenerated}; a regenerate row is {file, program, args[] (@SRC@ = repository), volatile[]}.
  Every tests/evidence/entries/*/real folder has exactly one capture.
- **Planted-fixture kit** (tests/r6/r7/planted-fixture-kit.json, `mg.r7.planted_fixture_kit/1`): `mappings[]` of
  {planted_callable, planted_fixture, expected}.
- **Residual baseline site** (docs/lab/round7/residual-python-baseline.md table): entry, site count, names, lines;
  kept as `# site <line>: <name>` in residual_eNN.py or `site <line>: <name> unneeded: <reason>` in the assertion map.
