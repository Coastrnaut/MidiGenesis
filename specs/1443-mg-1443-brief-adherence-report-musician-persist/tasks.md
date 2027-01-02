# Tasks: The rock, lo-fi and R&B recipes are described correctly and use existing engines (MG-1443)

**Input**: [spec.md](spec.md), [plan.md](plan.md). The work was on main before this list. Boxes are open for the independent
reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.

## User Story 1 - A recipe does what its description says (P1)

- [ ] T001 [US1] The three recipes name existing, fitting engines: `builtinRecipes` in `src/generators/recipes.cpp`; checked and made into songs by `compose` in `tests/core_standalone/recipes_check.cpp`. Test `core.recipes`.
- [ ] T002 [US1] A missing and an unfitting engine are refused with the role named: `validateRecipe` in `src/generators/recipes.cpp`; `planted` in `tests/core_standalone/recipes_check.cpp`. Test `core.recipes`.
- [ ] T003 [US1] The three descriptions name the part that differs: `src/generators/recipes.cpp`, compared with `src/generators/genre_profiles.cpp`; `tests/core_standalone/recipe_description_check.cpp`. Tests `core.recipes`, `core.recipes.differs_from_preset_stated`.

## Dependencies

None; the three are independent.
