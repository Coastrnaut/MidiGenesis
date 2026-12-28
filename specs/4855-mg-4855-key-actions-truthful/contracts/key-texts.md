# Contract: codes and texts

| Case | Code | Text (new parts) |
|---|---|---|
| Something could not be put back | `connect.store_failed`, reason `not_put_back` | `The connection could not be saved, and not everything could be put back: WHAT. (CAUSE)` |
| - the earlier key, another one is there | | `your earlier Claude key could not be put back, and another key is stored instead; enter the key you want to use again` |
| - the earlier key, nothing is there | | `your earlier Claude key could not be put back, and no Claude key is stored now; enter the key you want to use again` |
| - the earlier key, the store can't be read | | `it is not known which Claude key is stored now, because the key store can't be read; enter the key you want to use again` |
| - the new key | | `the key you just entered could not be deleted and may still be stored; remove the stored key in the AI settings` |
| - the permission | | `the permission to contact Claude may have been saved; to take it back, press Revoke all in the Provider studio` |
| - the settings | | `the earlier AI settings could not be written back; check the provider, the model and the network mode` |
| Saving the permission was reported as failed | the permission store's code | `saving the permission to contact Claude failed` |
| Connecting, store not readable | `cred.read_failed` | `this computer's key store can't be read right now, so an earlier key could be lost; REASON` |
| Connecting, value not readable | `cred.unreadable` | `something is stored in the place of the Claude key and can't be read, so it could not be put back; remove the stored key first` |
| Reading, store not readable | `cred.read_failed` | `this computer's key store can't be read right now, so it is not known whether a Claude key is stored; try again later (REASON)` |
| AI settings, and the key test (`key.unreadable`) | | `This computer's key store can't be read right now, so it is not known whether a Claude key is stored. Nothing is sent with it until it can be read.` |

When everything was put back, the text is as before and says "Nothing was changed." The two texts about the permission are consent texts: they need the owner's yes.
