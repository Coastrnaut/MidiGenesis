# Noncolour cues (MG-532)

Every state the studio shows for locks, proposal status and layers has a cue that is not colour: an outline, a fill
pattern or a short text badge. The catalogue below is produced by `mg::tl::cueCatalog` from the same functions the
views draw with (the piano roll's `roll::cuesFor`, the timeline's lane badges, clip and marker outlines), so it cannot
drift from what is painted. CTest `core.noncolor_cues` fails when two states of one surface differ only by colour;
`test_noncolor_cues` paints one tile per state, all tiles of a surface in the same track colour, and checks that every
pair still differs after simulated protan, deutan and tritan vision (Machado et al. 2009, severity 1.0) and in
greyscale (CIE L*), in the light, dark and high-contrast themes.

| Surface | Category | State | Outline | Pattern | Text |
|---|---|---|---|---|---|
| Piano-roll note | lock | unlocked | none | track pattern | track number |
| Piano-roll note | lock | locked | dashed | track pattern | `L` + number |
| Piano-roll note | lock | locked and selected | thick | track pattern | `L` + number |
| Piano-roll note | proposal | not proposed | none | track pattern | number |
| Piano-roll note | proposal | proposed addition | dashed | track pattern | `+` + number |
| Piano-roll note | proposal | proposed removal | dashed | cross-hatch | `x` + number |
| Piano-roll layer | layer | active track | none | track pattern | number |
| Piano-roll layer | layer | context (ghost) track | thin | track pattern | number in parentheses |
| Piano-roll layer | layer | selected note | thick | track pattern | number |
| Piano-roll layer | layer | locked context note | dashed | track pattern | `L` + number in parentheses |
| Timeline lane header | lock | unlocked / locked | none | solid | name / name + `L` |
| Timeline lane header | layer | audible / muted / solo | none | solid | name / + `M` / + `S` |
| Timeline clip | lock | unlocked / locked | none / **dashed (new)** | track pattern | none |
| Timeline section marker | lock | unlocked / locked | thin / dashed | solid | section label |
| Timeline lane selection | layer | unselected / selected / active | none / thin / thick | solid | none |
| AI overlay status | proposal | queued, running, waiting review, staged, approved, rejected, interrupted, uncertain, candidate, stale | none | solid | the stored status word |

The only gap found was the timeline clip: a locked track's clips looked exactly like unlocked ones (red-phase log in
`.autonomy/evidence/MG-532/`). Locked clips (lane locked or containing locked notes) are now drawn with a dashed
outline; the lane header keeps its `L` badge.

Measured minima (share of tile pixels that differ by ΔE ≥ 10; greyscale |ΔL*| ≥ 10), lowest pair per view:
see `.autonomy/evidence/MG-532/test_noncolor_cues.txt`. The threshold (0.5% of a tile's pixels, about 10 pixels, at ΔE 10) is a design choice; the first run used 1%, and a one-letter badge covers 0.99% of a tile.

Limitations: simulation, not observation of people with colour-vision deficiencies (owner-pending review). The
piano-roll cues are audited, not changed, here (concurrent MG-530 work). Bitmap icons are not used; badges and
patterns serve as icons.
