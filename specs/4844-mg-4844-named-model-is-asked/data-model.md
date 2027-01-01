# Data model: MG-4844

No stored form changes.

| Value | From | Used for |
|---|---|---|
| Named model | `ContextProviderInfo` in the window: profile, model, stand-in flag | the text of the route, the preview, the stored request |
| Model of now | the stored settings, read when `ContextAiActions::provider()` is asked | the comparison at Create, and the name in a window that opens |
| AI of the roles | `StudioAiConnection::namedNow()`; the page keeps the one it shows | the line beside the approval and the comparison there |
| Stored settings | the settings file, read by the connection | the comparison before the consent question |

**States of the window at Create**: same → goes on; differs and usable → takes it over, new preview, message, Create off for 1 second; differs and none
usable → takes it over, says why, Create off.
