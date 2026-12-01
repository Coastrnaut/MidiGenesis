# Data model: MG-406

- ShellChoice { shell: "classic" | "studio2"; fromFlag: bool; unknown: bool; requested: string } - from the command
  line; last `--shell` wins; unknown keeps the default.
- PreferenceRule { key (or prefix ending in "/"); shared: bool; note } - longest prefix match; unknown key -> none.
- ParityRow { object; kind "action" | "dock"; reach same-menu-command | merged-dock | missing; route } and
  ParityReport { rows; missing(); passes() = rows non-empty and missing 0 }.
- Settings keys: shared `keymap/*`, `ui/theme`, `ui/reducedMotion`, `ui/followPlayhead`, `midi/*`, `export/*`,
  `window/geometry`; per shell `window/state` (classic), `window/studio2/state` and `shell/*` (Studio 2.0).
