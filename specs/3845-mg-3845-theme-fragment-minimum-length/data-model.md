# Data Model: MG-3845

- **ThemeSearchReport.version**: 1 (default) or 2.
- **ThemeSearchReport.minFragmentNotes**: the minimum used (v1: the caller's, 2 by default).
- **v2 JSON**: as v1 plus `schema` = `midigenesis.theme_search_report.v2`, `report_version` = 2,
  `min_fragment_notes` = N, `changes` = ["MG-3845: fragments need at least N of M theme notes (version 1: K)"], K the caller's minimum;
  for a theme of three notes or fewer ["MG-3845: a theme of M notes has no fragments (version 1: from K notes)"].
- **ThemeSearchReport.callerMinFragmentNotes**: the caller's minimum, which version 1 uses.
  The v1 JSON has none of these keys and keeps `midigenesis.theme_search_report.v1`.
