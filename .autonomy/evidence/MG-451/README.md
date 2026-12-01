# MG-451 Plan card: evidence

Worktree agent run on 2026-12-01, on top of the MG-450 commit.

## Red phase

- `red-phase-build.log`, `red-phase.log`: `include/midigenesis/composer/plan_card.h`, `core.composer_plan_card` and
  `test_plan_card_panel` were written first; with stubs both built and failed (`core.composer_plan_card` at the first
  card build; the panel test on missing behaviour).

## Build

- `build-targets.log`: the two targets after the implementation (clean on the first build).
- `configure.log`, `build-release.log`: full Release build with /W4 /WX, exit 0, no warnings.
- `core-configure.log`, `core-build-release.log`, `ctest-core-release.log`: Qt-free core preset in Release (lead rule
  2026-12-01); `core.composer_*`, MGL, lead composer and workspace core checks 48/48 passed.
- `arch-check.log`: clean.

## Tests

`ctest-release-targeted.log` (171 tests: every `core.composer_*`, every `*_panel`, the wizard, the prompt history SQLite
test, the MGL and lead composer suites, all `governance.*`, `docs.*`, `research.*`, `ux.*`): 171/171 passed.

`core.composer_plan_card` (Qt-free): a hand-written fixture plan (key D minor, tempo 90 then 120 at bar 9, meter 4/4 then
3/4 at bar 13, six sections, a harmony with a repeat group and a chorus harmony, a theme and a transformed answer, five
tracks) against independent oracles: section order, start bars and bars; chords per bar with repeats unrolled and
cycling; themes (motif length, source, transforms); tracks in order with instrument and role; the duration
(65.33 s, "about 1 min 5 s (estimate)"); plain-language lines. The advanced text re-parses to an equal plan
(`mgl::sameAst` and identical canonical JSON) for the fixture, every model example and lead composer plans for every
genre preset at 60, 200 and 600 seconds; a changed plan does not match. Edge cases: no sections (no duration, "no
sections yet"), a 70-bar section (64 chord bars listed, 6 counted), no harmony. Brief refusals (invalid, imitation,
empty). Workspace: no plan -> none; an attached plan -> accepted; a detached plan -> detached with its reason; showing
the stored plan and previewing from a brief leave branch heads, checkpoints, event count, sequence and the stored brief
draft unchanged.

`test_plan_card_panel` (offscreen, real SQLite workspace): naming scan clean; keyboard focus on every control; the
stored plan is shown with the accepted source, "2 sections, 16 bars" and the chord row; the advanced view is read-only,
hidden until toggled, equals `mgl::formatText` of the plan and re-parses to it; the brief preview says preview and its
advanced text matches; the revision token, checkpoint count and transport counters are unchanged; legacy and empty
workspaces say there is no plan; an empty brief gives no preview.

## Spec Kit

- Analyze (`analyze.md`): 0 critical, 0 high (2 medium, 1 low).
- Converge: converged, no tasks appended.
- Checklists left unchecked for the lead: requirements.md 0/16, plan-card.md 0/18.

## Limitations

- Durations are estimates from bars, meters and tempos (mid-bar tempo changes apply from that bar).
- The preview uses the offline lead composer only and is not stored; accepting or editing a plan is MG-452.
- The panel is not docked (seam for MG-402..406). No provider was contacted; no musical-quality claim.
