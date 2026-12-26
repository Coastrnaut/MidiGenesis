# Data model: MG-4843

## Place of a Compose (`ComposePlace`, in memory)

| Field | Meaning |
|---|---|
| `song` | the document's number of the song shown |
| `folder` | the song folder, empty for a project |
| `branch` | the branch id, empty for a project |
| `version` | the revision token, after waiting edits were stored |
| `title`, `branchName` | for the text only |

Order of the reasons: song or folder differs → another song; branch differs → another branch; version differs → changed.

## Kept song (MG-3935)

Gets `madeFor` (its place). States: *kept* → *used* or *replaced by the next kept song* or *gone with the window*.
