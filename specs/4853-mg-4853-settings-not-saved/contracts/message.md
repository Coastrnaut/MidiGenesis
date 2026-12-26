# Contract: the message

Shown on the Models page (`settingsNotSaved`), in the Provider studio (`studioNotSaved`) and in the status lines of AI settings, until a save works.

- "Not saved: the settings cannot be written."
- per line, when a stricter value holds: "NAME: after a restart VALUE applies again; until then NEW VALUE holds."
- per line, when the change has no effect: "NAME: not changed, VALUE applies."
- "Other changes were not kept."
- Models page, FR-009: "A key found in old settings could not be erased from them, because they cannot be written; it is still there. Free the settings for writing, then start the program again."

Codes `connect.settings_write` and `params.settings_write` carry the same text.
