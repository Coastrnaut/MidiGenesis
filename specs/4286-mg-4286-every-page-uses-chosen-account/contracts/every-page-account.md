# Contract: which key each page uses, and what it says when it cannot

The table of [MG-4281](../../4281-mg-4281-create-uses-chosen-account/contracts/chosen-account.md) holds for every page. The refusal
is its sentence: "the Claude account chosen in the Models panel cannot be used: <account>, key file <file name> (<reason>); nothing was
sent and no other key was used. Load the key file again or choose another account there".

| Page | Where the refusal is read | Around it |
|---|---|---|
| Generate > Compose | the note of the model choice in the dialog; the choice is disabled | as for the other reasons there |
| Composer session | the notice of the session; it runs offline | as for the other reasons there |
| Provider studio, Check status | the last-check line | "Not sent: <refusal>." |
| Provider studio, batch offer | the batch note | "There is no offer: <refusal>. Nothing was sent." |
| Provider studio, batch results | the batch note | "The results were not read: <refusal>. The batch stays open." |
| Provider studio, batch stop | the batch note | "The batch was not stopped: <refusal>. The batch stays open." |
| Status bar, Retry | the announcement | "Claude was not asked: <refusal>. ..." |

The chosen Credential Manager key is gone while a key file is loaded: "the Credential Manager key is chosen in the Models panel, but
there is no API key stored; nothing was sent and no other key was used. Store the key again or choose an account of the key file there".
Without a key file the message stays as it was.

Replace key, with a key file loaded: "The new key is stored in <store>. Claude requests use this key from now on. The accounts of the
key file <file name> are not used until you choose one in the Models panel. Test it to check it with Claude."
