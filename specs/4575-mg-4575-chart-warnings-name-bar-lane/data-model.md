# Data model: MG-4575

**Chart place** (not stored):

| Field | Rule |
|---|---|
| lane | lane code; for a silence `ALL` |
| section | name of the section; empty if the pattern isn't used |
| section_bar | bar in the section, 1 or more; 0 if not used |
| song_bar | bar of the song, 1 or more; 0 if not used |
| line (beside the place) | line of the chart; 0 for a silence |
| places | number of places, 0 if not used |

**Finding**: code, place, text; not stored with a song. Extra fields:

| Code | Extra |
|---|---|
| five codes of unplayed controls, as today: `chart.control.outside`, `chart.control.ramp_past_end`, `chart.velocity.not_carried`, `chart.velocity.rest_only`, `chart.mark.short_ignored` | none |
| `chart.bend.falls_back` | value, step of the fall, note, its end, suggested bend |
| `chart.mute.more_lanes` | list of lanes with notes |
| `chart.song.silence` | last song bar, seconds, next lane; `song_bar` is the first |

**Places**: uses of the pattern in played sections (control, bend); playings of the section (mute); 1 (silence).
