# Contract: `IN <SECTION> { THEME <name> }`

Grammar (override block item): `THEME <identifier>` — names a THEME or PHRASE.
Canonical format order inside IN: ENGINE, THEME, DENSITY, PARAM..., VARIATION, MUTE.
JSON: `{"section": "CHORUS", "theme": "HOOK"}` in `tracks[*].overrides[*]`; schema property `theme` (identifier).
Errors: unknown name → `mgl.sem.unknown_reference` at `/tracks/i/overrides/k/theme`; twice in a block →
`mgl.parse.duplicate_item`. Override with ENGINE and THEME → `mgl.compile.unrealized` note (theme ignored).
Compile: the section plays the theme tiled from the section start; notes carry `motifId` = theme name.
