# Research: MG-1186

## R1. Purpose names (no collision with any tracked path, checked 2026-12-10)

| Old | New | What it holds |
|---|---|---|
| tests/round3_ux.cmake | tests/ux_design_checks.cmake | comments only (moved UX checks) |
| tests/round4_ai_flow.cmake | tests/ai_actions.cmake | contextual AI actions, activity view |
| tests/round4_ai_song.cmake | tests/ai_song_flow.cmake | AI song flow |
| tests/round4_docs.cmake | tests/guided_tour.cmake | first-run guided tour |
| tests/round4_online.cmake | tests/online_offer.cmake | online-offer policy, start screen |
| tests/round4_workspace.cmake | tests/studio_pages.cmake | studio task pages, Panels tab |
| tests/round5_campaign.cmake | tests/provider_campaign.cmake | provider batch campaigns |
| tests/round5_handoff.cmake | tests/reconciliation_notes.cmake | comments only (moved checks) |
| tests/round5_journeys.cmake | tests/scripted_journeys.cmake | scripted journeys |
| tests/round5_judge.cmake | tests/pairwise_judge.cmake | pairwise judge |
| tests/round5_listening.cmake | tests/preference_loop.cmake | owner preference loop |
| tests/round5_prompt_kit.cmake | tests/prompt_kit.cmake | prompt kit |
| tests/round5_refused_plan.cmake | tests/refused_plan.cmake | refused plan retention |
| tests/round5_register_planner.cmake | tests/register_planner.cmake | register planner |
| tests/round5_song_album_guide.cmake | tests/song_album_guide.cmake | song and album guide |
| tests/round5_songwriter_guide.cmake | tests/songwriter_guide.cmake | songwriter guide |
| tests/r6_adherence.cmake | tests/adherence.cmake | adherence instrument |
| tests/r6_campaign_guards.cmake | tests/campaign_guards.cmake | campaign guards |
| tests/r6_metric_validity.cmake | tests/metric_validity.cmake | metric validity |
| tests/r6_mock_provider.cmake | tests/mock_provider_faults.cmake | mock provider fault injection |
| tests/r6_registry_report.cmake | tests/registry_report.cmake | registry report |
| tests/r6_screen.cmake | tests/originality_screen.cmake | originality screen |

Alternatives: capability folders now (rejected: MG-1033 owns that layout, spec FR-007).

## R2. The round3_ux include

- **Finding**: tests/governance/CMakeLists.txt is pulled in with `include()` from tests/CMakeLists.txt:46, so its
  `${CMAKE_CURRENT_SOURCE_DIR}` is `tests/` and line 417 includes `tests/round3_ux.cmake`: the include is live. The
  file (like round5_handoff.cmake) registers no test today, only comments. Decision: rename and repoint both; deleting
  them is left to MG-1033 (reported as a follow-up).

## R3. Readers

- Code: 21 include lines in tests/CMakeLists.txt (162-225), 1 in tests/governance/CMakeLists.txt:417; comments in
  tests/repo_check/batches/r6-273.cmake:2 and r6-282.cmake:3. Mentions in r6-274.cmake, r6-278.cmake and
  tests/repo_check/parity/*.json name `round3_research`, `round4_research`, `round5_research`, files already removed
  (history), not part of the 22: left for MG-1187/1188.
- Live engineering doc: docs/lab/engineering/backlog/plan.md:185 (scope text of this feature: left, it describes the
  feature). docs/lab outside engineering (eng-support, process, round6) is research's (RP-235) and dated; not edited.
- Registration list and hash pins: none of the 22 is on the registration list; checked again with
  `mg_ledger registration-paths` at implement time.

## R4. Path map name

- **Decision**: `docs/lab/history-words/engineering-path-map.tsv` (engineering files in the shared folder are named
  `engineering-*`), replacing the spec's `path-map.tsv`; shared by MG-1186, 1187, 1188 and 1195.
