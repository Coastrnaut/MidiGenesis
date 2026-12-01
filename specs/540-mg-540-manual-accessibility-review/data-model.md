# Data model: MG-540

- **Script**: `NR1..NR5`, `HC1..HC3`; fields Preconditions, Steps (numbered), Expected, MG-315, Features, Evidence class
  (owner-walkthrough), Status (`pending` | `performed (see records/<file>)` | `not performed (reason)`).
- **Expected announcement row**: object name, shell (`studio2` | `both`), role (QAccessible role key, e.g.
  `EditableText`, `Button`, `PageTabList`), accessible name, script ids.
- **Record** (`records/<ScriptID>-YYYY-MM-DD.md`): MG-315 fields plus Script, Windows build, Narrator version.
  Performed requires Performer role `owner` or `P<n>` with Consent record `C<n>`, Date `YYYY-MM-DD`, Source revision
  `[0-9a-f]{7,40}`.
- **Limitation row**: id `L<n>`, category (`automated-finding` | `platform` | `design`), text, owner feature.
