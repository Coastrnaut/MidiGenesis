# Research: MG-604 AI-first user guide

Sources: MG-583 decisions (R4-D01 start screen with AI first and offline equally visible, R4-D03 consent before
connection, R4-D04 say what the AI does and that Claude use is billed to the person's key, R4-D05 one paste field,
R4-D09/R4-D10 local model detection on loopback only, R4-D22 announced fallback). No new source needed.

## D1 One guide, updated in place
- Decision: the quickstart becomes the AI-first guide; the AI composer guide links to it.
- Rationale: "update rather than duplicate"; a newcomer has one place to start.
- Alternatives: a new ai-first.md beside the old quickstart (two first-run guides that drift).

## D2 Command names from the live map
- Decision: every bold menu path must exist in docs/round3/ux/keyboard.md, which `test_keyboard_action_map` keeps equal to the live window.
- Rationale: "no obsolete menu names" becomes a mechanical check; a renamed command fails the guide.

## D3 Obsolete list
- Decision: retired catalogue menus (home `retire`, kind menu) plus a reasoned list (the Round 3 first step **View > Composer workbench**).
- Rationale: some obsolete paths still exist as commands, so "exists in the map" is not enough.

## D4 Screenshots
- Decision: reuse native MG-302 captures only where the screen is unchanged in purpose; others pending until MG-609.
- Rationale: never draw or fake; the owner's visual review happens in MG-609.
