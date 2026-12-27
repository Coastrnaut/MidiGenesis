# Contract: view refusal (MG-1620)

- `shell::viewNotSavedMessage(code)` -> "The view of this song was not saved (<code>); the song itself is not affected."
- Codes: `shell.view.too_large` (encode), `ws.service.view_value` (service). A refusal writes nothing; the earlier view stays.
