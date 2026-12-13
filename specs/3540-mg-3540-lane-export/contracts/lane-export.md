# Contract: lane export

```text
midigenesis lanes export SONG --layout LAYOUT (--out FILE.mid | --dir DIR [--name NAME]) [--keep-empty] [--keep-sounds] [--exclude-muted]
                         [--assign "PART=LANE,PART=LANE"] [--report FILE.json] [--replace] [--verbose]
```

`PART` is the part's name or its number in the song. Output with `--verbose`: one line per part, one per lane, one per
note, and a last line. Without it: only the parts on a track of their own, the lanes with notes out of range, the notes and the last line

```text
part 1 "GTR L MUTE" -> 12 "Guitar left chug" notes=412 (words)
lane 12 "Guitar left chug" part notes=398 parts=2 doubled=14
lane 13 "Guitar right chug" double of lane 12 notes=398
lane 5 "Toms" empty (no track)
note: program changes and bank selects are not written (one per part, and 9 later ones); choose the sounds in the DAW
lanes-export song.mid layout=industrial-26 tracks=18 lanes=17 extra=1 notes=5120 doubled=14 song_sha256=...
```

`--dir` writes the folder of `midi-export` (song file, `stems/` with one file per lane, `stems.json`, checklist) and `tempo.mid`. `stems.json` then has the field
`lane_layout` with the report; its version stays 3. The lane files have no tempo and no metre. `--out` writes the song file alone.

Refusals: `lanes.empty` (no notes), `lanes.assign` (unknown part or lane), `lanes.channels` (more than 15 melodic lanes with `--keep-sounds`), exit 5; existing or unwritable file, exit 3. The report file has the schema
`mg.lane_export` version 1.

Tool `export.lanes` (needs the export permission): the project or candidate, `layout` (a shipped name, or the text of a layout file), `keep_empty`, `keep_sounds`, `exclude_muted`, `assign`
(list of part and lane); returns the file as base64 text with its hash and the same report. Nothing is written to disk.

Song plan: the header line `CHANNELS REPEAT` gives a melodic track without a free channel one of the channels 1 to 9 and 11 to 16 again, in order. Without it
`mgl.arr.too_many_tracks` stays, and its hint names the line.
