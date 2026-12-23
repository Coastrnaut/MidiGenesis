# Data model: MG-4175

- **DamagedPreference**: `id` (event id), `reason` (one of: "not readable data", "not a choice record", "format <label> is
  not readable by this build", "unknown choice value '<v>'"; at most 64 bytes of a stored value are quoted).
- **PreferenceReset**: `retired` (readable choices), `retiredDamaged` (damaged entries), both from the window it closed.
- **Reset payload** `mg.candidate.preference.reset/1`: `retired`, `actor`, and `retired_damaged` only when above 0.
- **PreferenceSummary**: `damaged` (window entries left out); text unchanged when empty.
