# Contract: production export rules (MG-2112)

`midigenesis midi-export SONG --dir DIR [--name N]`

| Case | Result |
|---|---|
| writer rewrite on a locked track or note | exit 5, stderr `[production.locked_track] track N "Name" is locked: ...`, no folder |
| last bend of a track not centre | song file and stem end with bend 0 at the track end; stdout `midi_bend_centred: track N "Name": pitch bend back to centre at tick T` |
| otherwise | unchanged bytes and output |

Stored versions: reading a version whose content is damaged fails with a typed `ws.*` error; other versions read and
export as before.
