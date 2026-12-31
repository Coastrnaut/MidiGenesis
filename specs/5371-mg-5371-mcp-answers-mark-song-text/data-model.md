# Data model: MG-5371

## The field

| Name | Type | Value | Where |
|---|---|---|---|
| `song_text_is_data` | boolean | always true; never false, never null | at the top of the answer's fields, and in the text of the answer when that text is the same data |

## A row of the kept list (tests/ai/boundary/song-text-tools.tsv)

| Column | Content |
|---|---|
| tool | the name of the tool; every tool of the server once |
| song_text | yes or no |
| place | for yes: a place in the answer, as in free-text-fields.tsv; `-` when the text stands in a part of the answer that has no fixed description; for no: `-` |
| reason | what kind of text it is, or why it isn't song text |
