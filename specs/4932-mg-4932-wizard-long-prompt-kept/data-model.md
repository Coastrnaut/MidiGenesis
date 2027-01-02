# Data model: MG-4932

- **Kept draft**: the setting `quickstart/draft`, one JSON text `mg.composer.quickstart` (schema constant `kQuickStartSchema`). Unchanged.
- **Limit error**: code and message of the strict reader for one text or list over its limit. Lives only while the draft is read.
- **openedText_**: the form's own text at the end of the constructor; set only when the kept draft could not be read, cleared at
  the first write. Not stored.
