# Research: MG-574 Professional guide

No new external source (range S950..S959 unused). Facts come from the feature specs and quickstarts of MG-377..391,
MG-393..406, MG-409..446, MG-497..506 and their registered tests; HCI and DAW research behind them is already
registered (S490..S495 keyboard conventions, MG-306 DAW editing conventions).

## Decision 1: traceability unit = `###` section

- Rationale: matches how readers find a workflow; mechanically checkable.
- Alternative: one table row per workflow (harder to read, same check).

## Decision 2: features without studio UI

- Findings (read-only survey of src/gui): panels for region locks, agent overlay, arrangement templates, timeline
  comparison and all MG-497..506 alternatives panels are only exercised by their offscreen tests; named versions,
  branch creation and version diff have no menu command; focus/multi-track scope toggles and snap on/off have no
  control (Alt bypasses snap for one gesture).
- Decision: list them in one section with their tests; do not present menu paths.

## Decision 3: test names

- Only names listed by ctest; the quickstart-only names `test_candidate_annotations_sqlite` and `core.ranking` are not
  registered and are not cited.
