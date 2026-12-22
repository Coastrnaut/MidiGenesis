# Contract: section contrast parts report (Qt-free API)

`mg.section_contrast_parts/1`: `schema`, `source`, `segments` [{`label`, `first_bar` (0-based), `bars`, `onsets`,
`skipped`, `reason` (when skipped: "no onset")}], `pairs` [{`from`, `to`, `onset`, `voicing`, `dynamics`, `density`,
`material`, `reasons` {field: text} for null fields}], `reason` (no pairs). Every contribution in [0, 1] or null.
checkSectionContrastParts codes: `section.parts.field` (a contribution missing), `section.parts.skipped` (a segment
without onsets not flagged, or a skipped one without reason).
