# Contract: which key a Claude request of the Create page carries

| Key file | Choice | Request | Message |
|---|---|---|---|
| none | none or Credential Manager | Credential Manager key | as before |
| loaded | none | first account of the file | none |
| loaded | account in the file | that account | none |
| loaded | Credential Manager | Credential Manager key | as before when it is missing |
| missing, unreadable or without accounts | none or an account | none | names the account or "the first account", the file name, the reason |
| loaded | account not in the file | none | names the account and the file |
| loaded, all accounts rejected | none or an account | none | says so |

The message reads: "the Claude account chosen in the Models panel cannot be used: <account>, key file <file name> (<reason>);
nothing was sent and no other key was used. Load the key file again or choose another account there". It holds no key and no full
path.

Holds for the plan request, the role requests, Vary, Regenerate and Revise with AI, and the API session of the verb panel.
