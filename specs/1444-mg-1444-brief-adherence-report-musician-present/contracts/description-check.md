# Contract: recipe description check

- `recipePresetDifferences(recipe, preset)` → differences in this order: recipe roles in recipe order (added or
  changed), then preset roles the recipe drops (preset order), then the tempo range.
- `checkRecipeDescription(recipe)` → findings, at most one of each code, copies first:
  - `recipe.description_copies_preset` when the description contains the preset description;
  - `recipe.description_no_difference` when no difference token occurs in the description, or there is no difference.
  - Unknown preset: no finding (validation reports it).
- `checkRecipeCatalogDescriptions(catalog)` → the findings of every recipe in catalogue order, field
  `recipes[<id>].description`.
- Messages are plain English and name the preset id.
