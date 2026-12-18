# Contract: `studio range` (MG-3706)

Songless studio commands, offline, no provider. Output JSON in the studio envelope. Interpretation: diagnostic, "outside
the human range, not a quality measure".

## variants

```
studio range variants --list LIST [--lead-lane-from MAP] --seeds 1,2,3 [--ops C0,...,C10] [--genre-median G]
                      --out DIR [--jobs N] [--overwrite]
```

LIST: one MIDI path per line (text before the first tab; `#` and blank lines skipped; relative to LIST's folder).
MAP: `entry<TAB>track name`; entries without a map line use the declared lead rule. `--genre-median` is required when
C10 is requested. Writes `DIR/<source sha256>/<op>-s<seed>.mid` and `DIR/variants.tsv` (data-model.md).

## screen

```
studio range screen --declaration DECL --statistics STATS --genre G --e41 E41.json --determinism DET.tsv
                    --scored SET=TABLE.tsv --variants SET=variants.tsv [--scored ... --variants ...] --out SCREEN.json
                    [--overwrite]
```

Each SET (`funk`, `lakh0`) pairs a MG-3703 scored table with its variant list. Writes `mg.range_screen/1`.

## build

```
studio range build --declaration DECL --statistics STATS --screen SCREEN.json --genre G --out PROFILE.json [--overwrite]
```

Writes `mg.range_profile/1`; refuses unless the screen record's input pins equal the given files' sha256.

## Scoring

`midigenesis analyze X.mid --weights range-<genre>` and chart analysis with the same weights name: per-term rows and the
composite (FR-016). `suggest --weights range-<genre>` → error "Range profiles unsupported".

## Exit codes

| Exit | Code | When |
|---|---|---|
| 0 | - | output written (variant rows may have status failed) |
| 2 | studio.usage.range | missing or bad option, C10 without --genre-median |
| 3 | studio.io.range | input unreadable, output not writable |
| 5 | range.statistics_field, range.declaration, range.screen_pins, studio.validation.list | malformed or inconsistent input (names the field, file or metric) |
| 6 | range.declaration_late, range.genre_ineligible, range.too_few_terms | rule refusal |
| 7 | studio.output.exists | output exists without --overwrite |
