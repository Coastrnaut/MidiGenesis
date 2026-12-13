# Quickstart: recipe description check

Written and compiled; runs in the owner's final test run:

```bash
ctest --preset windows-msvc-release -R "^core\.recipes\.differs_from_preset_stated$"
```

Expected `recipe_description_check: OK`. It checks: (1) 0 findings on the built-in catalogue; (2) a planted recipe whose
description is its preset's description gives `recipe.description_copies_preset`; (3) a description naming no
difference gives `recipe.description_no_difference`; (4) a recipe differing only in tempo range passes when the text
names "100-120 BPM"; (5) role names match whole words only; (6) the catalogue check names the recipe id in the field;
(7) `validateRecipe` of the planted recipes is unchanged (no new finding there).
