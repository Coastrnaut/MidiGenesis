# Contract: the kept reply in the AI verbs panel

## Messages

The status text is the reason as before, followed by the place:

| State | Place |
|---|---|
| file with the full text | "The full reply is saved in FILE. You can show or copy it below." |
| file with private parts removed | "The full reply is only in this window and is lost when it closes; FILE holds it with private parts removed." |
| no file | "The reply could not be saved: it is only in this window and is lost when it closes. You can show or copy it below." |

The place stays visible beside the controls until the reply is deleted or replaced, also after the next Prepare.

## Controls

| Name | Does |
|---|---|
| `aiVerbReplyShow` | shows or hides the text in `aiVerbReplyText` (read-only) |
| `aiVerbReplyCopy` | puts the full text on the clipboard |
| `aiVerbReplyDelete` | asks, then removes the file and the text; if the file cannot be removed, says so and keeps both |

They are visible only while there is a kept reply.

## Question before the text is lost

"An AI reply that was not used is not saved in full. If you go on, its text is lost. Go on?" Yes or No, No is the default and Escape.

| Moment | No |
|---|---|
| next Send | nothing is sent |
| closing the window for a new song | it stays open |
| closing the main window | it stays open; the song is not shut down |

## What does not change

One send per confirmation, the recorded outcomes and their codes, the candidates, the call records, the files of Claude Code.
