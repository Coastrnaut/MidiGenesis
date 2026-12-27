# Contract: the five messages (MG-4264)

Exit codes, songs, charts, plans and projects do not change. A reply without such a case keeps its bytes.

## 1. Tracks left out of a MIDI file

The sentence, the same everywhere:

```text
the file has 2 more tracks than its header names, not imported: "KEYS" (track 4), track 5
```

Up to 256 tracks are named; then ` and N more` follows. In the notes of an import, `; midigenesis_ws import --lenient reads all tracks` comes after
it, as before.

- `chart-import`: `losses` has `{"code": "chart.import.tracks_left_out", "count": 2, "left_out": [{"name": "KEYS", "number": 4}, {"name": "",
  "number": 5}], "track": 3, "tick": -1}`. `track` counts from 0, as in the other losses. Standard error has
  `warning: chart.import.tracks_left_out: <sentence>`.
- `studio album add-track --song FILE.mid`: `warnings` has `import.tracks_left_out: <sentence of the import>`.
- `midigenesis_ws import` and `midigenesis validate`: the message `import.tracks_left_out: <sentence of the import>` is there already; now it names the
  tracks.

## 2. A listed part that does not sound (`song-from-source`)

One line on standard output for each section and part, in the order of the plan, before the `wrote` line:

```text
note: arrangement.role_missing: section "bridge" lists strings, but no note of it sounds there: neither the source nor the preset pop has this part
note: arrangement.role_missing: section "intro" lists piano, but no note of it sounds there: the part comes from the source, and the section does not carry the source
note: arrangement.role_missing: section "outro" lists lead, but no note of it sounds there: the source has no note of it there
note: arrangement.role_missing: section "outro" lists pad, but no note of it sounds there: its engine wrote no note
```

A part that sounds in the section only as the fill before the next section counts as sounding.

## 3. Words without effect (`studio song create`)

From the step `plan` on, when the built-in planner made the plan and the request is a text of the person (`mg.composer.brief/1`):
`result.unused_words` lists them in the order of the text, and `warnings` has

```text
no effect on this song: tuba, violin
```

At most 12 words are in the warning, then ` and N more`; the field has all of them. The rule is that of `midigenesis_ws compose --brief` (MG-3110).

## 4. The plan file of a fill (`mgl fill`)

When both files were written and at least one note changed, the reply ends with

```text
"note": "the fill is only in the project file; the plan file is the plan without it, so compiling that plan gives the song without the fill"
```

The help text of the command says: `the fill goes into the project only; the plan file stays the plan without it`.

## 5. A listed part of a score without music

An entry under what was not read: kind `part_missing`, `part` null, `part_name` the name (the identifier when it has none), `bar` null, detail
`the score lists the part "BASS", but the file has no music for it`. `score-check` shows it as a `not_read` line and counts it; the commands that
read a score and print `score_not_read:` print it there.
