# Contract: channel in the lock check report (MG-3060)

```text
// include/midigenesis/orchestration/lock_check.h
struct SettingChange { std::string setting, before, after; };
std::vector<SettingChange> settingChanges(const Track& was, const Track& now);  // fixed order, empty when equal
```

Refusal texts (code `locks.refused` and the workspace codes unchanged):

| Case | Text |
|---|---|
| locked track, settings only | `track 'Bass' is locked (its settings would change): channel 2 to 3` |
| locked track, channel and program | `... (its settings would change): channel 2 to 3, program 33 to 34` |
| unlocked track entering locked bars | `track 'Bass' would enter bar 9 with another channel` (after any controller names: `... another sustain pedal, channel`) |
