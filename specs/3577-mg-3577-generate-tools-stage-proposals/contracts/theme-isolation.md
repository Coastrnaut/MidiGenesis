# Contract: theme isolation (mg_core, namespace mg::mgl)

- `std::vector<ThemeCell> themeConsumers(const Document& plan, const std::string& theme)`: in plan track order, then
  section order; empty for an unknown theme.
- `Result<ThemeClone> cloneThemeForCell(const Document& plan, const std::string& theme, const std::string& track,
  const std::string& section)`: ThemeClone{plan, name}. Refusals: `mgl.clone.unknown_theme`,
  `mgl.clone.unknown_track`, `mgl.clone.unknown_section`, `mgl.clone.not_used`, `mgl.clone.via_phrase`.
- Compiling the returned plan gives the same notes as the input plan. A replace_motif on `name` changes only notes of
  that track in that section.
