# Contract: contextual action provider seam (MG-4048)

1. The service builds `ContextProviderCall` with `onAnswer` set and calls the seam once.
2. The seam sends request 1..n in turn. After each request:
   - provider failure, cut off (stop reason max tokens) or not one JSON object: set `failure` {code, message, served model}, stop.
   - otherwise call `onAnswer(result, servedModel)`; error -> set `failure` to that error, stop; ok -> `delivered++`.
3. The seam returns `ContextProviderReply` with `requests` = requests that left this computer. It returns an Error only when no request
   could be sent (no route).
4. The service then judges `roleResults` not yet delivered (seams without `onAnswer`), stages the stored candidates,
   and writes `context.result` with `requests`, `outcome`, `code` and `failure`.
5. Nothing is resent: no retry of the failed request; a store failure sends no further request.

Codes: provider codes as given by the chain (for example `provider.overloaded`), `ctx.reply_malformed`,
`ctx.reply_cut_off`, the store's error code.
