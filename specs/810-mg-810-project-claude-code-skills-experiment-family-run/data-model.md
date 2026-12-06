# Data model: MG-810

- **Skill**: `.claude/skills/r6-<name>/SKILL.md`; frontmatter keys exactly `name` (= folder) and `description`.
- **Family runbook**: `families/<family>.md` with lines `Entries: E01, E07, ...`, a fenced `sh` block of commands, an
  `Expected exits` list and a `Report` list.
- **Families table**: rows `| <family> | families/<family>.md | <sha256 of LF bytes> |` in r6-run-experiment/SKILL.md.
- **Command line**: a line of a fenced `sh` block; placeholders `<bin>`, `<session>`, `<entry>`, `<fresh>`, `<song>`.
- **Finding**: `<rule>: <file>: <detail>`; rules frontmatter, family_hash, family_unlisted, unknown_verb, unknown_option,
  studio_invalid, other_program, unregistered_entry, uncovered_entry, double_covered_entry, header_skills.
