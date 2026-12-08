# Contract: E64 entry (MG-938)

## Commands

- `mg_evidence entry describe --entry E64` -> `mg.entry.describe/1` with SONGS, SEED, SONG_DIR, DRUM_CHANNEL,
  CARD_INPUT, KINDS; `overridable: [SONGS, KINDS]`.
- `mg_evidence entry step --entry E64 --step perturbations --run DIR` -> writes DIR/perturbations.json from the
  recorded `metrics card --all` result (or its unknown-only form), prints its sha256.
- `mg_evidence entry step --entry E64 --step writer --song S --run DIR` -> prints `observed`, `writer_moved` or the
  failure status of the identity analysis.
- `mg_evidence entry analyze --entry E64 --run DIR [--test-overrides FILE]` -> writes DIR/cells.json and prints the
  result; refusals as E03.

## Expected call plan

Old: `--help`, `metrics card --all`, per song: `analyze --all --input <plan>`, `export --input <plan> --format mgproj
--out <work>/project`, `export ... --format mid --out <work>/smf1`, `export --input <smf1> --format mid --out
<work>/smf2`, `analyze --all` on project, smf1, smf2, identity, then per observed perturbation cell `analyze --all`.
The chain stops at the first unobserved step, as today. Declared: `smf dump --input <smf1> --notes`, `smf write
--from <work>/identity-notes.json --like <smf1> --out <work>/writer-identity.mid`, and per cell `lab perturb --input
<smf1> --kind <k> --strength <L> --seed <20261203+n> --out <work>/<kind>-<L>.mid`.

## Studio keys read (condition 9)

- catalog `result.commands[].id`; cards `result.cards[].id`, `.definition.formula|scope|unknown_when`;
  analyze `result.report.metrics[].id|value|unknown`; export `result.files[0].name`; smf dump `result.notes`;
  lab perturb `result.status`, `result.moved`.

## Optional keys (FR-018, condition 10)

- analyze `result.report.metrics[].unknown` and `.value` are required: src/analysis/registry_report.cpp:47 and :51 write
  both on every path (value null when unknown). Further optional keys, if any, are added with their emitter citation by
  task T029.
