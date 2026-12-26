# Data model: MG-4843

## Place of a Compose (`ComposePlace`, in memory)

| Field | Meaning |
|---|---|
| `song` | the document's number of the song shown |
| `folder` | the song folder, empty for a project |
| `branch` | the branch id, empty for a project |
| `version` | the revision token, after waiting edits were stored |
| `title`, `branchName`, `project` | for the text only; `project` is the project file |

Order of the reasons: branch differs in the same folder → another branch; number differs, but the same folder or project file → opened again; song or folder differs → another song; version differs → changed.

## Kept song (MG-3935)

Gets `madeFor` (its place). States: *kept* → *used* or *replaced by the next composed song* or *gone with the window*.
