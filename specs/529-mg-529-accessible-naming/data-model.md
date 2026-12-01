# Data model: MG-529

- **NamingDefect**:
  - `rule`: one of the rule ids in plan.md
  - `path`: the owner dock or dialog objectName and the widget class plus objectName or text
  - `name`: the current spoken name
  - `detail`
- **Track description** (Qt-free), built from these parts:
  - `number`: the stable ID label
  - `name`
  - `colour words`: hue family plus light or dark
  - `pattern`: solid, diagonal, dots or cross-hatch
  - `role`
  - `states`: muted, soloed or locked; omitted when off

  Format: "Track 3, Bass, colour light purple, diagonal pattern, role bass, muted, locked".
- **Exclusion**: rule, path fragment, owner feature and reason. Every exclusion must match at least one defect, otherwise the test fails because the exclusion is stale.
- Nothing is persisted. Theme changes recompute the track descriptions.
