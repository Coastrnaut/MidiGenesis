# Contract: theme check recurrence split (MG-2589, additive to mg.theme_check/1)

Top level (new): `main_within_section_repeats` (int|null), `main_cross_section_returns` (int|null).
Per theme (new): `within_section_repeats` (int|null), `sections_with_repeats` (int|null), `cross_section_returns`
(int|null), `cross_section_return_share` (number|null). Null when the theme is not checkable; share null for a
one-section song.
Per section of a theme (new): `within_section_repeats` (int).
Every existing field, finding and the schema id are unchanged. API: `analysis::themeCheck`, `analysis::themeCheckJson`.
