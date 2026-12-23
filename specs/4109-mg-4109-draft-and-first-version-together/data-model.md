# Data model: MG-4109

No format change. One suggestion on a new draft is three writes in one transaction:

| Write | Record |
|-------|--------|
| branch record | kind draft, name `<stem>-<sequence>[-n]`, head = start = the version it was made on |
| event `branch.created` | as today |
| revision + event `revision.committed` | as today; the branch head moves to it |

States seen by any reader: before (none of the three) or after (all three). Old leftovers (a draft whose head is its start,
no own version) stay as they are and are reused by MG-560.
