# Data model: Native screenshot re-capture (MG-609)

## Shot (capture.json / plan.json `shots[]`)

| Field | Type | Rule |
|---|---|---|
| file | string | safe name `<shell>-<kind>-<subject>-<theme>.png`; unique |
| shell | string | `classic`, `studio2`, `round4` (the Round 4 pass, run in Studio 2.0 windows) |
| kind | string | MG-302 kinds plus `r4-dialog`, `r4-page`, `r4-section`, `r4-panels-group`, `r4-step`, `r4-panel`, `r4-menu`, `r4-indicator` |
| subject, state, theme | string | theme in light/dark/high-contrast |
| r4_surface | string? | one of the 18 MG-608 surface ids |
| catalogue_id | string? | ia-catalogue item id |
| inventory_id | string? | Round 3 inventory id (MG-302) |
| bytes, sha256, width, height, device_pixel_ratio, label, blank, method | | MG-302 rules; absent in plan.json (planned: true) |

## Coverage row

`{id, kind, captured, files[], reason}`; `reason` non-empty iff not captured. Two lists in an MG-609 manifest:
`inventory_coverage` (Round 3 inventory docks/dialogs) and `round4_coverage` (catalogue items).

## Manifest (MG-609)

MG-302 fields plus `feature: "MG-609"`, `related: ["MG-302","MG-431","MG-608"]`, `round4_surfaces` (id -> files),
`round4_coverage`, `catalogue_summary` (menus/areas/actions with reason), `human_visual_review: "owner-pending (MG-609)"`.

## Plan (plan.json)

Same top level as capture.json with `mode: "dry-run"`, `platform: "offscreen"`, `shots[]` with `planned: true`.

## States

raw capture (outside git) -> build -> evidence folder (manifest + README + committed PNGs) -> check (CTest) ->
owner visual review (pending; never set by tooling).
