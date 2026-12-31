# Contract: restored texts

`storedDrafts(branch)`, in addition to MG-4387's contract

| Case | Result |
|---|---|
| the newest record holds no typed text, an older one does | the older one, with `underStartMark` |
| no record holds typed text | the newest set (with the window's view, if there is one) |
| an emptied text | is the answer; nothing older is looked at |
| a text that can't be read lies between the start mark and the answer | listed as unreadable, as in MG-4387 |
| more than 512 different sets without typed text | the newest set |

`restoredTexts(branch)`

| Case | Result |
|---|---|
| no song text, or one that doesn't parse | `planApplied` is false |
| the plan of the head, or of a version back to the first record of the text, is the same plan | `planApplied` is true |
| the same plan only before the text's first record | false |
| the text marks the song private and the song has no private part | false |
| more than 4096 versions | false |
| `underStartMark` | the texts with content, and their time |
| the song file can't be read | that error; the song or branch isn't opened, as for the drafts themselves |

Words of the window

- Under the editor, in place of " Editor text: draft (not compiled).": " Editor text: already compiled into a version of this song."
- Status line and notice: "An earlier opening of this song did not show what had been typed on branch {main}. It is back, as it was saved on {time}: {song text, brief, provider, composer session}."
