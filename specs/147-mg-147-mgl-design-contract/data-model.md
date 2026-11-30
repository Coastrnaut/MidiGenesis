# Data model: MG-147 (namespace `mg::mgl`)

| Entity | Fields | Rules |
|---|---|---|
| `Duration` | `num`, `den` (int64, reduced), `dots` (0..2), `tupletActual`, `tupletNormal` (0 = none) | `value()` → `mg::Rational` whole-note fraction; `parse`/`toString` per contract §2 |
| `BeatPosition` | `bar` (int, 1-based; 0 = pickup bar), `beat` (`mg::Rational`, 1-based) | |
| `KeySpec` | `tonic` (string), `mode` (string) | maps to `mg::KeySignature` in MG-150 |
| `TempoStmt` | `bpm` (double), `at` (optional `BeatPosition`), `loc` | |
| `MeterStmt` | `numerator`, `denominator`, `bar` (optional int), `loc` | |
| `SectionStmt` | `name`, `bars`, `type?`, `energy?`, `tension?`, `harmony?`, `loc` | |
| `HarmonyBar` | `chords` (vector<string>) **or** `group` (vector<HarmonyBar>) + `repeat` | recursive; `isGroup()` |
| `HarmonyStmt` | `name`, `bars`, `loc` | |
| `MotifItem` | string pitch or `"r"` | |
| `ThemeStmt` | `name`, `from?`, `motif`, `rhythm` (vector<Duration>), `development?`, `loc` | |
| `FollowSpec` | `kind` (`Harmony`/`Track`), `target` | |
| `TrackStmt` | `name`, `engine?`, `role?`, `follow?`, `registerLow/High?`, `theme?`, `variation?`, `params` (map<string,double>), `sections`, `channel?`, `program?`, `loc` | |
| `Document` | `version`, `title?`, `ppq?`, `pickup?`, `key?`, `tempos`, `meters`, `sections`, `harmonies`, `themes`, `tracks`, `loc` | no note/controller collections |
| `Diagnostic` | `severity`, `code`, `message`, `path`, `location`, `hint` | |
| `SourceLocation` | `line`, `column` (1-based, 0 unknown), `offset` (bytes) | not serialized |

Relationships: sections → harmony (by name); themes → theme (`from`); tracks → theme, harmony/track
(`follow`), sections (by name). Resolution is MG-150. Optional values use `std::optional`;
sequence order is preserved and significant.
