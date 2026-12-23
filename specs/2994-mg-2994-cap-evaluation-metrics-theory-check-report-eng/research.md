# Research: MG-2994

- R1 Opt-in flag. Decision: `--report` like MG-2700 `--details`. Rationale: proven byte-identity pattern and test shape.
- R2 Convention text. Decision: fixed table from the frozen definitions section headings (theory-definitions.md sections 3-11; v2 file for V11). Rationale: the files are frozen (hash in checkers.h); a table is reviewable and testable. Alternative: parse the markdown at run time (rejected: reads docs at run time).
- R3 Spelling. Decision: local sharp spelling in check_report.cpp. Rationale: `pitchName` lives in the piano roll module; a three-line local table avoids a cross-module dependency.
- R4 Six identical ACs. Decision: one positive and one planted test; the tasks list all six CX ids against them.
- R5 CHART: none; the theory check is a separate report and no metric value changes.
