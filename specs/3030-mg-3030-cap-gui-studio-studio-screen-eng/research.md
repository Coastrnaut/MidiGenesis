# Research: MG-3030

## R1 Survey (2026-12-22)
36 src/gui headers carry "Not docked yet". Built elsewhere: role_views_host.cpp (agent filters, findings, handoff, progress map, queue controls, result summary, reviewer dashboard, role catalog, role config, role task cards, stage history, task conflict), compare_dock.cpp (candidate annotation, browser, diff, compare metrics, preference feedback, side by side), studio_shell.cpp (approval inbox, brief, candidate flow, energy curve, harmony lane, inline correction, plan card, plan editor, prompt history, proposal detail, region instruction, region lock, task event strip, template, track manager), quick_start_wizard.cpp (brief). Built nowhere: BoundaryCadencePanel, PunchJoinPanel.

## R2 Dock pattern
Decision: follow MG-1414 (dockAlbum): shellDock + layout list row + professional list + catalogue item + panel help row + ia-catalogue entry; then regenerate the two generated pages with their own generators (the ia-catalogue and panel-reference checks fail until they match).

## R3 Punch joins scope
Decision: on the shared selection's change (the signal the Section inspector already follows), call setScope(active track, selection begin, selection end); with no range, the panel shows the empty reason. Ids `dockBoundaryCadences`, `dockPunchJoins`.

## R4 Check matching
Decision: plain text scanning, no regex (house rule: no regex knowledge needed): for each header, lowercase its comment lines and search "not docked yet"; for each `class X` with X ending in "Panel" followed by " :" (a definition, not a forward declaration `class X;`), search the other src/gui .cpp files for "new X(", "make_unique<X>", "make_shared<X>".

## R5 Local objects (implementation, 2026-12-22)
A plain-text prediction of the check on the tree after the docks found one more panel built only as a local object: `mg::gui::ExperimentMonitorPanel monitor(source);` in src/gui/main.cpp (the experiment monitor window). It is reachable, so a local object at the start of a statement counts as built (FR-005 and Clarifications amended); a pointer or return type does not (self-test case 6).
