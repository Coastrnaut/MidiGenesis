# Contract: theme search report version 2 (MG-3845)

- `searchTheme(song, theme, options)` = version 1, unchanged.
- `searchTheme(song, theme, options, 2)`: same search with `minFragmentNotes = themeFragmentMinimumV2(n, options.minFragmentNotes)`.
- `themeFragmentMinimumV2(n, m)` = min(n - 1, max(3, ceil(3n/4), m)) for n >= 4; n for n <= 3, so such a theme has no fragments.
- JSON v2 keys: see data-model.md. Version 1 JSON byte-identical to before.
- Any other version: `development.bad_version` error.
- Check `core.mg3845_theme_fragment_minimum` prints `mg3845_theme_fragment_minimum_check: OK`.
