# Contract: finding audition (MG-3779)

`shell::FindingAudition shell::planFindingAudition(const Composition& song, const analysis::Finding& finding)`
- Refusal order: finding.no_location (no tick span) -> the requestRepair refusals (repair.unavailable, repair.no_target,
  repair.no_change, repair.locked, repair.outside_scope).
- planned: repaired = requestRepair(...).repaired; startBar = song.timeMap.tickToBar(startTick).bar + 1;
  lastBar = song.timeMap.tickToBar(endTick - 1).bar + 1. Deterministic, read-only, Qt-free.

`gui::FindingAuditionPanel(AbAuditionController*, QWidget* parent)`
- `setSong(const Composition&, std::vector<analysis::Finding>)`: lists the findings (code, location, message); the button
  "&Audition before and after repair" is enabled only with a selected finding.
- `auditionSelected()` -> Status: plan; on refusal set the result text, return the refusal, leave the controller as it was.
  On a plan: controller.setSideLabels("before repair", "after repair"); load(song, repaired, {}, "finding:A:<hash>",
  "finding:B:<hash>"); setStartBar(startBar); setLoopRegion(startBar, lastBar, 1, 1) (a loop error is stated, the
  audition stays loaded at the start bar); result text = plan text.
- `resultText()`: the last sentence. Embeds AbAuditionPanel for play/switch/stop.

`gui::FindingAuditionPanel::setSource(Source)` (2026-12-21): `Source` returns the open song and its findings; the panel reads it when
it is shown and on `songChanged()` while it is visible. `StudioDocument::importReport()` is null unless the open song was
imported in this session. Tab id `finding_audition`, action `actionShowFindingAudition`, keys `finding.ab*`.
