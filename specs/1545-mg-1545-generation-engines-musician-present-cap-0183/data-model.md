# Data Model: Engine control-response report

- `ControlSettingResult`: value, ok, error, notes, sameGridAsDefault, silentBars, restartBars, changedBars (1-based).
- `ControlResponseReport`: engine, param, defaultValue, settings, measuredEffects, undeclaredEffects.
- `ChordResponsivenessReport`: shareA, shareB, shareAUnderB, pitchesChanged.
- `CounterpointRuleReport`: hard (rule, violations) list, softViolations, soft (rule, count) list, hardOk.
