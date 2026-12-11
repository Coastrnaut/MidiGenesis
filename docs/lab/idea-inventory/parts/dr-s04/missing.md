# dr-s04 missing and partly done ideas

Slice: docs/lab/reference/catalog/strategies.md at pin f91f77541 (one file, read in full).

## Reference accuracy
- R-IDEA-40407 (partly done): the six percussion composition strategies cite a General MIDI key table marked "not document-verified". The mapping was checked against the project's own table; checking it against the GM1 document waits on an owner download (excluded.json:40).

## Catalog page freshness
- R-IDEA-40412 (partly done): strategies.md is generated, but tests compare only the fingerprint column for at least 200 of 292 rows. Names, descriptions, parameters, provenance, counts and missing rows can drift unnoticed; the other generated catalog pages already have whole-page freshness checks.
