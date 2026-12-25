# Data model

No stored format changes.

| Thing | Fields | Rules |
|---|---|---|
| StoredCredential | label, secret | made only for keys this call stored; wiped after use |
| AddedKey | ledger, alreadyStored | alreadyStored: the store held exactly this key before |

States of a label (entry in the record / key in the store):

| From | Event | To |
|---|---|---|
| none / none | add | live / stored |
| none / same key | add | live / stored (store not written) |
| none / other key | add | refused; import: next label |
| none / none | add, save fails | none / none |
| live / stored | remove | removed / none |
| live / stored | remove, save fails | live / stored |
| live / stored | remove, deletion fails | live / stored |
| live / stored | remove, deletion fails and the record cannot be put back | removed / stored, named |
| live / stored | program ends between save and deletion | removed / stored, shown in the list |
