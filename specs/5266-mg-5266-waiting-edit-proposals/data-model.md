# Data model

No new data. States of an edit in this test:

| State | `hasPendingEdits()` | Song shown |
|---|---|---|
| waiting (before the command) | true | the edited song, held by the waiting edit |
| stored (the command asked for the version) | false | the stored song, another object with the same notes |
| accepted | false | the stored song with the proposal's notes |
