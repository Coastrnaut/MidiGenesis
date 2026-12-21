# Data model: MG-2591

## SectionCollisions (arrange)
| Field | Type | Rule |
|---|---|---|
| section | string | composition section label, song order |
| pitchedNotes | count | pitched-track notes starting in the section |
| collidingNotes | count | of those, notes colliding (song-total definition) |
| rate | number | collidingNotes / pitchedNotes, 0 when no notes |
| pairs | list of {a, b, notes} | track names (a before b in score order), notes = both directions; notes > 0; ordered by notes desc, then a, b; at most 64 |

## SectionBreakdown (arrange)
- `sections`: list of SectionCollisions (one per composition section)
- `outsideSections`: colliding notes whose start lies in no section
- Invariant: sum(sections.collidingNotes) + outsideSections == registerCollisions(c).collidingNotes

## RegisterPlan (mgl) additions
- `sectionsBefore`, `outsideSectionsBefore`: breakdown of the first seed's current-plan composition
- `sectionsAfter`, `outsideSectionsAfter`: breakdown of the chosen layout's composition (equal to before when unchanged)
