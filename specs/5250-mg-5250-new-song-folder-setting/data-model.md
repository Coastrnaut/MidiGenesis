# Data model: A setting says where new songs are saved

| Value (this user's settings) | Meaning | Rules |
|---|---|---|
| `songs/newSongFolder` | the folder for new songs | a full path; no value or an empty one: the default; not a full path: the default, and the setting's page says so |
| `quickstart/filledFolder` | the folder that the page New song had only filled in when its draft was kept | written and removed together with `quickstart/draft`; no value (an older draft): the default folder counts as filled in |

The folder in use has three facts: its path, whether the person set it, and a stored value that can't be used.

The suggested folder isn't stored until the person presses its button. It is made from the person's user folder; with a profile of its own there is none (FR-013).

Checks before a folder is stored: a full path; a folder, not a file; not a song's folder (no song database in it); it or a folder above it exists.

Nothing is written into a song, a request or an AI record.
