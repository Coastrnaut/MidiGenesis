# Research: MG-605 Panel reference

No external research is needed; decisions rest on MG-583 (R4-D19: every panel's help button opens its Panel reference
entry) and MG-584 (the catalogue is the single source).

## D1 Single source and freshness
- Decision: render only from `ia-catalogue.json`; the check re-renders and compares bytes, plus structural checks that name the defect.
- Rationale: same pattern as `ia_catalogue_check.py --write-md`; the two can never drift.
- Alternatives: hand-written reference with a link checker (drifts); rendering at build time only (not readable on GitHub).

## D2 Scope of "panel and page"
- Decision: kinds page, area, dock, tab, panel and dialog.
- Rationale: places a person looks for; menus and commands are documented by the command palette (MG-598).
- Alternatives: panel kinds only (misses the pages and the Settings window); everything (duplicates the catalogue).

## D3 Anchor rule
- Decision: `ref-` + the id lower-cased, each run of characters outside a-z and 0-9 replaced by one `-`, trimmed; an explicit `<a id>` line before the heading.
- Rationale: explicit anchors survive heading changes, work on GitHub and in a Markdown viewer, and MG-599 can derive them from the id alone.
- Alternatives: GitHub heading slugs (change with names; duplicate names collide).

## D4 Grouping
- Decision: entries grouped by home section: Start, Create, Edit, Arrange, Review, Header, Panels tab only, Settings window, Command palette only, Retired; catalogue order within a section.
- Rationale: mirrors where a person finds the item on the Studio tab; the Panels tab grouping is the overview table.

## D5 Self-test
- Decision: `unittest` copies the catalogue and the reference into a temporary root and seeds one defect per class.
- Rationale: matches `tests/scripts/test_ia_catalogue_check.py`.
