# Data Model: A credential in a tool result is hidden like one in a tool call (MG-4297)

No stored format changes.

## Credential names

`x-api-key`, `api_key`, `access_token`, `refresh_token`, `auth_token`, `api_token`, `id_token`, `bearer_token`, `session_token`, `password`, `passwd`,
`secret`, `client_secret`, `authorization`. Compared without case, `_` and `-`. Not in it: `token`.

## What is hidden where

| Text | Before | After |
|---|---|---|
| tool call | every kind of value | unchanged |
| tool answer, AI answer, message, instruction, tool description, when sent | texts only, fixed spelling | every kind of value but null, every spelling, inside texts too |
| the same in a transcript or an audit file with text | as above | as above |
| tool answer in the record of a running task | nothing | credential fields only |
