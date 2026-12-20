# Implementation Plan: Studio words with glossary tooltips (MG-1707)

**Branch**: `feat/g-studio-window-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free list of studio words (`shell::studioGlossary()`, term and one-sentence definition) feeds two places: the
tooltips of the studio's main labels (page tabs, top tabs, Professional button), which begin with the definition and keep
their shortcut hint, and a "Studio words" section of the user guide docs/guides/quickstart.md that lists each word as
`- **<word>**: <definition>`. One offscreen test reads both and compares them with the list.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets (studio shell); mg_core (glossary) | **Testing**: `mg_studio_tests
test_glossary_tooltips tooltipsMatchGlossary` registered as `backlog.cap_0253.ac01_tooltips_match_glossary`; the test
file gets `MG_DOCS_DIR` (the source docs folder) as a compile definition to read the guide
**Constraints**: glossary in src/shell (no Qt); guide stays valid for `mg_repo_check user_guides` (round3-guides) and
`docs.jargon_check`; existing tooltip hint tests (`Ctrl+N`, `Ctrl+Tab`) still pass

## Constitution Check

- Qt-free core: glossary is std::string_view data in mg_core. PASS
- Docs limit (40 tracked docs files): a section in an existing guide, no new file. PASS
- Plain English: one-sentence definitions, no jargon. PASS
- No new control: tooltips only; no capability-map or inventory row. PASS

## Project Structure

```text
include/midigenesis/shell/studio_glossary.h   # StudioWord, studioGlossary(), glossaryDefinition(), glossaryTooltip()
src/shell/studio_glossary.cpp
src/gui/studio_shell.cpp                      # tooltips of workspaceTabs, the top tabs, levelToggle
docs/guides/quickstart.md                     # ## Studio words
tests/gui/test_glossary_tooltips.cpp          # new offscreen test
tests/qt/CMakeLists.txt                       # MG_DOCS_DIR for that file; registration
```

See [research.md](research.md), [data-model.md](data-model.md), [contracts/studio-words.md](contracts/studio-words.md),
[quickstart.md](quickstart.md). Post-design constitution check: PASS.
