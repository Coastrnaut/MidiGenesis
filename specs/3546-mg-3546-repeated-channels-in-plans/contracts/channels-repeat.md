# Contract: CHANNELS REPEAT

```text
MGL 1
COMPOSITION "Wall of layers"
CHANNELS REPEAT
```

- Optional, at most once (`mgl.parse.duplicate_statement`); another word gives `mgl.parse.expected`. `mgl format` writes it after GENRE.
- JSON plan: `"channels": "repeat"`; another value is refused like every other wrong value of an enumerated field.
- Assignment: channels written in the plan stay. Drum tracks use channel 10. The other tracks take the free channels from 1 up; after the last free one they take
  1 to 9 and 11 to 16 in turn, beginning again at 1.
- One warning `mgl.arr.channel_conflict` at the first track with a repeated channel: the file is for a DAW, a single synthesizer would mix tracks.
- Without the line a plan with too many melodic tracks is refused with `mgl.arr.too_many_tracks`, and the hint names the line.
- `midigenesis song-from-source`: the section plan may have `"channels": "repeat"`; another value gives `song_from_source.bad_plan`, exit 5.
