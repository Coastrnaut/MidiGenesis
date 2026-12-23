# Data model: MG-4044

| Thing | Before | Now |
|---|---|---|
| Version of the copy | start, approved changes | also one per change of locks: author `user`, kind `lock_update`, summary "locks taken over from the open song" |
| Queued proposal | based on the version at the start | based on the version of the last taking over |
| Record entry | - | role `coordinator`, stage of the role that follows, event `locks`, text as in the contract |
| Open song for the run | - | shared copy in memory while the session runs; not stored |

States of a proposal do not change: refused in the review = decision `invalid`, reason of the lock rule.
