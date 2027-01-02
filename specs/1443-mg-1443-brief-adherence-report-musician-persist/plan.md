# Implementation Plan: The rock, lo-fi and R&B recipes are described correctly and use existing engines (MG-1443)

**Branch**: `feat/done-main-2-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

Two sentences change: the rock text no longer says that the lead enters after the intro (it plays there), and the lo-fi text
says that the melody also plays in the break. One check is added. The rest was on main before; this plan names the lines and tests that prove the three recipes and their descriptions.

## Technical Context

Qt-free C++ core, offline. No new file, option, stored data or contract, so there is no research.md, data-model.md or
contracts folder. No risk area.

## Constitution Check

V (honest verification): only tests that ran are named, with what they do not cover. All other principles: untouched. Pass.

## What proves each requirement

Code: `builtinRecipes` in `src/generators/recipes.cpp` holds the recipes and descriptions, `validateRecipe` in the same file
checks them. The presets to compare with are in `src/generators/genre_profiles.cpp`.

| Requirement | Test | Where |
|---|---|---|
| FR-001 | `core.recipes` | `compose` in `tests/core_standalone/recipes_check.cpp`: no finding for any built-in recipe; songs for seeds 1, 7 and 42, each part with the recipe's role and engine and with notes |
| FR-002 | `core.recipes` | `planted` in the same file: "unknown strategy" and "role pairing", each with its code and the role's field |
| FR-003 | `core.recipes` | `compose`: none of the three texts says "preset's engines", each says "to pass the role pairing check", and the lo-fi text has no "laid-back bass" |
| FR-003 | `core.recipes` | `compose`: the rock lead has a note in bars 1 to 4 in all three songs, and the text has no "after the intro" |
| FR-003 | `core.recipes.differs_from_preset_stated` | `tests/core_standalone/recipe_description_check.cpp`: every description names a difference from its preset; a copied preset text is found |

The part that differs, for the reader to compare: rock plays the guitar with `ii_guitar_voicing` (preset `comp_ostinato`),
lo-fi the bass with `bass_root_fifth` (preset `gv_laid_back_bass`), R&B the strings in the pad role (preset: strings role).

Not covered: no test compares whole sentences with the recipe. All three recipes also have a narrower tempo range and a
shorter form than their preset; the descriptions call the sketches short but do not name the tempo range.

The changed texts and the new check need a later gate. Before them, gate 43 (run 20270102T033636Z at e684946632, `.autonomy/evidence/MG-1807/20270102T033636Z/test-product.log`): both passed,
tests 1261 and 1262.

## Project Structure

`specs/1443-mg-1443-brief-adherence-report-musician-persist/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/.
Changed: `src/generators/recipes.cpp` (two descriptions), `tests/core_standalone/recipes_check.cpp`.
