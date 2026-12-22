# MG-2208 results (2026-12-21, slot 8, Release Ninja build)

- `backlog.cap_0567.ac01_generate_with_chosen_section_context` (section_context_check): pass. One bar before bars 9-11
  is [13440,15360), empty, unavailable; with section 1 the window is [0,7680), available, last own note the hook's last
  note; motif placed: one bar 0 (empty_window), section 1 4; the songs differ. Section 3 after bars 5-6 is the context
  after. Refusals (no context arm, 0, 4, -1, overlap "context section 3 (C, bars 9-12) overlaps the regenerated bars 9-11")
  leave the tracks unchanged. Without windows the four-argument form equals the three-argument form.
- Planted fault: buildRegionContext ignores the chosen window. Result: `section [13440,15360) available 0` and
  `CHECK failed: chosen.before.available && chosen.before.windowBegin == 0 ...`. Reverted.
- Area run (20 tests: regeneration, region context, motif continuity, fair A/B, variants, the MG-2012/2791 checks,
  governance.interface_index, governance.r6_test_honesty): pass.
- Goldens: none changed. Without a section the code path is the old one (default windows).
- Open point (proposed split): studio, CLI and MCP routes to choose the section; the context arm has no studio control
  yet. src/generators is slot 4's area (additive change: one RegenSpec field, report fields, one overload).
