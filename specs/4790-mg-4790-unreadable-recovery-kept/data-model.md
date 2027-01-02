# Data Model: MG-4790

> Written for the first design. MG-4496 and MG-4877 on main deliver it in another form: see "State on main" in [spec.md](spec.md). Only the test
> `unreadableFileSurvivesSaveAndClose` in tests/gui/test_recovery_journal_kept.cpp comes from this feature.

**UnreadableJournal** (core, from MG-4877): `path` where the file was found, `why` the reader's error, and new `kept`, its name after the
renaming; empty while it has its old name.

| What the reader says | Reason for the person | Renamed |
|---|---|---|
| `schema.unknown_version` | a newer version of MidiGenesis wrote it | yes |
| `io.too_large`, `json.too_large`, `json.too_many` | it is larger than this version can read | yes |
| any other `io.*` | it can't be opened now | no |
| anything else (`journal.empty`, `json.*`, `schema.*`) | it is damaged | yes |

States of such a file: found → held and read again → renamed. From "held" it goes back to its old state when it can be read, is empty,
is gone, or can't be renamed. A renamed file is never looked at again, unless the person gives it its old name.
