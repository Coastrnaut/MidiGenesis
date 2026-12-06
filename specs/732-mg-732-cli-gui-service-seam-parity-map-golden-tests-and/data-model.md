# Data model: MG-732
- Map (`mg.cli_parity.map/1`): `exemption_classes` {class: reason}, `commands` {name: entry}, `ia` {id: entry}.
- Command entry: kind seam|cli_only|divergent; `seam` (text, seam only); `cli` [{file, calls[]}] (first hop = handler); `gui` [{file, calls[]}] (seam, divergent); `golden` bool (seam); `reason` (divergent, required).
- IA entry: kind seam|divergent|exempt; `command` (seam, divergent); `gui` [{file, calls[]}] (divergent, required); `class` (exempt, one of the classes); `reason` (divergent, required).
- Report: counts per kind for commands and IA items, divergent pairs with reasons, seam commands with their entry points.
