# Data model: paraphrase set (MG-713)

- **Template**: `id` (snake case, unique), `cls` (exactly one used class), `field` (tempo, metre, key, length,
  sections or none), `group` (tempo templates share group `tempo`, others none), rewrite function. Frozen in
  validity.py and listed in the README.
- **Paraphrase record**: `id` (`main-NN-pKK`, KK 01..10), `draw` (int), `templates` [{id, class}] in application
  order (1..3), `text` (string, differs from the original and from the other nine), `targets` (sidecar object, equal).
- **Brief file**: schema `midigenesis.r6.paraphrase_set.v1`, brief_id, source, source_sha256, sidecar, seed,
  original, paraphrases (10).
- **Manifest**: schema `midigenesis.r6.paraphrase_manifest.v1`, files, set_sha256, generator, generator_version,
  count.
- **Canonical mention** (audit): `num:<int>`, `metre:<N/D>`, `key:<tonic> <mode>`, `genre:<word>`, `section:<word>`.

Validation: see contracts/paraphrase-set.md. State: files are regenerated only with `write` after a generator version
bump; the checks are read-only.
