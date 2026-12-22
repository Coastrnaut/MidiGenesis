# MG-2791 results (2026-12-21, slot 8, Release Ninja build)

- `backlog.r8_518.ac01` (TestWizardDials::slidersChangeTheSong): pass. Notes rise with Complexity (10 < 50 < 90); the
  50/50 song equals the plan-only song; with genre pop, Creativity 10 and 90 each change the song and 40/60 leave it equal.
- Planted fault: `CompositionWizard::request()` without `ai::applyWizardDials`. Result: fail at
  `'nb > nm && nm > ns' returned FALSE. (notes at 90/50/10: 4093 4093 4093)`. Reverted.
- Area run (21 tests: backlog.r8_518.ac01, test_ai*, test_accessible_naming, test_focus_traversal, test_keyboard_journey,
  test_provider_entrypoints, test_composition*, core.ai_*): 100% passed.
- Goldens: none changed. Defaults (50/50) stay byte-identical.
