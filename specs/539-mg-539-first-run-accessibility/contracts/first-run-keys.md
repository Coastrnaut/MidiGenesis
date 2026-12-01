# Contract: first-run keyboard path (Studio 2.0 Compose page)

| Step | Key | Control (objectName) | Result |
|---|---|---|---|
| Start (first run) | - | `simplePrompt` has focus | type at once |
| Describe | text keys | `simplePrompt` | flow Ready |
| Create | Ctrl+Enter (in the description) or Tab to `simpleCreate`, Space/Enter | `simpleCreate` | one offline job |
| Listen (optional) | Tab to `simpleNext`, Space | `simpleNext` | playback or a text "not available" state |
| Open in Edit | Tab to `simpleAltNext` / `simpleNext`, Space | | Edit workspace |
| Save | Ctrl+S anywhere, or `simpleSave` | `actionSave` | attached: already a version; unattached: save dialog |
| Help | F1 (MG-538) | keyboard reference | |

The guide label `simpleKeyboardGuide` names the create, save and help keys from the live key map.
