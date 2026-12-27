# Contract: section versions in the side-by-side panel

- Widgets: `sectionVersionsSection` (QComboBox, accessible name "Section"), `sectionVersionsList` (QListWidget, accessible name "Stored versions of this section").
- Row text: the version's reason, plus " (made on an older version of the song)" when `olderBase`.
- Empty: one disabled row "No stored versions for this section."
- Return or double-click on a row: candidate roll shows the version, base roll its base; Promote disabled; status "Read only. Approve this version from the proposals list."
- Writes: none (song, head, branches, stored versions unchanged).
