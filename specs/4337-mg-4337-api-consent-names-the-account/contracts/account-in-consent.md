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

## The general question for the Claude API (default until the owner answers; the lead, 2026-12-23)

One line is added after "Provider:". Every other word stays, those of the two choices too:

```text
Destination: https://api.anthropic.com
Provider: <provider>
Account: ana@example.com
Model: <model>
```

| Case | Rule |
|---|---|
| value | as in the table above; a stand-in without a key and every other provider: no line |
| "Always allow", "Allow for this session only" | count for this account and key |
| given before this version, no account in it | does not count for a real key; asked once more |
| **Revoke consent** | takes back all accounts for this provider, address and model |
| the program would change to another account by itself after a rejected key | only to one with a consent; else `consent.account_required` |

`consent.account_required`: "The key was rejected. Nothing was sent with another account, because you gave no consent for it. Choose the account and
send again." No name and no key is in it.

## Answers of the route

| Code | When | Text |
|---|---|---|
| `route.api.consent_required` | no consent, or it is for another account | as today |
| `route.api.account_changed` | the account changed between the check and the send, or while the question was open | the Claude account changed; nothing was sent; prepare the change again |

No code and no text holds the name or the key. No call record and no reservation is made for either.
