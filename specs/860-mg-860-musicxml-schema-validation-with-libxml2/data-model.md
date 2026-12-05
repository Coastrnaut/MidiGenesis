# Data model (MG-860)

- **Verdict line**: `VALID <file>` | `INVALID <file> line <N>: <message>[ (+K more)]`. `<message>` for a schema error starts with `Element '<name>':`.
- **Aggregate exit code**: 0 all valid; 1 any invalid/unreadable or schema unusable; 2 usage.
- **Skip reason**: one line, computed at configure time (global property `MG_MUSICXML_XSD_SKIP_REASON`), passed as `-DSKIP_REASON`; printed as `<test>: SKIPPED: <reason>`; driver exit 77.
- **Fixtures**: `valid/minimal.musicxml` (exit 0); `invalid/unknown_element.musicxml` (planted; exit 1, names `not-a-musicxml-element`); `invalid/wrong_root.musicxml`, `invalid/malformed.musicxml`, `invalid/remote_entity.musicxml` (exit 1).
- **Parity row**: file, old MSXML verdict+exit, old .NET verdict+exit, new verdict+exit or `skip`, xmllint verdict (informational).
