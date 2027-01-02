# Data model: MG-5019

| Thing | Rule |
|---|---|
| Kept text | `plan-text-not-stored-<date>-<time>-<program number>.mgl` or `song-brief-not-stored-<date>-<time>-<program number>.txt`; a number is added when the name is taken, also when another program takes it just then |
| Folder | `unsaved-texts` beside the recovery copy; made with the first file |
| Settings entry | `texts/keptAtSessionEnd/<window>`: the paths of one window from the last sign-out; all are read and removed at the next start |

| Window without a song | Close | Sign-out |
|---|---|---|
| nothing typed | as before | as before |
| text typed | file, message, closes | file, next start says it |
| text with an access key | no file, question | file with "[secret]", next start says it |
| folder takes no file | question | nothing kept; a close that still comes asks |
