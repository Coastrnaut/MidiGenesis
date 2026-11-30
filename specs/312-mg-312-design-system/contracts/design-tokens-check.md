# Contract: design_tokens.py

- `python -I scripts/design_tokens.py report [--root DIR]` rewrites the generated section of docs/round3/design/design-system.md (`<!-- contrast:begin -->` … `<!-- contrast:end -->`).
- `python -I scripts/design_tokens.py check [--root DIR]` exit 0 with last line `design tokens: 3 themes, N pairs checked, min ratio R, palette min dE D, 0 defects`; exit 1 with `ERROR <class> <where>: <reason>`; classes: schema, contrast, theme, palette, cvd, status, icon, qt, type, spacing, size, stale; exit 2 unreadable.
- Ratios computed in full precision; displayed rounded to 2 decimals in the table only.
