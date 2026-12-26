# Data model: MG-4947

Nothing new is stored. The record that is read:

| Name | Fields | Rules |
|---|---|---|
| Upgrade record | format, name, fingerprint (SHA-256 of the step), time | for a song of format N exactly the program's steps up to N, in order, each with the program's own fingerprint |
