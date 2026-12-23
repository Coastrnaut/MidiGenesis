# Contract: the account in the question and in the check

## The question

As today, only the value behind "Key:" changes:

```text
Allow the Claude API for the song "<song>"?

Model: <model>
Key: ana@example.com
Cost limit: <limit>
Worst case of this request: <amount>

Each request is shown before it is sent. Nothing is sent again by itself.
```

| Account | Value |
|---|---|
| from the key file | its e-mail address, as written there |
| the stored key | Windows Credential Manager key (the entry in the Provider studio's list) |
| a stand-in without a key | studio |

## Answers of the route

| Code | When | Text |
|---|---|---|
| `route.api.consent_required` | no consent, or it is for another account | as today |
| `route.api.account_changed` | the account changed between the check and the send, or while the question was open | the Claude account changed; nothing was sent; prepare the change again |

No code and no text holds the name or the key. No call record and no reservation is made for either.
