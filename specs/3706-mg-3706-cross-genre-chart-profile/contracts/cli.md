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
studio range screen --declaration DECL --statistics STATS --genre G --e41 E41.json --determinism RUN1.tsv
                    --determinism-rerun RUN2.tsv --scored SET=TABLE.tsv --variants SET=variants.tsv
                    [--scored ... --variants ...] --out SCREEN.json [--overwrite]
```

Each SET (`funk`, `lakh0`) pairs a MG-3703 scored table with its variant list. The determinism record (S4) is the two
MG-3703 runs of the same 20 files, compared per metric by the screen (wording note 2026-12-18: two tables instead of a
separate DET.tsv, so no extra tool writes it). Writes `mg.range_screen/1`.

## build

```
studio range build --declaration DECL --statistics STATS --screen SCREEN.json --e41 E41.json --genre G --out PROFILE.json [--overwrite]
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
| 7 | range.declaration_late, range.genre_ineligible, range.too_few_terms, range.not_gated, studio.output.exists | rule refusal; output exists without --overwrite |

Wording note 2026-12-18 (implementation): rule refusals use the studio refusal exit 7 (exit 6 is the studio export
failure code), so the table has no exit 6. `range.not_gated` (MG-3707 FR-015, owner decisions 243/244) is the refusal of
every optimisation path (suggest, headroom, campaign, staged campaign, factory genre table) for a range profile without
a passing gate record naming its exact sha256; there is no override. Reporting-only scoring (analyze, chart analysis)
may name a built range profile.
