# Contract: STYLE and `mgl validate --brief` (MG-1959)

## Grammar

`style = "STYLE" , word ;` (once per document; statement alternative after `genre`; canonical order
COMPOSITION, GENRE, STYLE, CHANNELS, ...). JSON: `"style": "lofi"`. Bad word: `mgl.sem.bad_style` (exit 5).

## Compile

Metadata `mgl.style` = the style; the note `mgl.compile.unrealized` (as for GENRE) says it changes no note.

## `midigenesis mgl validate PLAN --brief BRIEF.json`

| Case | Diagnostic | Exit |
|---|---|---|
| brief unreadable / not JSON | `PLAN: cannot read brief ...` on stderr | 3 |
| brief has no genre | note `mgl.sem.brief_no_genre` | as without --brief |
| plan has neither GENRE nor STYLE | note `mgl.sem.brief_unstated` | as without --brief |
| GENRE does not match | error `mgl.sem.brief_genre_mismatch` | 5 |
| STYLE does not match | error `mgl.sem.brief_style_mismatch` | 5 |
| all stated fields match | none | 0 |

Brief diagnostics are ordinary validation diagnostics: listed in text mode and counted, in `diagnostics` of `--json`
and in `validation` of `--lint --json`.
