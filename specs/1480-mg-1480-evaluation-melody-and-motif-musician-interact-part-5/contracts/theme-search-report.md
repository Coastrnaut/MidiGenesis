# Contract: theme search (MG-1480)

`Result<ThemeSearchReport> analysis::searchTheme(const Composition&, const std::vector<Note>& theme, const DevelopmentOptions& = {})`
Errors: as MG-680 (`development.bad_motif`, `development.no_top_voice`).

`Json themeSearchReportJson(const ThemeSearchReport&, const DevelopmentOptions& = {})`:
```
{ "schema": "midigenesis.theme_search_report.v1",
  "theme": {"notes": N, "start_tick": t0, "end_tick": t1},
  "options": {... MG-680 options ...},
  "hits": [ {"track_index", "track", "role", "voice", "family", "type", "source", "bar", "beat", "bar_last",
             "start_tick", "end_tick", "semitones", "matched_notes", "theme_notes"} ] }
```
Types: MG-680 types for `direct`; `inverted` or `inverted_<MG-680 type>` for `inverted`.
