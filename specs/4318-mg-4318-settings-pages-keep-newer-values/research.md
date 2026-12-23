# Research: who stores AI provider settings, and from which copy

Read on commit 2aff7ea830. Found with `git grep` over `src` and `include` for every save function of the settings groups. Nothing in
`apps`, `tools` or `src/cli` stores them.

## Every place that stores them

| Place | Code | Old copy? | Here |
|---|---|---|---|
| AI settings: pinned model, Save local connection, Remove local connection, Use detected model | `src/gui/ai_settings_page.cpp` `saveSettings` (179) | Yes: read once when the page opens; only the key file and the account are taken fresh | repaired |
| AI settings: Replace key | `ai_settings_page.cpp` `chooseStoredKey` (190) | No, since MG-4286 | uses the shared step |
| Models panel: provider, model, address, 3 limits, workspace id, streaming, cache, batch, consent for this computer, key file, account | `src/gui/panels.cpp` `persistProvider` (1008), setters 1064 to 1144 and 1303 to 1340 | Yes: held as long as the window is open; read again only after Connect, a local offer and AI settings. Old after Apply in the provider parameters and after a change by a second program | repaired |
| Models panel: network mode, approved hosts, approved servers | `panels.cpp` `persistNetwork` (847), setters 859 to 905 and 1172 to 1199 | Yes, the same copy; the mode is stored together with the lists | repaired |
| Provider studio: demo mode, prices, 3 limits, transcripts, sharing, payload view, unpriced models | `src/gui/provider_studio.cpp` `persist` (324), setters 113 and 777 to 858 | Yes: read once when the window opens. Nothing else in the program stores this group, so only a second program can have changed it | repaired |
| Provider studio: provider, account, key file, batch | calls the Models panel | as the Models panel | repaired there |
| Provider parameters (Settings window and Connect window) | `src/gui/provider_parameters_panel.cpp` `collect` (194), `src/qt/provider_parameters.cpp` `save` (90) | Yes, twice: Apply takes every field as shown, and stores all 3 limits for the Models panel although one parameter was changed | repaired |
| Connect AI (start screen, header, Create page) | `src/qt/claude_connect_service.cpp` (157 to 187) | No: reads and stores in one step. A roll back restores what the same step has read | unchanged |
| "Use the local model" (start screen, Create page) | `src/gui/ai_connection.cpp` `useLocalOffer` (201) | No: reads at the press. Sets the limits of the connected model on purpose, and network mode Offline to Local only | unchanged |
| Start screen | `src/gui/start_screen.cpp` | stores only its own choice, no provider setting | unchanged |
| Create page | none of its own: Connect AI and the local offer above | - | unchanged |
| Classic settings window | `src/gui/settings_window.cpp` (330 to 346) | no writer of its own; it hosts AI settings and the provider parameters | one connection |
| Settings of an older version | `src/qt/providersettings.cpp` `migrateProviderSettings` | at the start only | unchanged |
| Known profiles, routing table | `panels.cpp` (1013), `ai_connection.cpp` (221), `src/qt/provider_profiles.cpp` (69) | No: the profiles are read, one is added, stored | unchanged |
| Claude Code section | `src/qt/cli_studio_route.cpp` `save` (171), file `cli-route.json` | Yes, for two programs only (one object per window): choice, pause limit, call cap, consents, the count of calls and the log are stored together | **named only** |

The Claude Code route is left out. It is a file of its own, not a provider setting. Its counter of calls and its log need adding up, not
only "change one field", and the consents are part of it. It needs an id of its own.

## Decisions

**D1. Read, change, store, show in one step per page.**
Rationale: the person sees the result of the press together with what is new. Alternatives: tell all pages about every change by a signal
(does not reach a second program, and a forgotten connection brings the fault back); watch the settings file (would reset fields while
the person types).

**D2. "Changed" means different from what the page showed as stored.**
Rationale: one button stores several fields, and the limits arrive as a group. Alternative: store all shown fields at a press; that is
the fault.

**D3. The Models panel reads without touching its fields, and shows after the save.**
Rationale: a number field stores while the person types. Setting it to the stored value and back would move the cursor.

**D4. Parameters and Models panel limits stay two records.**
Rationale: requests follow the stricter of them. If a limit of the Models panel became a parameter at Apply, a limit raised there would
raise the parameter too. A limit follows an unchanged parameter only when it still equals the old value of that parameter, for example
the output limit that follows from a smaller context.

**D5. The local connection's values survive a passing output limit.**
The store drops context, timeout and flags of the local model when the output limit does not fit the context. The Models panel's old
copy brought them back when the limit fitted again. Reading fresh at each press would lose them while the person types a number. So the
panel keeps its values when the stored limit explains why they are missing and the model and address are the same.

**D6. A demo mode stored beside a real provider is cleared in the store when the Provider studio opens.**
Until now only the copy was cleared. With a fresh read at each press the demo mode would come back.

**D7. Detect and "What is sent and to whom" read the store** (after the independent reading of 2026-12-23).
Both used the page's copy, which lives as long as the window: Detect went past a consent that was asked for in the Models panel. The
page is told about a change by the Models panel's own signal; a second program's change shows at the next press or when the page is shown.

**D8. The Models panel's second pair of fields follows the store.**
Address and model for "Test connection" and local planning are fields of their own (MG-117). They now take the stored values when those
change. A text the person typed only there is replaced then. Alternative: keep it; then a removed address would still be contacted.

**D9. The price row stays as one piece while it is typed.**
Alternative: keep only the edited field. Then a price typed for one model could stand beside the name of another one.

**D10. `edit` takes a switch for the retention** (merge with MG-4173).
Off by default, so a new control cannot store it by mistake.

**D11. The message about the pinned model has a line of its own.**
Alternative: join both messages in one line. Test key and Remove key would have to do the same.

**D12. A value that is shown already is stored when it is chosen or typed again** (after the second reading of 2026-12-23).
Qt reports only a changed value for a list or a number field. A list also reports every choice (`activated`); the network mode list
listened to it already, now both provider lists do. A text field knows whether the person typed in it (`isModified`). For a number field
`src/gui/typed_again.h` remembers that the person typed the number it shows. Enter reports the unchanged number first, and the page then shows the
newer stored one; so the helper hands over the number that was typed, not the one the field shows by then.
Alternative: store at every `editingFinished`. Then going through the fields with Tab would write old values over newer ones.
Places looked at and left as they are: switches with two states (a press always changes them); Switch account, Load key file, Stop using key file, Add and
Remove (buttons, they always store); the Claude Code route (an id of its own).
