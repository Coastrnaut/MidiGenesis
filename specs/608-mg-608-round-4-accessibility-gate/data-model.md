# Data model: MG-608

- **Surface**: `id` (one of the 15 in plan.md), `root` (dialog/window or main-window subtree), `state`, `defaultFocus`
  (object or none), `dialog` (bool: reading-order rule applies).
- **Finding**: `surface`, `rule` in {`focus.initial`, `unreachable`, `trap`, `order`, `name.*` (MG-529 rules),
  `desc.missing`, `contrast`}, `path` (owner/class:objectName), `detail` (theme and ratio for contrast).
- **Surface result line** (test output): `surface <id>: controls N, reachable N, traps 0, order 0, names 0,
  descriptions D/D, contrast rows R (3 themes), findings 0`.
- **Report rows** (docs/round4/accessibility-gate.md): one per surface (id, result pass/fail, measured counts); owner
  rows `NR-R4` (Narrator journeys), `HC-R4` (high-contrast walk-through), `AX-R4` (Axe.Windows / Accessibility Insights
  scan), each `pending`.
