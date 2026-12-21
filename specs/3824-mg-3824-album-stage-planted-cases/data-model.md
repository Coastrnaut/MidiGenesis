# Data model: `mg.album.stage_cases/1`

`tests/fixtures/album_stage/planted/cases.json`:

- `schema`: `mg.album.stage_cases/1`; `version`: whole number, starts at 1.
- `files`: file name to sha256 of its text with line feeds only. Every `.json` and `.mgl` file of the folder except the index.
- `cases[]`: `name` (`FX-<measure>-P` or `-F`), `measure` (`A1` to `A6`, `H1`), `planted` (words), `album`, `songs` (files in realised
  order), `label` (`holds` or `violated` in this set), `where` (empty for `holds`; else song ids, joins `a>b` or pairs `a=b`).
- `not_expressible[]`: `name`, `reason`.

Rules: 7 measures with one P and one F each, in `cases` or in `not_expressible`, no name twice.
