# Amendment 001: requirements gaps found by the make-up checklist (2026-12-13)

Found by `checklists/make-up.md` (CHK002, CHK008, CHK012, CHK013) during the Spec Kit make-up run the lead asked for on
2026-12-13 01:09. They state what the code already does (src/generators/recipes.cpp, checkRecipeDescription); the spec
text is left as gated and this amendment adds to it.

- **FR-003 (clarified)**: the copy check compares case-insensitively (both texts lower-cased), with no other
  normalization; the preset's whole description must occur as one run of characters.
- **FR-003a (new)**: a preset with an empty description is never reported as copied (an empty text is contained in
  every description).
- **Edge case (new)**: an empty recipe description names no difference and is reported with
  `recipe.description_no_difference` (field `description`).
- **Acceptance scenario 5 (new, FR-006)**: **Given** a user recipe document whose description names no difference,
  **When** it is validated with `validateRecipe`, **Then** validation reports no description finding and the recipe
  composes as before; only the catalogue check reports it.
