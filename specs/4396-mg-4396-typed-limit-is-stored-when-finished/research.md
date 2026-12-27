# Research: MG-4396

1. **How does a field report only a finished number?** Decision: Qt's own switch (`setKeyboardTracking(false)`), as the transcript time does since
   MG-4173. The field then shows what is typed and reports the number at Enter, Tab or when it is left. Alternative: a waiting time after the
   last key; a slow typist would still store "0.".
2. **What about leaving the studio with "0." in the field?** Qt reports the number when the field loses the keyboard for any reason, also when
   another program or a message box comes to the front. Decision: the helper holds back that one event when its reason is another window or an
   opened list; the typing goes on afterwards. Alternative: refuse a 0 that was not typed as "0"; it would also refuse a wanted "0.0".
3. **Which limit do the page's own buttons use?** Decision: they first ask the three fields for their number. A click with the mouse leaves the field
   on Windows and Linux, but not on macOS, and a keyboard shortcut leaves it nowhere.
4. **Is MG-4318 kept?** Yes: its helper asks for the same number typed again at the end of the typing and works with this switch; it stays connected
   before the page's own connection.

## Every number field that limits money, tokens, requests, calls, songs or usage

Read in the code on 2026-12-23 (branch of this feature, before the repair).

| Field | Place | Read | Change |
|---|---|---|---|
| Max requests, Max tokens, Max cost | src/gui/provider_studio.cpp | stored at every key press | repaired |
| Transcript time | src/gui/provider_studio.cpp | when finished (MG-4173) | helper instead of the bare switch |
| Transcript time of a song | src/gui/transcript_controls.cpp:52 | its button | none |
| Max tokens, Timeout, Requests/session | src/gui/panels.cpp (Models page) | stored at every key press | repaired |
| Prices for a model (text fields) | src/gui/provider_studio.cpp | with their button; a key press only changes the note beside them | none |
| Output tokens, timeout, requests, token budget, context | src/gui/provider_parameters_panel.cpp | Apply | none |
| Cap for each key | src/gui/keys_panel.cpp | its button | none |
| Pause at usage percent, own call cap, size limit | src/gui/cli_route_settings_panel.cpp | its button | none |
| Five-hour and weekly usage percent before a send | src/gui/cli_send_preview.cpp:77, :83 | "Use these readings" | none |
| Context length of the local model | src/gui/ai_settings_page.cpp:110 | its button | none |
| Requests, minutes, cost of an automatic run | src/gui/run_policy_panel.cpp | its button; a key press only changes the preview text | none |
| Requests, tokens of a role | src/gui/role_config_panel.cpp | its button; a key press only changes the preview | none |
| Steps, calls, tool turns of a session | src/gui/composer_session.cpp | start of the session | none |
| Requests, tokens, seconds of variants | src/gui/variant_generation_panel.cpp | its button; a key press only changes the note | none |
| Jobs, cell cap, pilot cells, usage percents | src/gui/factory_run_page.cpp | their buttons | none |
| Number of briefs | src/gui/factory_panel.cpp | its button | none |
| Number of variations | src/gui/context_action_dialog.cpp | its button; a key press only changes the preview | none |
| Space for a song's folder | src/gui/storage_dialog.cpp | its button (no money, listed for completeness) | none |

A field that is read at a button always holds the number that is shown at that moment, so no number in between can be used.
