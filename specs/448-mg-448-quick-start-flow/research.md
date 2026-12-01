# Research: MG-448 Quick-start flow

- **Decision**: A short linear wizard (brief, provider, location, review) with Back/Next/Cancel and one final commit
  action. **Rationale**: S607 and S674 (wizards suit infrequent multi-step tasks; keep steps few, allow going back,
  summarise before the commit point). **Alternatives**: one long form (harder to scan), creating on the first page
  (cancel would leave folders behind).
- **Decision**: Folder names follow Windows naming rules: replace `<>:"/\|?*` and control characters, no trailing space
  or period, no reserved device names; refuse paths over 240 bytes. **Rationale**: S801. **Alternatives**: let the file
  system fail (unclear errors after the musician pressed Create).
- **Decision**: Warn for UNC network shares and synchronised folders. **Rationale**: S368 (network file systems and
  copying a live database risk corruption) and autocreator.md section 5 ("warn about network shares/sync folders for
  live WAL DB"). **Alternatives**: refuse (too strict; some shares work), silent (risk hidden).
- **Decision**: Offline is the default provider and choosing a remote profile sends nothing. **Rationale**: constitution
  (offline default, no silent remote fallback) and MG-483 references. **Alternatives**: last-used provider default
  (could surprise the musician with a billable provider).
- **Decision**: Pre-creation draft in per-user settings. **Rationale**: "cancel preserves draft" without creating files
  in the chosen location; same store as provider profiles. **Alternatives**: temporary workspace in a cache folder
  (creates files the musician did not ask for).
