# Contract: `studio theory check --report`

`result.report`:

    {"schema": "mg.theory.check_report/1",
     "entries": [{"rule_id": "vl.parallel_fifths", "family": "definitions",
                  "convention": {"document": "theory-definitions.md", "version": 1, "section": 3, "title": "parallel fifths"},
                  "scope": "sourced", "definitions_version": 1, "definitions_sha256": "c89e75d8...", "severity": "warning",
                  "located_notes": [{"voice": "S", "track": 0, "pitch": 67, "pitch_name": "G4", "tick": 3840, "bar": 3, "beat": 1.0, "role": "from"}, ...]}],
     "rules": [{"rule_id": "vl.unresolved_seventh", "outcome": "not_applicable", "not_applicable": [{"reason": "no_chord_map", "cause": ""}]}],
     "refusals": []}

A cadence entry also has `"kind": "PAC"` and `"reading": "realised_notes"` (or `"chord_map"`); a not-applicable reason of `cad.type` that comes from one reading has `reading`.

Without `--report` there is no `report` field and every other field is unchanged. Exit codes as `theory check`.
