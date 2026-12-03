# Data model: Song and album guide (MG-640)

- **Catalogue** (live, per run): `commands` map tool -> sub-command path -> set of options (from usage text);
  `tools` map server -> tool name -> description; `metrics` id -> name; `presets` set of ids.
- **Mention** (parsed): kind (command, tool, metric, preset), text, line, step heading.
- **Step**: heading text, line, section (song or album), mentions verified.
- **Defect**: class (UNKNOWN-COMMAND, UNKNOWN-OPTION, UNKNOWN-TOOL, UNKNOWN-METRIC, UNKNOWN-PRESET,
  STEP-NO-COMMAND, POLICY-MISSING, QUALITY-CLAIM, PENDING-OUTSIDE, GENERATED-STALE, GENERATED-MISSING), line,
  detail.
- **Generated block**: markdown table rows `| kind | name | catalogue description |`, sorted by kind then name,
  between `<!-- mg640:generated:start -->` and `<!-- mg640:generated:end -->`.
No persistence; nothing written except the guide itself with `--write`.
