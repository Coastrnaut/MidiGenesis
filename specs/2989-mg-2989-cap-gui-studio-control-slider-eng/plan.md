# Implementation Plan: MG-2989 Control sliders snap to engine steps and show the reachable range

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free helper beside the wizard dials (`ai::wizardDialSteps`) that gives the Creativity stops and names and the Complexity step and reachable range for a request's section energies. The CompositionWizard (src/gui/panels.cpp) uses it to snap both sliders on every value change, to set Complexity's limits to the range, and to show two plain-text labels. `applyWizardDials` (src/ai/ai.cpp:899) is not changed.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets (studio only)
**Primary Dependencies**: `ai::applyWizardDials` (include/midigenesis/ai/ai.h:236-239, src/ai/ai.cpp:899-912); `CompositionWizard` (src/gui/panels.h:40-75; sliders built at src/gui/panels.cpp:80-91; rows at the form near line 116; `applyPrompt` at 168-181 sets the sliders; `request()` at 188-202 builds the plan through `ai::planFromConstraints` and `ai::requestFromPlan`, then applies the dials); `gen::ComposeRequest::sections` (`FormSection.energy`, include/midigenesis/generators/generators.h:192)
**Testing**: tests/gui/test_wizard_dials.cpp (mg_studio_tests, `backlog.r8_518.ac01` at tests/qt/CMakeLists.txt:586-589) gains slots; a new Qt-free program `wizard_dial_steps_check` in tests/core_standalone registered in tests/core/CMakeLists.txt
**Constraints**: offscreen Qt; deterministic; no provider; no menu or shortcut change (keyboard.md untouched); mg_core stays Qt-free (src/ai is an mg_core module, src/CMakeLists.txt:12; the helper sits next to applyWizardDials)
**Scale/Scope**: one helper, one dialog

## Constitution Check

- Qt-free core: the helper is in the mg_core ai module beside applyWizardDials (no Qt): PASS
- Accessible keyboard equivalents and non-colour cues: arrow/Page/Home/End by stops; labels in words; accessible descriptions: PASS
- Historical fixture hashes: the 50/50 request is byte-identical; dial rule unchanged: PASS
Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/ai/ai.h            # WizardDialSteps, wizardDialSteps(), snapCreativity(), snapComplexity()
src/ai/ai.cpp                          # implementations beside applyWizardDials
src/gui/panels.h / panels.cpp          # two labels, snapping, range refresh
tests/core_standalone/wizard_dial_steps_check.cpp   # new
tests/core/CMakeLists.txt              # register program and test
tests/gui/test_wizard_dials.cpp        # new slots
tests/qt/CMakeLists.txt                # register new slots
```

**Structure Decision**: keep the rule next to the dials it describes, so one file holds the engine rule and its steps.

## Complexity Tracking

None.
