# Data model: MG-4265

No stored data changes. In memory (existing fields of `EditAutosave`):

- **Unsaved edits** (`pending_`): finished edits, oldest first, each with a name and the whole song.
- **Edits of the running save** (`inFlight_`).
- **Timer on** (`armed_`).
- **Base version**: the version the window last read (`DocumentBridge::head`).

## What the answer of a running save does

"Not kept as a step" means: what is left of it is in the next edit, whose name then says both.

A = edits of the running save, N = newer edits. "Before an action" means the MG-4132 rule is on.

| Answer | A | N | Timer | Base version | Save status |
|---|---|---|---|---|---|
| stored | saved | unsaved | on when N isn't empty | new version | saved, or unsaved when N isn't empty |
| nothing to save | dropped (nothing in it) | unsaved | on when N isn't empty | unchanged | unsaved when N isn't empty |
| refused by the edit itself, N empty | taken back | - | off | unchanged | as today |
| refused by the edit itself, N not empty | not kept as a step | unsaved | on | unchanged | unsaved |
| changed elsewhere, N empty | taken back | - | off | read again | as today |
| changed elsewhere, N not empty | not kept as a step | held | off | **unchanged** | failed, with the reason |
| changed elsewhere, A arrived, nothing after it | saved | unsaved | on when N isn't empty | the arrived version | saved, or unsaved when N isn't empty |
| changed elsewhere, A arrived, something after it, N empty | saved | - | off | read again | saved |
| changed elsewhere, A arrived, something after it, N not empty | saved | held | off | **unchanged** | failed, with the reason |
| changed elsewhere, only the first edits of A arrived, nothing after them | those saved, the rest unsaved | unsaved | on | the arrived version | unsaved |
| refused, before an action | unsaved | unsaved | off | unchanged | failed, with the reason |
| failed | unsaved | unsaved | off | unchanged | failed, with the reason |

"Before an action" also holds for edits that were kept before (`kept_`, MG-4132), and held edits count as kept. When a kept save
turns out to have arrived, the edits that are left stay kept. A failed
status stays until the edits are stored or gone (MG-4132).
