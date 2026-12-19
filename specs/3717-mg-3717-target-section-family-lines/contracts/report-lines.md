# Contract: located family lines

Text (after the verdict line and gate lines), one per low family of V4 (check) or the song (score), in family order:

    family F low in section S "NAME" (bars A-B): 0.412 (v1 0.733); terms: metric.one low, metric.two high

`(v1 ...)` only in a check (`n/a` when null); `terms: none` when no term is below 1. JSON: `section_families` and
`low_sections` added to `v1`, `v4` (check) and `song` (score); nothing else changes.

The direction word is descriptive: `low` (lower-side term) or `high` (upper-side term), never a verb (research
2026-12-19 condition 2: descriptive direction words).
