# Contract: mg_repo_check panels-docked

Usage: `mg_repo_check panels-docked [--root DIR] [--self-test]`
- Clean: exit 0, prints `panels docked: <n> panels, <m> headers, 0 findings`.
- Findings: exit 1, one line per finding (data-model.md), then the summary with the count.
- `--self-test`: builds planted trees in a private temporary folder (removed afterwards): (1) a header with "Not docked yet."; (2) a `class GhostPanel : public QWidget` built nowhere; (3) a panel built only from tests/ (still unbuilt); (4) a forward declaration `class GhostPanel;` only (not a panel definition, no finding); (5) a clean tree, with panels built by `new`, by `make_unique` and as a local object `LocalPanel window(nullptr);` in another studio file, and "docked" in another sense in a comment; (6) a pointer declaration or a return type of the panel is not a build. Prints `panels-docked self-test: OK (6 cases)`.

CTest: `governance.panels_docked` (PASS_REGULAR_EXPRESSION "panels docked: [0-9]+ panels, [0-9]+ headers, 0 findings"), `governance.panels_docked_selftest` ("panels-docked self-test: OK").

# Contract: the two docks
- `dockBoundaryCadences` "Boundary cadences": Arrange page, professional level, tabbed with dockHarmonyLane; barRequested -> go to that bar; empty: "No sections yet" kind NoNotes.
- `dockPunchJoins` "Punch joins": Edit page, professional level, tabbed with dockSectionEdit; follows the shared selection; empty with no range: "Select a range on one track to see its joins."
