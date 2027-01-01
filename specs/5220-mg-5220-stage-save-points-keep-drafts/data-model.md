# Data model

No new stored content. Two answers of the reader:

| Name | Holds |
|---|---|
| `StoredDrafts.underStartMark` | newer records of the branch hold no typed text, only nothing or the window's view |
| `RestoredTexts.planApplied` | a version of the branch was made from the song text, not before that text was first recorded |
| `RestoredTexts.broughtBack` | names of the texts that were under a start mark; without empty ones and without an applied song text |
| `RestoredTexts.savedAt` | the latest first-record time of these texts |

Typed text: every key of the set except `session.view`. An empty value under a key is typed text.
