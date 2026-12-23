# Data Model: MG-2382

**ToolArmComparison** (Qt-free, derived, never stored): `begin`, `end` (ticks), `barText`, `addedOn`, `removedOn`,
`addedOff`, `removedOff` (counts), `identical` (bool), `differences` (up to 20 lines, then "and N more"), `stagedNothing`
(which arm, if any), `report` (text with the verdict "Tool use changed no event in bars A-B; tool activity is not counted
as an improvement." when identical).
