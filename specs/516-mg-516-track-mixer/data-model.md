# Data model: MG-516

| Value | Where | Saved | Exported | Undo |
|---|---|---|---|---|
| mute | `Track::muted` | yes | standard MIDI: all tracks kept; production MIDI: dropped only with "exclude muted" | one step |
| solo | `Track::solo` | yes | not a MIDI concept (playback only) | one step |
| MIDI volume | CC7 at tick 0 in `Track::controls` (-1 = none, 0..127) | yes | yes (CC7) | one step |
| MIDI pan | CC10 at tick 0 (64 = centre) | yes | yes (CC10) | one step |
| preview trim | `PreviewMix.strips[id].trimDb` (-24..+12) | no (session) | never | none |
| preview mute | `PreviewMix.strips[id].previewMute` | no (session) | never | none |

Audibility order: muted → preview muted → soloed elsewhere → empty → audible.
`PreviewMix::key()`: "" when neutral; otherwise `id:trim:mute;` per non-neutral strip, in id order.
