# Contract: an output limit that does not fit the context length

| Step | Result while the numbers do not fit |
|---|---|
| Storing or reading settings | all values as given or stored |
| A request | refused before sending when the estimated input and its output limit are larger than the context length: code `context.exceeds_configured` |
| AI settings, Save local connection, context length not changed | the changed fields are stored |
| The same, context length changed to one that does not fit | refused, code `local.context`; nothing is stored |
| Provider parameters, Apply, context length not changed | the limit stays |
| The same, context length changed | the limit becomes the one derived for the model |
| AI settings, Use detected model | as before (MG-4318) |

Status line of the Models panel, only when the local server is chosen and nothing else stops requests:

> The output limit (9000 tokens) does not fit the local model's context length (8192). A request that needs more than the context length is not
> sent. Set a lower limit here, or a larger context length in AI settings.
