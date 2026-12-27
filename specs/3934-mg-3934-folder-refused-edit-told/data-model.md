# Data model: MG-3934

Nothing is stored in a new form.

- **FlushResult.takenBack**: the names of the edits that a refusal took back, oldest first: those in the store in progress,
  then those that waited. Empty for every other outcome.

Waiting edits when the answer of a store comes in:

| Answer | Edits in the store | Newer edits | Status | Notice |
|---|---|---|---|---|
| stored | versions in the folder | wait, delay armed | unsaved or saved | none |
| nothing to change | gone, they had no effect | **wait, delay armed** (new) | unsaved or saved | none |
| refused | taken back | taken back | as before the edits | **one, names all** (new) |
| storage failed | wait | wait | failed | none (the badge and its own notice) |
