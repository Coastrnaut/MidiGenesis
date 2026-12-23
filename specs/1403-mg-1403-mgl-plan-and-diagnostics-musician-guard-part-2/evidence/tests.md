# MG-1403 test evidence (slot 6, branch feat/r7-g047-mgl)

Release build `agent-ninja-release`, through the test token.

- `^(mgl\..*|cli\.mgl.*|lint\..*|unit\..*mgl.*|governance\.(interface_index|r6_test_honesty|gate_core_step_dropped_list))$`:
  147 tests. Every existing test passed with the new rules, including mgl_directives_check, the lint checks, the diagnostic
  census and the corpus validate and compile tests. So the existing corpus diagnostics and goldens are unchanged.
- mgl.validate.density_drum_energy_no_effect (new): one lint.directive.no_effect warning and one mgl.compile.no_effect
  warning at the directive's path for each of 5 planted cases: theme-only track DENSITY, all-overridden track DENSITY,
  IN DENSITY on a muted section, drum IN DENSITY on a theme section, ENERGY on a silent section. In every case the notes
  equal those of the plan without the directive. Neutral ENERGY, an ENERGY on a section with a PATCH note, and a plan
  whose directives act give no warning. An IN override on an unplayed section stays the error mgl.arr.inactive_section.
- Planted fault: without the rules, the 5 planted cases give 0 warnings and the check fails.
No golden file changed.
