# Research: MG-2560

## R1 Drawn colours
Decision: the effective palette after `ensurePolished()` (style sheets applied), with `foregroundRole()` against `backgroundRole()`. The background comes from the nearest ancestor with `autoFillBackground()` or a style-sheet background; if there is none, the window colour is used. Semi-transparent foregrounds are blended with `roll::blendOver` before `roll::contrastRatio` is applied, as `contrastAudit` does (theme_palette.cpp:109).
Rationale: this matches how Qt paints labels, buttons and item views. Alternative considered: grabbing the widget image and sampling its pixels. Rejected because anti-aliasing makes it fragile.

## R2 Which widgets
Decision: the visible widgets on the Edit page that show text: QLabel, QAbstractButton, QTabBar tabs, QHeaderView sections, QLineEdit, QComboBox, and item views (one sample per view: its palette Text on Base). Canvases (the piano roll) are covered by the MG-533 canvas rows and listed as such. Disabled widgets are exempt.

## R3 Surface list
Decision: the review document gets a `## Surfaces` table with the columns "catalogue id" and "scripts (NRn, HCn, AXn) or `out of scope: <reason>`". Top-level means the kinds page, dock, panel and dialog. One script may cover several surfaces. The repo check reads the catalogue, as the other ux checks already do, and compares the two. MG-540's document has no surface list; the surfaces it already covers are listed with their existing NR1..NR5 and HC1..HC3 scripts.

## R4 Axe.Windows
Decision: AX scripts tell the owner to run the Axe.Windows scanner they installed on the named surfaces and to record the result. The check only requires the script structure, and AX scripts contain no download URL. No test runs the scanner.
