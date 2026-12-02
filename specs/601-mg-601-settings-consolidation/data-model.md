# Data model: MG-601 Settings consolidation

Static Qt-free tables in `mg::shell::settings`; nothing is persisted by this feature.

| Entity | Fields | Rules |
|---|---|---|
| Section | id, label, purpose | ids ai, audio_midi, appearance, keyboard, advanced, in this order; none empty |
| Entry | id, section, label, description, keywords, kind, target, items | unique id; description at most 200 characters; Toggle/Command: exactly one target command; Choice: at least two; Page: a page id |
| Catalogue item link | entry.items | each catalogue Settings item in exactly one entry, in its catalogue section; no item homed elsewhere |

EntryKind: Page (embedded page from a factory), Toggle (check box bound to a checkable command), Choice (radio buttons,
one per command of an exclusive group), Command (button running a command that opens its dialog).
