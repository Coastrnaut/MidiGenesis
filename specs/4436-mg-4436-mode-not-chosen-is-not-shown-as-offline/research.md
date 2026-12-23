# Research: A network mode that was not chosen is not shown as Offline (MG-4436)

## 1. How the list shows "Not chosen yet" (read on 2026-12-23)

- **Decision**: no entry is selected before a choice, and the list shows its placeholder text. The three entries keep their places.
- **Rationale**: nobody can pick it, so nobody has to ask what it does. Picking **Offline** is then a real change of the list, by mouse or keyboard.
- **Alternatives considered**: a fourth entry. It could be picked, would have to be removed after the choice, and would move the places that the
  tooltips are bound to.
- A list without a selected entry gives a screen reader no value. **Decision**: the same words are the list's description until a mode is chosen.

## 2. Who names the mode before a choice

| Place | Found in | Result |
|---|---|---|
| Sentence above the list, list, note | `src/gui/panels.cpp` | sentence and list change, the note stays |
| Reasons and status of the Models panel | `src/gui/panels.cpp` (`llmGateReason`, `providerGateReason`, `setEndpoint`) | change |
| Refusal `net.offline` of an address | `src/qt/netpolicy.cpp` | names both cases |
| Refusal `net.offline` of Claude Code | `src/qt/cli_studio_route.cpp` | only for a stored mode; stays |
| Question about a local model | `src/gui/ai_connection.cpp` | the question says what the answer sets; stays. The refusal without an answer changes |
| "Offline stopped the run" | `src/gui/composer_session.cpp` | asks whether Offline holds; now only for a chosen Offline |
| Send window of Claude Code | `src/gui/cli_send_preview.cpp` | says that no mode was chosen; stays |
| Reports, records | - | name no mode, only refusal codes |

## 3. Together with MG-4379 (43a2d69d17, not merged here)

- There `networkModeStored` answers yes for a lost mode, and the lost mode counts as Offline. So the list shows **Offline** and the note of MG-4379.
- `src/qt/netpolicy.cpp` and `src/gui/panels.cpp` are changed by both near each other. **Decision**: the changed lines are few; what a merge has to
  keep of each side is in contracts/texts.md.
