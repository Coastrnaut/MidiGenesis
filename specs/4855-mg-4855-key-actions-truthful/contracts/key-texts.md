# Contract: codes and texts

| Case | Code | Text (new parts) |
|---|---|---|
| Something could not be put back | `connect.store_failed`, reason `not_put_back` | `The connection could not be saved, and not everything could be put back: WHAT. (CAUSE)` |
| - the earlier key, the new one is still there | | `your earlier Claude key could not be put back; the key you just entered is still stored; enter the key you want to use again` |
| - the earlier key, another one is there | | `your earlier Claude key could not be put back, and another key is stored instead; enter the key you want to use again` |
| - the earlier key, nothing is there | | `your earlier Claude key could not be put back, and no Claude key is stored now; enter the key you want to use again` |
| - the earlier key, the store can't be read | | `it is not known which Claude key is stored now, because the key store can't be read; enter the key you want to use again` |
| - another window or program stored a key meanwhile | | `a different Claude key is stored now, probably by another window or program, and it was left in place; to use another one, enter it in the AI settings` |
| - another window or program removed the key meanwhile | | `no Claude key is stored any more (another window or program may have removed it), so your earlier key was not put back; enter the key you want to use again` |
| - the new key | | `the key you just entered could not be deleted and may still be stored; remove the stored key in the AI settings` |
| - the permission | | `the permission to contact Claude may have been saved; to take it back, press Revoke all in the Provider studio` |
| - the settings | | `the earlier AI settings could not be written back; check the provider, the model and the network mode` |
| Saving the permission was reported as failed | the permission store's code | `saving the permission to contact Claude failed; try to connect again` |
| Connecting, store not readable | `cred.read_failed` | `this computer's key store can't be read right now, so an earlier key could be lost; unlock the key store if it is locked, and try to connect again (REASON)` |
| Connecting, value not readable | `cred.unreadable` | `something is stored in the place of the Claude key and can't be read, so it could not be put back; remove the stored key first` |
| Reading, store not readable | `cred.read_failed` | `this computer's key store can't be read right now, so it is not known whether a Claude key is stored; unlock the key store if it is locked, and try again (REASON)` |
| Removing, the store deleted nothing and can't be read | `cred.read_failed` | on the page `Nothing was removed: ` and the text of the row above |
| AI settings, and the key test (`key.unreadable`) | | `This computer's key store can't be read right now, so it is not known whether a Claude key is stored. Nothing is sent with it until it can be read. Unlock the key store if it is locked, and try again.` |

**"May still be stored":** the text for the new key says "may" in both cases: when the store still shows a key after the delete, and when it can't say. It does
not say "is stored", because the store has just refused a request, and the next step is the same in both cases. "The key you just entered is still stored" is said only
when the earlier key could not be written back and the store was read right afterwards and showed that key.

**Next steps:** each new text of this table names one. When the program could not put something back, the message names what the person does about that first; the reason
in brackets comes after it. **Revoke all** is named and not the narrower **Revoke consent**: that one takes back the permission for the provider and model that are
chosen, and after a failed connection the earlier choice is back, which can be another one than the permission that may still be stored.

**Compared with the neighbours:**

| Situation | Here (the single Claude key) | MG-4683 (key ring) | MG-4823 (removing the single key) |
|---|---|---|---|
| The store can't say what is stored | "this computer's key store can't be read right now, so ...; unlock the key store if it is locked, and try again" | "the key store could not say whether a key is already stored under "k1"; unlock the key store if it is locked, and try again" | leaves this case to this feature |
| Nothing is stored | "No Claude key is stored." with MG-4823's ending | no notice | "No Claude key is stored. " and its ending |
| A new key can't be taken back | "could not be deleted and may still be stored; remove the stored key in the AI settings" | "is stored but has no entry in the ring, because it could not be deleted again; ..."; "may still be stored" when the store can't say | does not come up |

The words differ because the ring has labels and commands and the single key has a page. No two of them say opposite things about the same situation.

When everything was put back, the text is as before and says "Nothing was changed." The two texts about the permission are consent texts: they need the owner's yes.
