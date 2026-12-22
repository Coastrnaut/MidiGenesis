# Data model: MG-3356

Seam row (each element of `records[].boundaries[]`), added fields:

| Field | Type | Rule |
|-------|------|------|
| pitch_jump_from_track | string or null | track of the last melody note before the boundary; null unless attribution is "reproduced" |
| pitch_jump_to_track | string or null | track of the first melody note after it; same null rule |
| pitch_jump_attribution | string | "reproduced", "not_reproduced" or "no_jump" |
| density_step_track | string or null | track with the largest absolute per-track change; ties to the earlier track; null when density_step_signed is null or every change is 0 |
| density_step_track_signed | number or null | that track's change (bar holding B minus bar before), onsets per quarter; 0 when no track changed; null when density_step_signed is null |
| audition_from_bar | integer | max(1, bar - 1) |
| audition_to_bar | integer | bar |

All earlier fields are unchanged.
