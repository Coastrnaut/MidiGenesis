# Data Model: MG-2575

| Entity | Fields | Rules |
|---|---|---|
| OpenTarget | kind (SongWorkspace, ProjectFile, NotFound, NotASong), location, message | message empty for the two openable kinds |
| StartItem open_other | id "open_other", label "Open another song…", mnemonic 'N', recommended false | shown after the three MG-586 items |
