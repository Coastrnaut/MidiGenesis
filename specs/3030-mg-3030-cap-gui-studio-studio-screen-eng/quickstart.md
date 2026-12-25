# Quickstart: MG-3030

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(governance\.panels_docked.*|backlog\.cap_3030\..*|governance\.ia_catalogue.*|docs\.panel_reference.*|ux\.capability_map.*|core\.shell_layout|core\.shell_levels|gui\.menu_letters_free)$" -j 8
```
Expected: all pass; the check prints 0 findings.

Results (2026-12-24): gate 3 run 20261224T145510Z (.autonomy/evidence/MG-1807/20261224T145510Z/test-product.log), every registered test of the regex above Passed: governance.panels_docked #2659, governance.panels_docked_selftest #2660, backlog.cap_3030.ac01_two_panels_docked #2016, governance.ia_catalogue #2674 (and _negative), docs.panel_reference #2765 (and _negative), ux.capability_map #2672 (and _negative), core.shell_layout #4750, core.shell_levels #4934, gui.menu_letters_free #1941.
