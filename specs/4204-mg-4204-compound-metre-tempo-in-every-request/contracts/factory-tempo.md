# Contract: tempo text, plan note and remark

## Commands that make a brief

`factory brief`, `factory pool`, `factory import`, `factory ask` and the studio's Song factory panel: a brief in a
compound metre has `"tempo_text":2`. Other briefs have no such field.

## `factory check-pool` and every reader of a pool

| Case | Result |
|---|---|
| `tempo_text` other than 2 | `brief N: factory.pool_range: tempo_text: …`, exit 5 |
| `tempo_text` 2 in a metre that isn't compound | `brief N: factory.pool_range: tempo_text: …`, exit 5 |

## `factory prompt`, `factory plan`, `factory run`

The tempo line of [data-model.md](../data-model.md). With `--x1-brief-sha256` and no `--sent-brief`: always text 1.

`factory plan` prints one more line when N compound briefs have text 1, and only then:

```text
note: 2 briefs in 6/8, 9/8 or 12/8 give only the felt tempo; make or import the pool again for the text with the TEMPO number to write
```

(`1 brief in … gives` for one.) Exit code, plan and files are the same with and without the note.

## `factory post`

After the result line, one line per remark:

```text
remark factory.tempo.felt: the song starts at TEMPO 88, the felt tempo asked for; in 12/8 the felt 88 is written as TEMPO 132
```

`--json` prints the record, which has the list `remarks`. Exit code: 0 ready, 5 held, as before.

Request looked up in this order: `--pin prompt=FILE`; `request.txt` beside the reply; `request.txt` one folder up when
the reply's folder is named `attempt-…`. The first file that exists decides.
