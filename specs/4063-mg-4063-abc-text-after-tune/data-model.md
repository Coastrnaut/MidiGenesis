# Data Model: ABC text after the end of a tune

No stored data changes. The reader's state while it reads lines:

| State | Entered by | Lines read as |
|---|---|---|
| header | start of the file | fields; an empty line is skipped (as today) |
| tune | the `K:` field | music and fields (as today); a comment-only line stays in the tune |
| after the tune | the first empty line (spaces or tabs only) in the tune state | `X:` refused (second tune); `%` and `%%` lines as today; every other non-empty line counted as "line(s) of text after the tune" |

Transitions: header -> tune at `K:`; tune -> after the tune at the first empty line; no way back.

Validation: a tune that reaches "after the tune" with no notes is refused by the present rule "the tune has no notes".
