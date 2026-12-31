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
| place | for yes: a place in the answer, as in free-text-fields.tsv; `-` when the text stands in a part of the answer whose fields the listing doesn't describe one by one (the table below); for no: `-` |
| reason | what kind of text it is, or why it isn't song text |

## The ten yes rows without a place

The listing describes the part of the answer that holds the text only as an object or as one text, so the free-text list has no place for them. The test gives a real answer with a planted text for each.

| Tool | Where the text stands |
|---|---|
| evaluate.adherence | in the compared items: names of sections and tracks |
| harmony.apply | in the record of how the notes were made: the name of the harmony |
| score.screen | in the compared lines: the track names |
| song.compose_draft | in the record of the draft: the title |
| song.export | in the exported plan text and in the MIDI file |
| song.history | in the list of versions: reasons and version names |
| song.info | in `workspace`: the title |
| song.merge | in the report of the merge: names of sections, parts and themes in the changes and conflicts |
| song.promote | the same |
| song.read | in `summary`: the track names; in `score`: the whole song |
