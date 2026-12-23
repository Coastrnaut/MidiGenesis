# Contract: roll edit refused inside a region lock

| Lock aspect | Refused (lock named, nothing changed)            | Allowed (stored)        |
|-------------|---------------------------------------------------|-------------------------|
| all         | pitch, move, resize, velocity, delete, add (8/8)  | -                       |
| time        | move, resize, delete, add (key and mouse)         | pitch, velocity         |
| edit        | pitch, velocity, delete, add                      | move, resize (key and mouse) |

Edits: Up (pitch), Right (move), Alt+Shift+Right (resize), = (velocity), Delete, mouse drag (move), start-edge drag
(resize), draw-tool click (add).

Refusal: code `pianoroll.region_locked`; text contains `region:rl1`, the kind (`time lock` / `edit lock`) and the reason.
The studio shows it as the roll's refusal (wrapped as `pianoroll.apply_failed` by the editor). Command line studio edit:
`ws.service.locked`.

Tests:

| Registered test | Slot | Checks |
|---|---|---|
| backlog.mg_3928.ac01 | rollEditsHonourRegionLocksClassic | 24 classic cases as the table, saved .mgproj read back |
| backlog.mg_3928.ac02 | rollEditsHonourRegionLocksSongFolder | 24 song-folder cases, head version |
| backlog.mg_3928.ac03_planted | rollEditsHonourRegionLocksPlanted | the roll's submitted edits replayed on roll::applyEdit: each protected one refused with pianoroll.region_locked naming rl1, song unchanged; with the check removed (locks taken out) they break the lock |
