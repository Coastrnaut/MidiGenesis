# Data model: MG-4177

## RoleReading (midi)

| Value | Name | Meaning |
|-------|------|---------|
| `ProgramV1` | `program_v1` | today: song mark, else channel and program (`inferRole`). Default. |
| `NamesV2` | `names_v2` | song mark, else the role the file track name says (drums or percussion on channel 10 and only there), else `inferRole` |

## ImportOptions / OpenOptions

- `roleReading`: `RoleReading`, default `ProgramV1`. `OpenOptions.roleReading` is passed to `ImportOptions.roleReading`.

## ImportReport

- `namedRoles`: list of song track ids (in the order the tracks are created) whose role came from the name. Always empty
  under `ProgramV1`. Not written anywhere; read by the studio window and, later, MG-3974.
- `drumNamesOffChannel10`: list of song track ids (same order) whose name says drums or percussion while they play on
  another channel than 10. Always empty under `ProgramV1`. Not written anywhere; read by the studio window and by the
  bass-by-register step.

## Name rule

`roleNamedByTrackName(name)`: trim spaces (U+0020) and tabs at both ends; lower-case the letters A to Z (no other character is changed); if the result is a role
name, that role; else if it is a role name followed by exactly one of ` `, `_`, `-` and then 1 to 3 ASCII digits and
nothing else, that role; else none.

## Channel 10 rule

On channel 10 (index 9) a named role is used only when it is drums or percussion; drums and percussion are used only on
channel 10.
