# Data model: MG-5234

## Own profile

| Place | Path below the folder |
|---|---|
| Settings | `MidiGenesis/MidiGenesis Studio.ini` |
| Recent songs | `MidiGenesis/MidiGenesis Studio.recent.ini` |
| Consent record, name list | `MidiGenesis/` with their present file names |
| App data (both kinds) | `data/` |
| Suggested folder for new songs, exports and recovery copies | `songs/` |
| Keys | none; in memory |

Made at the start when missing. Kept after the studio closes; the studio deletes nothing in it.

## States

| Start | Result |
|---|---|
| no switch | no profile; the person's places as before |
| switch with a usable folder | profile in use until the program ends; it can't be changed or left |
| anything else | refused: exit code 2, no window, no profile, the person's places not used |

## Refusals

| Code | When |
|---|---|
| `profile.arguments` | no folder, empty folder, given twice, misspelt |
| `profile.folder` | a file, can't be made, can't be written |
| `profile.persons_place` | one of the profile's places is, holds or lies in one of the person's places (links resolved; on Windows and macOS without regard to upper and lower case) |
