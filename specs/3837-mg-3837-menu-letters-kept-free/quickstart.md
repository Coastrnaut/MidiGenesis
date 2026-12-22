# Quickstart: MG-3837

1. Build `mg_studio_tests`.
2. `ctest -R "^gui\.menu_letters_free$"` passes.
3. Planted faults: switch the rule off for one field with the letter of View, and take the field from the label Harmony. The test fails
   each time and names the control.
4. By hand: open a song, go to the Edit page, open the section panel, press Alt+H: the Help menu opens.
