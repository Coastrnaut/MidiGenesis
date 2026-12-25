# Contract: what a look for a local model server sends

First look, for each port (1234, then the port of the saved or typed loopback address), until a list is read:

```text
GET /api/v1/models   (then /api/v0/models, then /v1/models when the answer is not a list)
Host: 127.0.0.1:<port>
```

No `Authorization` header. A 401 or 403 ends the look at that port and names the address.

Look at the picked server: the same requests to that one address with `Authorization: Bearer <key stored for 127.0.0.1:<port>>`.

Texts (all existing): "The local server requires a token. Add it in the AI settings." followed by the address in brackets.
