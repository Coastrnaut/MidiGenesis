# Contract: mgl::sectionActivity (MG-1967)

`ActivityReport sectionActivity(const Document& doc, std::uint64_t seed = 1)`: ok false with the diagnostics when the plan
does not build a timeline, an arrangement or a song. Cells for every TRACK x SECTION position.

Text form: `section activity (seed N): C cells, V violations`, then one line per violation:
`TRACK in SECTION#k: CODE (planned P[ reason R][ density D], notes N[, unthinned U])`; or `no violations`.

JSON form: `{"schema": "mg.mgl.section_activity/1", "seed", "ok", "cells": [{"track", "section", "section_index",
"planned", "reason", "density", "engine", "notes", "onsets", "carried", "unthinned_notes"?, "violation"}],
"violations": count}`.

Violation rules: FR-004 of the spec. No CLI or MCP surface in this id.
