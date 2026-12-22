# Data Model: MG-2994 (`mg.theory.check_report/1`)

- **entries[]**: rule_id; family (definitions | metric | cadence); convention {document, version, section, title}; scope (sourced | convention | metric | classification); definitions_version (int; metric: formula version); definitions_sha256 (string or null for metric); severity (as given); located_notes[] (non-empty).
- **located note**: voice, track (int or null), pitch (int or null), pitch_name (string or "pitch not recorded"), tick, bar, beat, role (from | to | at).
- **rules[]**: rule_id; outcome (findings | classified | clean | not_applicable | refused; the check's own rule_outcomes value); not_applicable[] {reason, cause, bar, beat} (tick-level entries carry bar and beat; rule-level entries none).
- **refusals[]**: family, code, message (a family refused by its checker).
