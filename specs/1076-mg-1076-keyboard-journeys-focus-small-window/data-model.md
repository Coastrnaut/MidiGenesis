# Data model: MG-1076

- **StateCriticalControl** (Qt-free): `control` (object name), `state` (song_created | proposal_pending |
  idea_imported), `workspace` (Compose).
- **JourneyStep**: `path` (first_song_export | develop_idea), `step`, `key`, `focus_object`, `accessible_name`,
  `outcome` (passed | failed), `detail`.
- **FocusCase**: `id` (hidden_by_state | dialog_closed | workspace_switch | job_finished | area_folded), `expected`,
  `actual`, `outcome`.
- **LayoutCell**: `text_scale` (100 | 150 | 200), `workspace`, `level`, `control`, `visible`, `inside`, `unclipped`,
  `scrolled_into_view` (nullable), `outcome`.
