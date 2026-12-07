# Research: MG-895

- Decision: move the legacy profile choice (src/cli/main.cpp, MG-634) into analysis::chooseCompositeProfile and call it from both commands. Rationale: "no second implementation"; the legacy JSON is built unchanged around it. Alternative: duplicate the rule in the studio command (rejected: drift risk, explicitly excluded by the amendment).
- Decision: opt-in flag. Rationale: byte-identical output without it (MG-769 frozen build, pinned experiment outputs). Alternative: always on (rejected).
- Decision: unknown profile refused (exit 2) on the studio route. Rationale: studio family exit-code table refuses invalid options; legacy behaviour (compositeError, exit 0) kept for legacy.
- Decision: scores computed from analysis::computeMetrics (the 39 baseline metrics), as legacy, not from the registry report. Rationale: equality with legacy.
- MG-891 overlap: it changes the same command on another branch; whichever merges second rebases catalog/parity rows (amendment note).
