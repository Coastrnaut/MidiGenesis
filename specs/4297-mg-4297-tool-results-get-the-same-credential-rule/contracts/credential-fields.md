# Contract: credential fields in text

`redactText(text)` gives, for a name of the list in data-model.md:

| In | Out |
|---|---|
| `{"accessToken":"abc"}` | `{"accessToken":"[secret]"}` |
| `{"password": 482913, "bars": 8}` | `{"password": "[secret]", "bars": 8}` |
| `{"secret":true}` | `{"secret":"[secret]"}` |
| `{"authorization":{"user":"a","pass":["b"]},"key":"C"}` | `{"authorization":"[secret]","key":"C"}` |
| `{"comment":"{\"Api-Key\":\"abc\"}"}` | `{"comment":"{\"Api-Key\":\"[secret]\"}"}` |
| `Here it is: {"password": 48` (cut) | `Here it is: {"password": "[secret]"` |
| `{"password":null}`, `{"token":"r12"}`, `{"title":"The secret chord"}` | unchanged |

1. A text without such a field comes back byte for byte as before this feature.
2. A second run changes nothing.
3. Each replacement counts as one secret in the report.
4. Valid JSON stays valid.
