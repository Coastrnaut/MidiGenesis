# Contract: import preview

Window title "Import preview". It shows, in this order: a line with the file name; the table of parts (number, name,
notes, role); the box "Lead track" with "Keep the roles as read" first and then every part that can lead; the line of the
suggestion; the buttons Import and Cancel. Import is the default button; Escape cancels.

| Action | Result |
|---|---|
| pick a part | the Role column shows the roles that would be imported |
| Import | the song opens with the roles of the table |
| Cancel | `import.cancelled`, status line "Import cancelled; the song is unchanged." |

The suggestion line is "No part is marked as lead. Suggestion: 2 Flute (highest part that plays in at least 30% of the
bars)." or "No part is marked as lead, and none fits the lead rule." It is empty when a part is the lead.

Object names for tests: `importPreviewDialog`, `importPreviewTable`, `importPreviewLead`, `importPreviewSuggestion`.
