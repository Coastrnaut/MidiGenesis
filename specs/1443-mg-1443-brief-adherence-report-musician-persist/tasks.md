# Tasks: The rock, lo-fi and R&B recipes are described correctly and use existing engines (MG-1443)

**Input**: [spec.md](spec.md), [plan.md](plan.md). T001 to T003 were on main before this list; T004 is new. Boxes are open for the independent
reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.
T001 and T002 ticked from C:/GIT/MidiGenesis-tmp/closeout/reads-g45-a.md, sha256 8e343eb187, and gate 43's log.

## User Story 1 - A recipe does what its description says (P1)

- [x] T001 [US1] The three recipes name existing, fitting engines: `builtinRecipes` in `src/generators/recipes.cpp`; checked and made into songs by `compose` in `tests/core_standalone/recipes_check.cpp`. Test `core.recipes`.
- [x] T002 [US1] A missing and an unfitting engine are refused with the role named: `validateRecipe` in `src/generators/recipes.cpp`; `planted` in `tests/core_standalone/recipes_check.cpp`. Test `core.recipes`.
- [x] T003 [US1] (gate 45, run 20270102T111934Z at 14781664e8: this feature's tests passed; reader: closeout/reads-g45-a.md 8e343eb187) The three descriptions name the part that differs: `src/generators/recipes.cpp`, compared with `src/generators/genre_profiles.cpp`; `tests/core_standalone/recipe_description_check.cpp`. Tests `core.recipes`, `core.recipes.differs_from_preset_stated`.
- [x] T004 [US1] The rock text no longer says that the lead enters after the intro, and the lo-fi text names the break: `src/generators/recipes.cpp`; the lead's notes in the intro in `compose`, `tests/core_standalone/recipes_check.cpp`. Test `core.recipes`, first log of a gate after gate 43.

## Dependencies

None; the four are independent.
